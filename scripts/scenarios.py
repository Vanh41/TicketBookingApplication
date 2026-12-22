"""Các kịch bản tự kiểm thử, đi kèm docs/SELF_TEST.md. Chạy trên Linux hoặc WSL sau khi `make`.

  python3 scripts/scenarios.py list            liệt kê kịch bản
  python3 scripts/scenarios.py 6               chạy kịch bản 6
  python3 scripts/scenarios.py 6 --pause       dừng trước mỗi bước, bấm Enter để đi tiếp
  python3 scripts/scenarios.py all             chạy tất cả rồi in bảng tổng kết
  python3 scripts/scenarios.py sandbox         bật server với dữ liệu mẫu để tự gõ tay
  python3 scripts/scenarios.py sandbox --continue   bật lại, giữ dữ liệu lần trước

Mỗi kịch bản có server, cổng và thư mục tạm riêng, nên không ảnh hưởng dữ liệu thật hay server
đang chạy. Kịch bản dùng đúng bin/client và bin/server. Đặt TICKET_TEST_BIN để thử bản build khác.
Mật khẩu trong tệp này chỉ dùng cho dữ liệu mẫu.
"""

import argparse
import contextlib
import json
import os
from pathlib import Path
import pty
import re
import select
import shutil
import signal
import socket
import subprocess
import sys
import tempfile
import termios
import threading
import time

BIN = Path(os.environ.get("TICKET_TEST_BIN", Path(__file__).resolve().parents[1] / "bin")).resolve()
SANDBOX = Path("/tmp/ticket-sandbox")
PORT = 43636
COLOR = sys.stdout.isatty()

# Mọi kịch bản và sandbox đều bắt đầu từ bộ dữ liệu này.
SEED = {
    "users": [
        {"id": 1, "username": "admin", "password": "Admin1234", "role": "ADMIN"},
        {"id": 2, "username": "manager", "password": "Manager1234", "role": "MANAGER"},
        {"id": 3, "username": "buyer_a", "password": "BuyerA1234", "role": "BUYER"},
        {"id": 4, "username": "buyer_b", "password": "BuyerB1234", "role": "BUYER"},
    ],
    "cinemas": [
        {"id": 1, "name": "Cinema Hanoi", "location": "Hanoi"},
        {"id": 2, "name": "Cinema Da Nang", "location": "Da Nang"},
    ],
    "theaters": [
        {"id": 1, "cinema_id": 1, "name": "Room 1", "rows": 6, "columns": 10},
        {"id": 2, "cinema_id": 2, "name": "Room 1", "rows": 4, "columns": 8},
    ],
    "movies": [
        {"id": 1, "title": "Đại Dương", "genre": "Phiêu lưu", "duration": 120, "description": "Chuyến đi biển."},
        {"id": 2, "title": "Đêm Thành Phố", "genre": "Tâm lý", "duration": 90, "description": ""},
    ],
    "showings": [
        {"id": 1, "movie_id": 1, "theater_id": 1, "starts_at": "2030-01-15 18:00"},
        {"id": 2, "movie_id": 1, "theater_id": 2, "starts_at": "2030-01-15 19:30"},
        {"id": 3, "movie_id": 2, "theater_id": 1, "starts_at": "2030-01-15 20:00"},
        # Suất trong quá khứ, để thử SHOWING_STARTED.
        {"id": 4, "movie_id": 2, "theater_id": 2, "starts_at": "1999-12-29 20:30"},
    ],
    "bookings": [
        {"id": 1, "user_id": 3, "showing_id": 4, "created_at": "1999-12-28 09:00:00",
         "status": "CONFIRMED", "seats": ["A1"]},
    ],
}
PASSWORDS = {user["username"]: user["password"] for user in SEED["users"]}


def paint(code, text):
    return f"\033[{code}m{text}\033[0m" if COLOR else text


def write_seed(home):
    data = home / "data"
    data.mkdir(parents=True)
    for name, rows in SEED.items():
        (data / f"{name}.json").write_text(json.dumps(rows, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


class Client:
    """Một bin/client thật chạy trong terminal giả, nên in ra đúng những gì người dùng thấy."""

    def __init__(self, lab, name):
        self.lab, self.name = lab, name
        self.master, slave = pty.openpty()
        mode = termios.tcgetattr(slave)
        mode[3] &= ~termios.ECHO
        termios.tcsetattr(slave, termios.TCSANOW, mode)
        self.process = subprocess.Popen([BIN / "client", "127.0.0.1", str(lab.port)], cwd=lab.home,
                                        stdin=slave, stdout=slave, stderr=slave)
        os.close(slave)
        self.read()

    def read(self, timeout=10):
        data, deadline = b"", time.monotonic() + timeout
        while not data.endswith(b"tickets> "):
            ready, _, _ = select.select([self.master], [], [], max(0, deadline - time.monotonic()))
            if not ready:
                raise RuntimeError(f"Client {self.name} không trả lời sau {timeout} giây")
            try:
                chunk = os.read(self.master, 65536)
            except OSError:  # client đã thoát
                break
            if not chunk:
                break
            data += chunk
        text = re.sub(r"\x1b\[[0-9;?]*[A-Za-z]", "", data.decode("utf-8", "replace"))
        return [line.rstrip() for line in text.replace("\r", "").replace("tickets> ", "").split("\n")]

    def run(self, command, *expected, absent=()):
        """Gõ một lệnh, in frame và kết quả, rồi kiểm tra các đoạn chữ phải có."""
        self.lab.pause()
        print(f"\n  {paint('1;36', self.name + '>')} {paint('1', command)}")
        os.write(self.master, command.encode() + b"\n")
        lines = self.read()
        # Bỏ menu được vẽ lại, chỉ giữ frame và kết quả.
        first = next((i for i, line in enumerate(lines) if "] SEND" in line), None)
        shown, in_menu = [], False
        for line in lines[first:] if first is not None else lines[-2:]:
            if line.strip().startswith("────"):
                in_menu = True
            elif "] SEND" in line or line.startswith("Account created"):
                in_menu = False
            if line and not in_menu:
                shown.append(line)
        for line in shown:
            print("    " + (paint("2", line) if re.match(r"\[.*\] (SEND|RECV)", line) else line))
        output = "\n".join(shown)
        for text in expected:
            self.lab.check(f"có “{text}”", text in output)
        for text in absent:
            self.lab.check(f"không có “{text}”", text not in output)
        return output

    def login(self, username=None):
        username = username or self.name
        self.run(f"login {username} {PASSWORDS[username]}", "Logged in as")
        return self

    def close(self):
        self.process.kill()
        self.process.wait()
        os.close(self.master)


class Raw:
    """Socket TCP thô: tự ghép frame, dùng khi cần thứ mà client bình thường không gửi."""

    def __init__(self, lab, name="raw"):
        self.lab, self.name, self.id, self.buffer = lab, name, 0, b""
        self.socket = socket.create_connection(("127.0.0.1", lab.port), 10)

    def send(self, data, show=True):
        if show:
            print(f"    {self.name} gửi  {data if len(data) < 160 else data[:60] + b'...'} ({len(data)} byte)")
        self.socket.sendall(data)

    def receive(self, timeout=10, show=True):
        """Trả về một phản hồi, hoặc None khi server đóng kết nối."""
        self.socket.settimeout(timeout)
        while b"\n" not in self.buffer:
            try:
                chunk = self.socket.recv(65536)
            except ConnectionResetError:
                chunk = b""
            if not chunk:
                return None
            self.buffer += chunk
        line, self.buffer = self.buffer.split(b"\n", 1)
        if show:
            print(f"    {self.name} nhận {line.decode()}")
        return json.loads(line)

    def silent(self, seconds):
        """True nếu server chưa gửi gì trong khoảng thời gian này."""
        return not self.buffer and not select.select([self.socket], [], [], seconds)[0]

    def call(self, action, show=False, **data):
        self.id += 1
        self.send(frame(self.id, action, **data), show)
        return self.receive(show=show)

    def login(self, username):
        self.lab.require(self.call("LOGIN", username=username, password=PASSWORDS[username])["status"] == "OK")
        return self

    def close(self):
        self.socket.close()


def frame(request_id, action, **data):
    return json.dumps({"id": request_id, "action": action, "data": data}, ensure_ascii=False).encode() + b"\n"


def code(reply):
    return "đóng kết nối" if reply is None else reply["status"] if reply["status"] == "OK" else reply["error"]["code"]


class Lab:
    """Server riêng của một kịch bản cùng các phép kiểm tra."""

    def __init__(self, step_by_step):
        self.step_by_step, self.passed, self.failed = step_by_step, 0, []
        self.home = Path(tempfile.mkdtemp(prefix="ticket-scenario-"))
        self.server, self.port, self.opened = None, 0, []
        write_seed(self.home)

    def start(self, **env):
        with socket.socket() as probe:
            probe.bind(("127.0.0.1", 0))
            self.port = probe.getsockname()[1]
        console = self.home / "console.txt"
        with console.open("w") as out:
            self.server = subprocess.Popen([BIN / "server", str(self.port)], cwd=self.home, stdout=out,
                                           stderr=subprocess.STDOUT, env={**os.environ, **env})
        deadline = time.monotonic() + 5
        while "listening" not in console.read_text(errors="replace"):
            if self.server.poll() is not None or time.monotonic() > deadline:
                raise RuntimeError("Server không khởi động được: " + console.read_text(errors="replace"))
            time.sleep(0.02)

    def stop(self, sig=signal.SIGTERM):
        if self.server and self.server.poll() is None:
            self.server.send_signal(sig)
            self.server.wait(timeout=5)

    def cleanup(self):
        for connection in self.opened:
            with contextlib.suppress(OSError):
                connection.close()
        self.stop()
        shutil.rmtree(self.home, ignore_errors=True)

    def client(self, name):
        self.opened.append(Client(self, name))
        return self.opened[-1]

    def raw(self, name="raw"):
        self.opened.append(Raw(self, name))
        return self.opened[-1]

    def rows(self, name):
        return json.loads((self.home / "data" / f"{name}.json").read_text(encoding="utf-8"))

    def taken(self, showing_id):
        """Các ghế đã xác nhận, đọc thẳng từ bookings.json."""
        return sorted(seat for booking in self.rows("bookings") for seat in booking["seats"]
                      if booking["showing_id"] == showing_id and booking["status"] == "CONFIRMED")

    def log(self):
        return (self.home / "data" / "server.log").read_text(encoding="utf-8", errors="replace")

    def pause(self):
        if self.step_by_step:
            input(paint("2", "\n  [Enter để chạy bước tiếp theo] "))

    def step(self, text):
        self.pause()
        print(f"\n  {paint('1;33', '●')} {text}")

    def check(self, text, condition):
        if condition:
            self.passed += 1
        else:
            self.failed.append(text)
        print("    " + (paint("32", "✓ " + text) if condition else paint("1;31", "✗ KHÔNG ĐẠT: " + text)))

    @staticmethod
    def require(condition):
        if not condition:
            raise RuntimeError("Bước chuẩn bị của kịch bản thất bại")


SCENARIOS = []


def scenario(title, **env):
    def register(function):
        SCENARIOS.append((title, env, function))
        return function
    return register


@scenario("Đăng ký, đăng nhập, đăng xuất")
def accounts(lab):
    guest = lab.client("guest")
    guest.run('search "Đại Dương"', "NOT_LOGGED_IN")
    guest.run("login khach_moi KhachMoi1234", "INVALID_CREDENTIALS")
    guest.run("register khach_moi KhachMoi1234", "Created user #5.", "Logged in as BUYER (user #5).")
    guest.run("logout", "Logged out.")
    guest.run("register khach_moi KhachMoi1234", "USERNAME_TAKEN")
    guest.run("register ab 123", "INVALID_REQUEST")
    guest.run("login khach_moi SaiMatKhau1", "INVALID_CREDENTIALS")
    lab.step("Đọc users.json: tài khoản tự đăng ký luôn là BUYER")
    user = lab.rows("users")[-1]
    lab.check("có đúng 5 tài khoản, tài khoản cuối là khach_moi/BUYER",
              len(lab.rows("users")) == 5 and (user["username"], user["role"]) == ("khach_moi", "BUYER"))


@scenario("Phân quyền, đổi role có hiệu lực ngay")
def roles(lab):
    buyer = lab.client("buyer_b").login()
    buyer.run('add-movie "Phim X" "Hài" 90 "Thử quyền"', "PERMISSION_DENIED")
    admin = lab.client("admin").login()
    admin.run("book 2 A1", "PERMISSION_DENIED")
    admin.run("set-role 4 MANAGER", "User #4 now has the MANAGER role.")
    lab.step("buyer_b KHÔNG đăng nhập lại, gửi đúng lệnh lúc nãy bị từ chối")
    buyer.run('add-movie "Phim X" "Hài" 90 "Thử quyền"', "Created movie #3.")
    admin.run("set-role 1 BUYER", "PERMISSION_DENIED: At least one admin account must remain.")
    admin.run("set-role 999 BUYER", "NOT_FOUND")
    admin.run("create-user nhanvien MANAGER NhanVien1234", "Created user #5.")


@scenario("Admin tạo rạp, phòng chiếu")
def venues(lab):
    admin = lab.client("admin").login()
    admin.run('add-cinema "Cinema Hue" "Hue"', "Created cinema #3.")
    admin.run('add-theater 3 "Room 1" 26 20', "Created theater #3.")
    admin.run('add-theater 3 "Room 2" 27 20', "INVALID_REQUEST")
    admin.run('add-theater 999 "Room 1" 5 5', "NOT_FOUND")
    admin.run("theaters cinema_id=3", "26x20")
    lab.check("theaters.json chỉ thêm một phòng hợp lệ", len(lab.rows("theaters")) == 3)


@scenario("Manager xếp lịch, trùng giờ, lô suất chiếu")
def schedule(lab):
    manager = lab.client("manager").login()
    manager.run('add-showing 1 1 "2030-01-15 19:59"', "SHOWING_CONFLICT")
    manager.run('add-showing 1 1 "2030-01-15 21:30"', "Created showings #5.")
    lab.step("Suất #3 (90 phút, từ 20:00) hết lúc 21:30, nên suất mới bắt đầu đúng 21:30 vẫn hợp lệ")
    manager.run('add-showing 1 1 "2030-02-01 18:00" 999 "2030-02-01 18:00"', "NOT_FOUND: Theater not found.")
    lab.check("lô có một phòng sai thì không suất nào được lưu (vẫn 5 suất)", len(lab.rows("showings")) == 5)
    manager.run('add-showing 1 1 "2030-02-01 18:00" 2 "2030-02-01 18:00"', "Created showings #6 #7.")
    manager.run('update-showing 3 starts_at="2030-01-15 19:00"', "SHOWING_CONFLICT")
    manager.run("update-showing 6 theater_id=2", "SHOWING_CONFLICT")
    manager.run('update-showing 6 starts_at="2030-02-01 21:00"', "Showing #6 updated")
    manager.run('add-showing 1 1 "1999-12-29 20:30"', "INVALID_REQUEST: A showing must start in the future.")


@scenario("Tìm phim và lọc suất chiếu")
def search(lab):
    buyer = lab.client("buyer_a").login()
    buyer.run('search "đẠI"', "#1 Đại Dương")
    buyer.run('search "khong co"', "No movies found.")
    buyer.run('browse location="Hanoi"', "#1 ", "#3 ", absent=["#2 "])
    buyer.run('browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30', "#2 ", absent=["#1 ", "#3 "])
    buyer.run('browse location="Paris"', "INVALID_FILTER")
    buyer.run("browse date=2030-02-30", "INVALID_FILTER")


@scenario("Đặt nhiều ghế, được hết hoặc không được ghế nào")
def booking(lab):
    a, b = lab.client("buyer_a").login(), lab.client("buyer_b").login()
    a.run("seats 2", "A1  A2")
    a.run("book 2 A1 A2", "Booking #2 confirmed.")
    b.run("book 2 B1 A2", "SEAT_UNAVAILABLE: Seat A2")
    lab.check("B1 không bị giữ dù A2 làm hỏng lượt đặt; bookings.json chỉ có A1 A2", lab.taken(2) == ["A1", "A2"])
    b.run("book 2 B1", "Booking #3 confirmed.")
    b.run("book 2 C1 C1", "INVALID_REQUEST: Select each seat only once.")
    b.run("book 2 E1", "INVALID_REQUEST: At least one seat is outside")
    eleven = ["A3", "A4", "A5", "A6", "A7", "A8", "B2", "B3", "B4", "B5", "B6"]
    b.run("book 2 " + " ".join(eleven), "Usage: book")
    lab.step("Client đã tự chặn 11 ghế, không có dòng SEND. Gửi thẳng qua socket để thử server")
    reply = lab.raw("socket").login("buyer_b").call("BOOK_TICKETS", True, showing_id=2, seats=eleven)
    lab.check("server cũng từ chối, không dựa vào client", code(reply) == "INVALID_REQUEST")
    b.run("book 4 B1", "SHOWING_STARTED")
    b.run("seats 2", "XX  XX  A3", "XX  B2")
    lab.check("bookings.json có đúng A1 A2 B1", lab.taken(2) == ["A1", "A2", "B1"])


@scenario("Nhiều người tranh một ghế cùng lúc")
def race(lab):
    def together(requests):
        """Mỗi (kết nối, ghế) một luồng, cùng chờ ở barrier rồi gửi một lượt."""
        barrier, replies = threading.Barrier(len(requests)), [None] * len(requests)

        def book(index, connection, seats):
            barrier.wait()
            replies[index] = connection.call("BOOK_TICKETS", showing_id=1, seats=seats)
        threads = [threading.Thread(target=book, args=(i, *request)) for i, request in enumerate(requests)]
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        return replies

    lab.step("buyer_a xin B1 B2, buyer_b xin B3 B2: cùng cần B2")
    a, b = lab.raw("buyer_a").login("buyer_a"), lab.raw("buyer_b").login("buyer_b")
    replies = together([(a, ["B1", "B2"]), (b, ["B3", "B2"])])
    for name, reply in zip(("buyer_a", "buyer_b"), replies):
        print(f"    {name} nhận {json.dumps(reply, ensure_ascii=False)}")
    lab.check("một người được, một người nhận SEAT_UNAVAILABLE",
              sorted(map(code, replies)) == ["OK", "SEAT_UNAVAILABLE"])
    winner = ["B1", "B2"] if code(replies[0]) == "OK" else ["B2", "B3"]
    lab.check(f"bookings.json chỉ có ghế của người thắng: {' '.join(winner)}", lab.taken(1) == winner)

    seats = [f"{row}{column}" for row in "CDEF" for column in range(1, 11)]
    lab.step(f"{len(seats)} vòng, mỗi vòng 8 kết nối cùng xin một ghế trống")
    rivals = [lab.raw(f"kết nối {i}").login("buyer_a" if i % 2 else "buyer_b") for i in range(8)]
    winners = [[code(reply) for reply in together([(r, [seat]) for r in rivals])].count("OK") for seat in seats]
    print(f"    số người thắng ở từng vòng: {' '.join(map(str, winners))}")
    lab.check("vòng nào cũng có đúng một người thắng", winners == [1] * len(seats))
    taken = lab.taken(1)
    print(f"    bookings.json: {len(taken)} lượt ghế đã lưu, {len(set(taken))} ghế khác nhau")
    lab.check("không ghế nào bị bán hai lần, không lượt nào bị mất", taken == sorted(winner + seats))


@scenario("Sơ đồ ghế cũ và suất đã có người đặt")
def stale_map(lab):
    buyer, manager = lab.client("buyer_a").login(), lab.client("manager").login()
    buyer.run("seats 3", "2030-01-15 20:00")
    manager.run('update-showing 3 starts_at="2030-01-15 20:30"', "Showing #3 updated")
    lab.step("buyer_a vẫn đang nhìn sơ đồ của suất 20:00. Xem expected_showing trong dòng SEND")
    buyer.run("book 3 C1", "SHOWING_CHANGED")
    buyer.run("seats 3", "2030-01-15 20:30")
    buyer.run("book 3 C1", "Booking #2 confirmed.")
    manager.run('update-showing 3 starts_at="2030-01-15 21:00"', "SHOWING_HAS_BOOKINGS")


@scenario("Lịch sử và hủy vé")
def cancel(lab):
    a, b = lab.client("buyer_a").login(), lab.client("buyer_b").login()
    a.run("book 2 A1 A2", "Booking #2 confirmed.")
    b.run("cancel-booking 2", "NOT_FOUND: Booking not found.")
    b.run("bookings", absent=["#2 "])
    a.run("cancel-booking 2", "Booking #2 cancelled.")
    a.run("cancel-booking 2", "Booking #2 cancelled.")
    a.run("bookings", "CANCELLED")
    b.run("book 2 A1", "Booking #3 confirmed.")
    a.run("cancel-booking 1", "SHOWING_STARTED")
    saved = {row["id"]: row["status"] for row in lab.rows("bookings")}
    lab.check("lượt #2 vẫn nằm trong bookings.json, trạng thái CANCELLED", saved[2] == "CANCELLED")


@scenario("Ghép frame trên TCP")
def framing(lab):
    raw = lab.raw()
    lab.step("Một frame gửi thành hai mảnh: server phải đợi tới LF")
    raw.send(b'{"id":1,"action":"LOG')
    lab.check("chưa có LF thì server chưa trả lời", raw.silent(0.7))
    raw.send(b'OUT","data":{}}\n')
    lab.check("đủ LF thì trả lời đúng id 1", raw.receive()["id"] == 1)
    lab.step("Ba frame dính trong một lần gửi, frame giữa không phải JSON")
    raw.send(frame(2, "LOGOUT") + b"khong phai json\n" + frame(3, "FLY"))
    replies = [raw.receive() for _ in range(3)]
    lab.check("ba phản hồi đúng thứ tự: id 2, null, 3", [reply["id"] for reply in replies] == [2, None, 3])
    lab.check("frame lỗi không làm đứt kết nối",
              [code(reply) for reply in replies] == ["NOT_LOGGED_IN", "INVALID_REQUEST", "UNKNOWN_ACTION"])
    lab.step("Cắt đúng giữa hai byte UTF-8 của chữ Đ")
    raw.login("manager")
    data = frame(50, "ADD_MOVIE", title="Đảo Xa", genre="Phiêu lưu", duration=100, description="")
    cut = data.index("Đ".encode()) + 1
    raw.send(data[:cut])
    time.sleep(0.2)
    raw.send(data[cut:])
    lab.check("phim được tạo", code(raw.receive()) == "OK")
    lab.check("movies.json lưu đúng chữ Đảo Xa", lab.rows("movies")[-1]["title"] == "Đảo Xa")
    lab.step("Giới hạn 4096 byte, tính cả LF")
    base = frame(51, "LOGOUT")[:-1]
    raw.send(base + b" " * (4096 - len(base)) + b"\n")
    lab.check("frame 4097 byte bị từ chối", code(raw.receive()) == "MESSAGE_TOO_LARGE")
    raw.send(base + b" " * (4095 - len(base)) + b"\n")
    lab.check("frame 4096 byte được nhận, trên cùng kết nối", code(raw.receive()) == "OK")


@scenario("Timeout, client treo không chặn người khác", TICKET_FRAME_TIMEOUT="3", TICKET_IDLE_TIMEOUT="6")
def timeouts(lab):
    lab.step("Server này đặt: frame gửi dở 3 giây, phiên rảnh 6 giây (mặc định là 30 giây và 30 phút)")
    stuck, idle, other = lab.raw("gửi dở"), lab.raw("im lặng"), lab.raw("bình thường").login("buyer_a")
    start = time.monotonic()
    stuck.send(b'{"id":1,"action":"GET_SEA')
    reply = other.call("SEARCH_MOVIES", title="Đại", show=True)
    lab.check("client khác vẫn được phục vụ trong lúc đó", code(reply) == "OK" and time.monotonic() - start < 1)
    lab.check("server đóng kết nối gửi dở mà không trả lời", stuck.receive() is None)
    elapsed = time.monotonic() - start
    lab.check(f"đóng sau {elapsed:.1f} giây (mong đợi khoảng 3)", 2.5 < elapsed < 4.5)
    lab.check("kết nối im lặng cũng bị đóng", idle.receive() is None)
    elapsed = time.monotonic() - start
    lab.check(f"đóng sau {elapsed:.1f} giây (mong đợi khoảng 6)", 5.5 < elapsed < 7.5)
    for line in [line for line in lab.log().splitlines() if "TIMEOUT" in line]:
        print("    server.log:", line)
    lab.check("server.log ghi TIMEOUT ... incomplete request", "incomplete request" in lab.log())


@scenario("Mất kết nối giữa chừng khi đặt vé")
def disconnect(lab):
    request = frame(2, "BOOK_TICKETS", showing_id=2, seats=["A1", "A2"])
    lab.step("Gửi thiếu LF rồi ngắt: chưa đủ frame, không được đặt")
    raw = lab.raw("buyer_a").login("buyer_a")
    raw.send(request[:-1])
    raw.close()
    time.sleep(0.3)
    lab.check("bookings.json chưa có ghế nào của suất 2", lab.taken(2) == [])
    lab.step("Gửi đủ frame rồi ngắt ngay, không đọc phản hồi: server vẫn xử lý")
    raw = lab.raw("buyer_a").login("buyer_a")
    raw.send(request)
    raw.close()
    time.sleep(0.3)
    lab.check("bookings.json có A1 A2", lab.taken(2) == ["A1", "A2"])
    lab.step("Buyer không biết đã đặt được chưa, nên kết nối lại, xem lịch sử, thử gửi lại")
    buyer = lab.client("buyer_a").login()
    buyer.run("bookings", "Booking #2", "Seats: A1 A2")
    buyer.run("book 2 A1 A2", "SEAT_UNAVAILABLE")


@scenario("Server chết đột ngột, ổ đĩa không ghi được")
def recovery(lab):
    buyer = lab.client("buyer_a").login()
    buyer.run("book 2 A1 A2", "Booking #2 confirmed.")
    lab.step("Giết server bằng SIGKILL (kill -9) ngay sau khi báo thành công, rồi bật lại")
    lab.stop(signal.SIGKILL)
    lab.start()
    buyer = lab.client("buyer_a")
    buyer.run("seats 2", "NOT_LOGGED_IN")
    buyer.login()
    buyer.run("seats 2", "XX  XX  A3")
    lab.step("Bỏ quyền ghi của thư mục data rồi thử đặt")
    if os.geteuid() == 0:
        print("    Bỏ qua: root luôn ghi được. Chạy bằng user thường để thử bước này.")
        return
    data = lab.home / "data"
    before = (data / "bookings.json").read_bytes()
    data.chmod(0o500)
    try:
        buyer.run("book 2 B1", "INTERNAL_ERROR")
        lab.check("bookings.json không đổi một byte", (data / "bookings.json").read_bytes() == before)
    finally:
        data.chmod(0o700)
    buyer.run("book 2 B1", "Booking #3 confirmed.")


@scenario("Chặn dò mật khẩu")
def brute_force(lab):
    guest = lab.client("guest")
    for _ in range(5):
        guest.run("login buyer_a SaiMatKhau1", "INVALID_CREDENTIALS")
    guest.run("login buyer_a BuyerA1234", "TOO_MANY_ATTEMPTS")
    lab.step("Mật khẩu ĐÚNG cũng phải chờ 30 giây. Tài khoản khác không bị ảnh hưởng:")
    guest.run("login buyer_b BuyerB1234", "Logged in as BUYER")


@scenario("Đủ 100 kết nối")
def full_server(lab):
    lab.step("Mở 100 kết nối, rồi mở thêm kết nối thứ 101")
    connections = [lab.raw(f"kết nối {i + 1}") for i in range(100)]
    lab.require(all(c.call("LOGOUT")["id"] for c in connections))
    extra = lab.raw("kết nối 101")
    lab.check("kết nối 101 nhận SERVER_BUSY", code(extra.receive()) == "SERVER_BUSY")
    lab.check("rồi bị đóng", extra.receive() is None)
    lab.check("kết nối 1 vẫn dùng được", code(connections[0].call("LOGOUT")) == "NOT_LOGGED_IN")
    lab.step("Đóng một kết nối, thử lại")
    connections[-1].close()
    time.sleep(0.3)
    lab.check("client mới vào được", code(lab.raw("client mới").call("LOGOUT", show=True)) == "NOT_LOGGED_IN")


@scenario("Log và chỗ chưa an toàn")
def logs(lab):
    buyer = lab.client("buyer_a").login()
    buyer.run("book 2 A1", "Booking #2 confirmed.")
    lab.step("data/server.log của server")
    log = lab.log()
    for line in log.splitlines():
        print("   ", line)
    lab.check("có cả RECV và SEND của BOOK_TICKETS",
              all(re.search(rf"{word} .*action=BOOK_TICKETS", log) for word in ("RECV", "SEND")))
    lab.check("mật khẩu trong log đã thay bằng <redacted>", "<redacted>" in log and "BuyerA1234" not in log)
    lab.step("Hạn chế đã biết: mật khẩu nằm nguyên văn ở hai chỗ khác")
    lab.check("users.json chứa mật khẩu nguyên văn", lab.rows("users")[2]["password"] == "BuyerA1234")
    lab.check("màn hình server (trace) in mật khẩu", "BuyerA1234" in (lab.home / "console.txt").read_text())


def run_scenario(number, step_by_step):
    title, env, function = SCENARIOS[number - 1]
    print("\n" + paint("1;44", f" Kịch bản {number}: {title} "))
    lab = Lab(step_by_step)
    try:
        lab.start(**env)
        function(lab)
    except (RuntimeError, OSError) as error:
        lab.check(f"kịch bản chạy tới cuối ({error})", False)
    finally:
        lab.cleanup()
    print(f"\n  Kịch bản {number}: {lab.passed} đạt, {len(lab.failed)} không đạt")
    return lab


def sandbox(keep):
    marker = SANDBOX / ".ticket-sandbox"
    if SANDBOX.exists() and not marker.exists():
        sys.exit(f"{SANDBOX} đã có nhưng không do script này tạo. Hãy đổi tên nó trước.")
    # Thử cổng trước khi tạo lại dữ liệu, để không xóa dữ liệu của sandbox đang chạy.
    with socket.socket() as probe:
        probe.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        try:
            probe.bind(("", PORT))
        except OSError:
            sys.exit(f"Cổng {PORT} đang bận: có server khác đang chạy. Dừng nó bằng Ctrl+C trước.")
    if keep and marker.exists():
        print("Giữ dữ liệu của lần trước.")
    else:
        shutil.rmtree(SANDBOX, ignore_errors=True)
        write_seed(SANDBOX)
        marker.touch()
        print("Đã tạo dữ liệu mẫu mới.")
    print(f"Dữ liệu: {SANDBOX}/data\nTài khoản: " + ", ".join(f"{u}/{p}" for u, p in PASSWORDS.items()))
    print(f"Mở terminal khác, chạy: ./bin/client 127.0.0.1 {PORT}\nDừng server: Ctrl+C\n", flush=True)
    os.chdir(SANDBOX)
    os.environ.setdefault("TICKET_FRAME_TIMEOUT", "10")
    os.execv(BIN / "server", [str(BIN / "server"), str(PORT)])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", nargs="+", metavar="list|all|sandbox|SỐ")
    parser.add_argument("--pause", action="store_true", help="bấm Enter trước mỗi bước")
    parser.add_argument("--continue", dest="keep", action="store_true", help="sandbox: giữ dữ liệu lần trước")
    options = parser.parse_args()
    if options.what == ["list"]:
        for number, (title, _, _) in enumerate(SCENARIOS, 1):
            print(f"{number:3}  {title}")
        return
    if not (BIN / "server").exists() or not (BIN / "client").exists():
        sys.exit(f"Chưa có chương trình trong {BIN}. Chạy `make` trước.")
    if options.what == ["sandbox"]:
        sandbox(options.keep)
    if options.what == ["all"]:
        numbers = range(1, len(SCENARIOS) + 1)
    else:
        try:
            numbers = [int(word) for word in options.what]
        except ValueError:
            parser.error("dùng list, all, sandbox hoặc số của kịch bản")
        if not all(1 <= number <= len(SCENARIOS) for number in numbers):
            parser.error(f"kịch bản có số từ 1 đến {len(SCENARIOS)}")
    results = [(number, run_scenario(number, options.pause)) for number in numbers]
    print("\n" + paint("1", "Tổng kết"))
    for number, lab in results:
        mark = paint("32", "ĐẠT      ") if not lab.failed else paint("1;31", "KHÔNG ĐẠT")
        print(f"  {mark} {number:3}  {SCENARIOS[number - 1][0]} ({lab.passed}/{lab.passed + len(lab.failed)})")
        for text in lab.failed:
            print(f"               ✗ {text}")
    sys.exit(any(lab.failed for _, lab in results))


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        sys.exit("\nĐã dừng.")
