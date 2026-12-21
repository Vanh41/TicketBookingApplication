"""Rehearse the IT4062 rubric on a fresh local server and check the CLI output."""

import contextlib
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time


ROOT = Path(__file__).resolve().parents[1]
ENV = {**os.environ, "TICKET_TRACE": "0", "TICKET_IDLE_TIMEOUT": "0",
       "TICKET_FRAME_TIMEOUT": "5"}


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


@contextlib.contextmanager
def running_server(server, demo):
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]

    log = demo / "console.log"
    with log.open("w", encoding="utf-8") as console:
        process = subprocess.Popen([server, str(port)], cwd=demo, env=ENV,
                                   stdout=console, stderr=subprocess.STDOUT)
        try:
            listening = f"Ticket server listening on TCP port {port}"
            deadline = time.monotonic() + 5
            while process.poll() is None and time.monotonic() < deadline:
                if listening in log.read_text(encoding="utf-8"):
                    print(listening)
                    yield port
                    return
                time.sleep(0.02)
            raise RuntimeError(f"Server startup failed\n{log.read_text(encoding='utf-8')}")
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def cli(client, port, label, steps):
    print(f"\n[{label}]")
    commands = [command for command, _ in steps]
    result = subprocess.run(
        [client, "127.0.0.1", str(port)],
        input="\n".join([*commands, "exit", ""]),
        encoding="utf-8", capture_output=True, env=ENV, timeout=15, check=True,
    )
    output = result.stdout
    require("Connected to server successfully!" in output, "Client connection was not confirmed")
    offset = 0
    for _, expected in steps:
        position = output.find(expected, offset)
        require(position >= 0, f"{label}: missing output {expected!r}\n{output}")
        offset = position + len(expected)
        print(expected)
    return output


def expect_saved_data(demo):
    data = demo / "data"
    def read(name):
        return json.loads((data / f"{name}.json").read_text(encoding="utf-8"))

    showings = {entry["id"]: entry for entry in read("showings")}
    require(set(showings) == {1, 2}, "Rejected showing requests changed the saved schedule")
    require(showings[2]["starts_at"] == "2030-01-15 19:30", "Showing #2 has the wrong time")
    movies = read("movies")
    require(len(movies) == 1 and movies[0]["title"] == "Đại Dương" and
            movies[0]["duration"] == 120 and movies[0]["description"] == "Một chuyến đi biển.",
            "Saved movie differs from the CLI input")
    bookings = read("bookings")
    actual = [(b["id"], b["showing_id"], b["user_id"], b["seats"]) for b in bookings]
    expected = [(1, 2, 3, ["A1", "A2"]), (2, 2, 4, ["B1"])]
    require(actual == expected, f"Unexpected bookings: {actual!r}")
    print("Verified JSON: 1 movie, 2 showings, 2 bookings, seats A1 A2 B1")

    log = (data / "server.log").read_text(encoding="utf-8")
    require('action=LOGIN' in log and '"password":"<redacted>"' in log,
            "Login was not logged with a redacted password")
    for password in ("AdminDemo123", "ManagerDemo123", "BuyerADemo123", "BuyerBDemo123"):
        require(password not in log, "A sample password appeared in server.log")
    booking_receive = re.search(r"^.* RECV fd=(\d+) id=(\d+) action=BOOK_TICKETS.*$", log, re.M)
    require(booking_receive, "BOOK_TICKETS request was not logged")
    fd, request_id = booking_receive.groups()
    booking_send = re.search(
        rf'^.* SEND fd={fd} .*?"id":{request_id},"status":"OK".*?"booking_id":1.*$', log, re.M
    )
    require(booking_send, "Matching booking response was not logged")
    print(booking_receive.group())
    print(booking_send.group())
    print("Verified log: BOOK_TICKETS request and response use the same fd and id")


def main():
    with tempfile.TemporaryDirectory(prefix="it4062-defense-") as directory:
        demo = Path(directory)
        bin_dir = demo / "bin"
        server, client = bin_dir / "server", bin_dir / "client"
        subprocess.run(["make", f"BIN_DIR={bin_dir}", "CFLAGS=-O2 -Wall -Wextra -Werror"],
                       cwd=ROOT, env=ENV, check=True, timeout=60)
        subprocess.run([server, "--init-admin", "admin"], cwd=demo, encoding="utf-8",
                       env={**ENV, "TICKET_ADMIN_PASSWORD": "AdminDemo123"}, check=True, timeout=10)

        with running_server(server, demo) as port:
            cli(client, port, "Admin and roles", [
                ("browse", "NOT_LOGGED_IN:"),
                ("login admin AdminDemo123", "Logged in as ADMIN (user #1)."),
                ("create-user manager BUYER ManagerDemo123", "Created user #2."),
                ("set-role 2 MANAGER", "User #2 now has the MANAGER role."),
                ("set-role 1 BUYER", "PERMISSION_DENIED: At least one admin account must remain."),
                ('add-cinema "Cinema Hanoi" "Hanoi"', "Created cinema #1."),
                ('add-cinema "Cinema Da Nang" "Da Nang"', "Created cinema #2."),
                ('add-theater 1 "Room 1" 6 10', "Created theater #1."),
                ('add-theater 2 "Room 2" 4 8', "Created theater #2."),
                ("logout", "Logged out."),
            ])
            cli(client, port, "Manager and schedule", [
                ("login manager ManagerDemo123", "Logged in as MANAGER (user #2)."),
                ('add-movie "Đại Dương" "Phiêu lưu" 120 "Một chuyến đi biển."', "Created movie #1."),
                ('add-showing 1 1 "2030-01-15 18:00" 2 "2030-01-15 19:00"', "Created showings #1 #2."),
                ('add-showing 1 1 "2030-01-15 19:00"', "SHOWING_CONFLICT:"),
                ('add-showing 1 1 "2030-01-16 18:00" 999 "2030-01-16 18:00"', "NOT_FOUND: Theater not found."),
                ('update-showing 2 starts_at="2030-01-15 19:30"',
                 "Showing #2 updated to theater #2 at 2030-01-15 19:30."),
            ])
            buyer_output = cli(client, port, "Buyer A searches and books", [
                ("register buyer_a BuyerADemo123", "Created user #3."),
                ("register buyer_a BuyerADemo123", "USERNAME_TAKEN:"),
                ("login buyer_a WrongDemo123", "INVALID_CREDENTIALS:"),
                ("login buyer_a BuyerADemo123", "Logged in as BUYER (user #3)."),
                ('search "đẠI dƯƠNG"', "#1 Đại Dương | Phiêu lưu | 120 min"),
                ('search "khong co phim nay"', "No movies found."),
                ('browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30',
                 "#2 Đại Dương | Phiêu lưu | Cinema Da Nang / Room 2 | Da Nang | 2030-01-15 19:30"),
                ("seats 2", "A1  A2"),
                ("book 2 A1 A2", "Booking #1 confirmed."),
                ("seats 2", "XX  XX  A3"),
                ('add-movie "Blocked" "Drama" 90 "Buyer request"', "PERMISSION_DENIED:"),
            ])
            require(len([row for row in buyer_output.splitlines() if " | 2030-01-15 " in row]) == 1,
                    "The combined browse filters must return exactly one showing")
            cli(client, port, "Buyer B tests all-or-nothing", [
                ("register buyer_b BuyerBDemo123", "Created user #4."),
                ("login buyer_b BuyerBDemo123", "Logged in as BUYER (user #4)."),
                ("book 2 B1 A2", "SEAT_UNAVAILABLE: Seat A2 is already booked."),
                ("seats 2", "B1  B2"),
                ("book 2 B1", "Booking #2 confirmed."),
            ])
            cli(client, port, "Manager cannot move a booked showing", [
                ("login manager ManagerDemo123", "Logged in as MANAGER (user #2)."),
                ('update-showing 2 starts_at="2030-01-15 20:00"', "SHOWING_HAS_BOOKINGS:"),
            ])
            expect_saved_data(demo)

        with running_server(server, demo) as port:
            cli(client, port, "Buyer reconnects after server restart", [
                ("seats 2", "NOT_LOGGED_IN:"),
                ("login buyer_a BuyerADemo123", "Logged in as BUYER (user #3)."),
                ("seats 2", "XX  XX  A3"),
                ("seats 2", "XX  B2  B3"),
            ])
        print("\nPASS: IT4062 defense demo")


if __name__ == "__main__":
    main()
