#!/usr/bin/env python3
"""CINELINE web bridge.

A browser cannot open a raw TCP socket, so this small relay serves the web UI over HTTP and
gives each browser tab its own TCP connection to the ticket server through a WebSocket.

The bridge does not interpret the ticket protocol. A frame the page asks to send is written to
the TCP socket unchanged, followed by LF. Every complete line read from the TCP socket is passed
back unchanged. The bridge adds only timestamps and byte counts so the page can show what
happened on the wire.

Usage: python3 web/bridge.py [--listen 127.0.0.1:8080]
Only the Python standard library is used.
"""
import argparse
import asyncio
import base64
import hashlib
import ipaddress
import json
import os
import struct
import time

STATIC_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "static")
WS_GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
MAX_WS_MESSAGE = 64 * 1024
TCP_LINE_LIMIT = 64 * 1024
TYPES = {".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8",
         ".js": "text/javascript; charset=utf-8", ".svg": "image/svg+xml"}


def now_ms():
    return time.time_ns() / 1e6


def log(message):
    print(time.strftime("[%H:%M:%S] ") + message, flush=True)


# ---------- HTTP ----------

async def read_request(reader):
    head = await reader.readuntil(b"\r\n\r\n")
    lines = head.decode("latin-1").split("\r\n")
    method, target, _ = lines[0].split(" ", 2)
    headers = {}
    for line in lines[1:]:
        if ":" in line:
            key, value = line.split(":", 1)
            headers[key.strip().lower()] = value.strip()
    return method, target.split("?", 1)[0], headers


async def send_http(writer, status, body=b"", content_type="text/plain; charset=utf-8", head_only=False):
    writer.write((f"HTTP/1.1 {status}\r\nContent-Type: {content_type}\r\n"
                  f"Content-Length: {len(body)}\r\nCache-Control: no-store\r\n"
                  "X-Content-Type-Options: nosniff\r\nConnection: close\r\n\r\n").encode())
    if not head_only:
        writer.write(body)
    await writer.drain()


async def serve_static(writer, method, path):
    if method not in ("GET", "HEAD"):
        return await send_http(writer, "405 Method Not Allowed", b"Method not allowed\n")
    relative = "index.html" if path in ("", "/") else path.lstrip("/")
    full = os.path.realpath(os.path.join(STATIC_DIR, relative))
    if not full.startswith(os.path.realpath(STATIC_DIR) + os.sep) or not os.path.isfile(full):
        return await send_http(writer, "404 Not Found", b"Not found\n")
    with open(full, "rb") as handle:
        body = handle.read()
    await send_http(writer, "200 OK", body, TYPES.get(os.path.splitext(full)[1], "application/octet-stream"),
                    head_only=method == "HEAD")


# ---------- WebSocket (RFC 6455, text frames only) ----------

async def ws_read(reader):
    first, second = await reader.readexactly(2)
    opcode, masked, length = first & 0x0F, second & 0x80, second & 0x7F
    if length == 126:
        length = struct.unpack("!H", await reader.readexactly(2))[0]
    elif length == 127:
        length = struct.unpack("!Q", await reader.readexactly(8))[0]
    if not masked or length > MAX_WS_MESSAGE:
        raise ConnectionError("bad WebSocket frame")
    mask = await reader.readexactly(4)
    payload = bytearray(await reader.readexactly(length))
    for i in range(length):
        payload[i] ^= mask[i % 4]
    return bool(first & 0x80), opcode, bytes(payload)


def ws_frame(opcode, payload):
    length = len(payload)
    if length < 126:
        header = struct.pack("!BB", 0x80 | opcode, length)
    elif length < 65536:
        header = struct.pack("!BBH", 0x80 | opcode, 126, length)
    else:
        header = struct.pack("!BBQ", 0x80 | opcode, 127, length)
    return header + payload


class Session:
    """One browser tab: one WebSocket and at most one TCP connection to the ticket server."""

    def __init__(self, writer, name):
        self.ws = writer
        self.name = name
        self.tcp_reader = self.tcp_writer = self.pump = None

    async def emit(self, **event):
        if not self.ws.is_closing():
            self.ws.write(ws_frame(1, json.dumps(event, ensure_ascii=False).encode()))
            await self.ws.drain()

    async def connect(self, host, port):
        await self.close_tcp("reconnecting")
        try:
            ipaddress.IPv4Address(host)
            port = int(port)
            if not 1 <= port <= 65535:
                raise ValueError
        except (ValueError, TypeError):
            return await self.emit(op="error", message="Enter an IPv4 address such as 127.0.0.1 and a port from 1 to 65535.")
        started = time.perf_counter()
        try:
            self.tcp_reader, self.tcp_writer = await asyncio.wait_for(
                asyncio.open_connection(host, port, limit=TCP_LINE_LIMIT), timeout=5)
        except (OSError, asyncio.TimeoutError) as error:
            return await self.emit(op="error", message=f"Could not connect to {host}:{port}: {error or 'timed out'}")
        local = self.tcp_writer.get_extra_info("sockname")
        log(f"{self.name} TCP connected {local[0]}:{local[1]} -> {host}:{port}")
        await self.emit(op="open", local=f"{local[0]}:{local[1]}", remote=f"{host}:{port}",
                        t=now_ms(), connect_ms=round((time.perf_counter() - started) * 1000, 2))
        self.pump = asyncio.create_task(self.read_tcp())

    async def read_tcp(self):
        reason = "server closed the connection"
        try:
            while True:
                try:
                    raw = await self.tcp_reader.readuntil(b"\n")
                except asyncio.IncompleteReadError as error:
                    if error.partial:
                        await self.emit(op="partial", bytes=len(error.partial), t=now_ms())
                    break
                await self.emit(op="recv", line=raw[:-1].decode("utf-8", "replace"), bytes=len(raw), t=now_ms())
        except asyncio.LimitOverrunError:
            reason = "server sent a line longer than the bridge accepts"
        except (OSError, ConnectionError) as error:
            reason = f"connection error: {error}"
        except asyncio.CancelledError:
            return
        log(f"{self.name} TCP closed: {reason}")
        self.tcp_writer.close()
        self.tcp_reader = self.tcp_writer = None
        await self.emit(op="closed", reason=reason, t=now_ms())

    async def send(self, line):
        if not self.tcp_writer:
            return await self.emit(op="error", message="Not connected to the ticket server.")
        if not isinstance(line, str) or "\n" in line:
            return await self.emit(op="error", message="A frame is one line of text without LF.")
        data = line.encode("utf-8") + b"\n"
        await self.emit(op="sent", line=line, bytes=len(data), t=now_ms())
        self.tcp_writer.write(data)
        await self.tcp_writer.drain()

    async def close_tcp(self, reason):
        if self.pump:
            self.pump.cancel()
            self.pump = None
        if self.tcp_writer:
            self.tcp_writer.close()
            self.tcp_reader = self.tcp_writer = None
            log(f"{self.name} TCP closed: {reason}")
            await self.emit(op="closed", reason=reason, t=now_ms())


async def serve_websocket(reader, writer, headers, peer):
    host, origin = headers.get("host", ""), headers.get("origin", "")
    if origin != f"http://{host}" or headers.get("upgrade", "").lower() != "websocket" or "sec-websocket-key" not in headers:
        return await send_http(writer, "403 Forbidden", b"WebSocket requests must come from this page\n")
    accept = base64.b64encode(hashlib.sha1((headers["sec-websocket-key"] + WS_GUID).encode()).digest()).decode()
    writer.write(("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                  f"Sec-WebSocket-Accept: {accept}\r\n\r\n").encode())
    await writer.drain()
    session = Session(writer, f"tab {peer[0]}:{peer[1]}")
    log(f"{session.name} opened the web UI")
    buffer = b""
    try:
        while True:
            fin, opcode, payload = await ws_read(reader)
            if opcode == 8:
                writer.write(ws_frame(8, b""))
                break
            if opcode == 9:
                writer.write(ws_frame(10, payload))
                continue
            if opcode in (1, 0):
                buffer += payload
                if not fin:
                    continue
                message, buffer = json.loads(buffer.decode("utf-8")), b""
                op = message.get("op")
                if op == "connect":
                    await session.connect(message.get("host"), message.get("port"))
                elif op == "send":
                    await session.send(message.get("line"))
                elif op == "close":
                    await session.close_tcp("closed from the web UI")
    except (asyncio.IncompleteReadError, ConnectionError, OSError, ValueError):
        pass
    finally:
        await session.close_tcp("web UI closed")
        log(f"{session.name} left")


async def handle(reader, writer):
    peer = writer.get_extra_info("peername")
    try:
        method, path, headers = await asyncio.wait_for(read_request(reader), timeout=10)
        if path == "/ws":
            await serve_websocket(reader, writer, headers, peer)
        else:
            await serve_static(writer, method, path)
    except (asyncio.IncompleteReadError, asyncio.LimitOverrunError, asyncio.TimeoutError, ValueError, OSError):
        pass
    finally:
        writer.close()


async def main():
    parser = argparse.ArgumentParser(description="Serve the CINELINE web UI and relay it to the ticket server.")
    parser.add_argument("--listen", default="127.0.0.1:8080", help="address for the web UI (default 127.0.0.1:8080)")
    args = parser.parse_args()
    host, _, port = args.listen.rpartition(":")
    server = await asyncio.start_server(handle, host or "127.0.0.1", int(port))
    log(f"CINELINE web UI on http://{host or '127.0.0.1'}:{port}  (Ctrl+C to stop)")
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
