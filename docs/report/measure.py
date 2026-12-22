#!/usr/bin/env python3
"""Measurements used in the performance table of the report. Run on Linux: python3 docs/report/measure.py

Starts bin/server on 127.0.0.1 with temporary data directories, so real data is not touched.
Prints a summary and writes measurements.json next to this script.
"""
import json, os, platform, statistics, subprocess, sys, tempfile, threading, time, socket
from pathlib import Path

HERE = Path(__file__).resolve().parent
SERVER = Path(os.environ.get("TICKET_TEST_BIN", HERE.parents[1] / "bin")).resolve() / "server"
CLIENTS, SECONDS, SAMPLES, ROUNDS, RIVALS = 20, 2, 100, 200, 8


class Client:
    def __init__(self, port, username=None):
        self.socket = socket.create_connection(("127.0.0.1", port), 10)
        self.reader = self.socket.makefile("rb")
        self.id = 0
        if username:
            assert self("LOGIN", username=username, password="Buyer1234")["status"] == "OK"

    def __call__(self, action, **data):
        self.id += 1
        frame = json.dumps({"id": self.id, "action": action, "data": data}).encode() + b"\n"
        self.socket.sendall(frame)
        reply = json.loads(self.reader.readline())
        assert reply["id"] == self.id
        return reply


class Server:
    def __init__(self, port, bookings):
        self.home = tempfile.TemporaryDirectory(prefix="ticket-measure.", dir=Path.home())  # a real disk: /tmp may be RAM
        data = Path(self.home.name, "data")
        data.mkdir()
        rows = {
            "users": [{"id": i + 1, "username": f"buyer{i}", "password": "Buyer1234", "role": "BUYER"}
                      for i in range(CLIENTS)],
            "cinemas": [{"id": 1, "name": "Cinema", "location": "Hanoi"}],
            "theaters": [{"id": 1, "cinema_id": 1, "name": "Room", "rows": 26, "columns": 20}],
            "movies": [{"id": 1, "title": "Film", "genre": "Drama", "duration": 90, "description": ""}],
            "showings": [{"id": i, "movie_id": 1, "theater_id": 1, "starts_at": f"2040-01-0{i} 10:00"}
                         for i in (1, 2)],
            # Cancelled rows make bookings.json large without taking any seat.
            "bookings": [{"id": i + 1, "user_id": 1, "showing_id": 1, "created_at": "2026-01-01 00:00:00",
                          "status": "CANCELLED", "theater_id": 1, "starts_at": "2040-01-01 10:00",
                          "seats": ["A1", "A2"]} for i in range(bookings)],
        }
        for name, value in rows.items():
            (data / f"{name}.json").write_text(json.dumps(value))
        self.size = (data / "bookings.json").stat().st_size
        self.port, self.data = port, data
        self.process = subprocess.Popen([str(SERVER), str(port)], cwd=self.home.name,
                                        env={**os.environ, "TICKET_TRACE": "0"}, stdout=subprocess.DEVNULL)
        for _ in range(100):
            try:
                socket.create_connection(("127.0.0.1", port), 1).close()
                return
            except OSError:
                time.sleep(0.05)
        raise RuntimeError("server did not start")

    def stop(self):
        self.process.terminate()
        self.process.wait()
        self.home.cleanup()


def timed(call, count):
    values = []
    for i in range(count):
        start = time.perf_counter()
        reply = call(i)
        values.append((time.perf_counter() - start) * 1000)
        assert reply["status"] == "OK", reply
    values.sort()
    return {"median_ms": round(statistics.median(values), 2), "p95_ms": round(values[int(count * 0.95)], 2)}


def parallel(count, work):
    threads = [threading.Thread(target=work, args=(i,)) for i in range(count)]
    [t.start() for t in threads]
    [t.join() for t in threads]


def load(port, bookings):
    server = Server(port, bookings)
    client = Client(port, "buyer0")
    read = timed(lambda i: client("LIST_CINEMAS"), SAMPLES)
    book = timed(lambda i: client("BOOK_TICKETS", showing_id=2, seats=[f"{chr(65 + i // 20)}{i % 20 + 1}"]), SAMPLES)
    done = [0] * CLIENTS
    clients = [Client(port, f"buyer{i}") for i in range(CLIENTS)]
    start = time.perf_counter()

    def work(i):
        while time.perf_counter() - start < SECONDS:
            clients[i]("LIST_CINEMAS")
            done[i] += 1

    parallel(CLIENTS, work)
    rate = sum(done) / (time.perf_counter() - start)
    size = server.size
    server.stop()
    return {"bookings": bookings, "file_kib": round(size / 1024), "read": read, "book": book,
            "requests_per_second": round(rate)}


def race(port):
    """RIVALS buyers ask for the same seat at the same moment, ROUNDS times."""
    server = Server(port, 0)
    clients = [Client(port, f"buyer{i}") for i in range(RIVALS)]
    barrier = threading.Barrier(RIVALS)
    replies = [[None] * RIVALS for _ in range(ROUNDS)]

    def work(i):
        for n in range(ROUNDS):
            seats = [f"{chr(65 + n // 20)}{n % 20 + 1}"]
            barrier.wait()
            replies[n][i] = clients[i]("BOOK_TICKETS", showing_id=2, seats=seats)

    parallel(RIVALS, work)
    winners = [sum(r["status"] == "OK" for r in row) for row in replies]
    losers = {r["error"]["code"] for row in replies for r in row if r["status"] == "ERROR"}
    seats = [s for b in json.loads((server.data / "bookings.json").read_text()) for s in b["seats"]]
    server.stop()
    return {"rounds": ROUNDS, "rivals": RIVALS, "rounds_with_one_winner": winners.count(1),
            "loser_codes": sorted(losers), "seats_saved": len(seats), "duplicate_seats": len(seats) - len(set(seats))}


cpu = next((l.split(":", 1)[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name")), "?")
result = {"date": time.strftime("%Y-%m-%d"), "cpu": cpu, "cores": os.cpu_count(), "kernel": platform.release(),
          "samples": SAMPLES, "clients": CLIENTS, "seconds": SECONDS,
          "load": [load(23810 + i, n) for i, n in enumerate((0, 1000, 5000, 10000))], "race": race(23820)}
(HERE / "measurements.json").write_text(json.dumps(result, indent=2) + "\n")
print(json.dumps(result, indent=2))
