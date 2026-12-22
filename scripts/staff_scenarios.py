"""Kịch bản kiểm thử cho Admin và Manager, đi kèm docs/STAFF_TEST.md. Chạy trên Linux hoặc WSL sau `make`.

  python3 scripts/staff_scenarios.py list          liệt kê kịch bản
  python3 scripts/staff_scenarios.py A2            chạy kịch bản A2
  python3 scripts/staff_scenarios.py A2 --pause    bấm Enter trước mỗi bước
  python3 scripts/staff_scenarios.py admin         chạy các kịch bản Admin (A1, A2...)
  python3 scripts/staff_scenarios.py manager       chạy các kịch bản Manager (M1, M2...)
  python3 scripts/staff_scenarios.py all           chạy tất cả

Dùng chung server riêng, dữ liệu mẫu và client thật với scenarios.py, nên không đụng dữ liệu thật.
"""

import argparse
import sys
import threading

from scenarios import BIN, Lab, code, paint

SCENARIOS = {}


def scenario(key, title):
    def register(function):
        SCENARIOS[key] = (title, function)
        return function
    return register


def together(*calls):
    """Chạy các hàm cùng lúc, trả về kết quả theo đúng thứ tự."""
    barrier, results = threading.Barrier(len(calls)), [None] * len(calls)

    def work(index):
        barrier.wait()
        results[index] = calls[index]()

    threads = [threading.Thread(target=work, args=(i,)) for i in range(len(calls))]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    return results


# ---------------------------------------------------------------- Admin

@scenario("A1", "Tạo tài khoản")
def create_users(lab):
    admin = lab.client("admin").login()
    admin.run("create-user quanly2 MANAGER QuanLy1234", "Created user #5.")
    admin.run("create-user admin2 ADMIN Admin21234", "Created user #6.")
    admin.run("create-user khach BUYER Khach1234", "Created user #7.")
    lab.step("Các trường hợp phải bị từ chối")
    admin.run("create-user quanly2 BUYER Khac12345", "USERNAME_TAKEN")
    admin.run("create-user ab BUYER Khach1234", "INVALID_REQUEST")
    admin.run("create-user khach2 BUYER 12345", "INVALID_REQUEST")
    admin.run("create-user khach2 BOSS Khach1234", "INVALID_REQUEST")
    lab.check("users.json có đúng 7 tài khoản", len(lab.rows("users")) == 7)
    lab.step("Tài khoản mới đăng nhập được với đúng vai trò")
    lab.client("quanly2").run("login quanly2 QuanLy1234", "Logged in as MANAGER (user #5).")


@scenario("A2", "Đổi vai trò, có hiệu lực ngay")
def change_roles(lab):
    admin, buyer = lab.client("admin").login(), lab.client("buyer_b").login()
    manager = lab.client("manager").login()
    lab.step("Nâng quyền: buyer_b không cần đăng nhập lại")
    buyer.run('add-movie "Phim X" "Hài" 90 ""', "PERMISSION_DENIED")
    admin.run("set-role 4 MANAGER", "User #4 now has the MANAGER role.")
    buyer.run('add-movie "Phim X" "Hài" 90 ""', "Created movie #3.")
    lab.step("Hạ quyền: manager đang kết nối mất quyền ngay")
    admin.run("set-role 2 BUYER", "User #2 now has the BUYER role.")
    manager.run('add-movie "Phim Y" "Hài" 90 ""', "PERMISSION_DENIED")
    lab.step("Đầu vào sai")
    admin.run("set-role 999 BUYER", "NOT_FOUND")
    admin.run("set-role 3 BOSS", "INVALID_REQUEST")
    lab.check("buyer_a vẫn là BUYER", lab.rows("users")[2]["role"] == "BUYER")


@scenario("A3", "Luôn còn ít nhất một Admin")
def last_admin(lab):
    admin = lab.client("admin").login()
    admin.run("set-role 1 BUYER", "PERMISSION_DENIED: At least one admin account must remain.")
    admin.run("create-user admin2 ADMIN Admin21234", "Created user #5.")
    admin.run("set-role 1 BUYER", "User #1 now has the BUYER role.")
    admin.run('add-cinema "Cinema X" "Hue"', "PERMISSION_DENIED")
    lab.step("admin2 giờ là Admin duy nhất, nên cũng không tự hạ quyền được")
    second = lab.client("admin2")
    second.run("login admin2 Admin21234", "Logged in as ADMIN (user #5).")
    second.run("set-role 5 MANAGER", "PERMISSION_DENIED")


@scenario("A4", "Tạo rạp")
def cinemas(lab):
    admin = lab.client("admin").login()
    admin.run('add-cinema "Rạp Huế" "Huế"', "Created cinema #3.")
    admin.run("cinemas", "#3 Rạp Huế | Huế")
    lab.step("Ca biên: địa điểm dài tối đa 30 ký tự, tính theo ký tự chứ không theo byte")
    admin.run(f'add-cinema "Rạp dài" "{"ế" * 30}"', "Created cinema #4.")
    admin.run(f'add-cinema "Rạp dài" "{"ế" * 31}"', "INVALID_REQUEST")
    admin.run('add-cinema "" "Huế"', "INVALID_REQUEST")
    lab.check("cinemas.json có đúng 4 rạp", len(lab.rows("cinemas")) == 4)
    lab.step("Điểm cần biết: server chưa chặn hai rạp trùng cả tên lẫn địa điểm")
    admin.run('add-cinema "Rạp Huế" "Huế"', "Created cinema #5.")


@scenario("A5", "Tạo phòng chiếu")
def theaters(lab):
    admin = lab.client("admin").login()
    admin.run('add-theater 1 "Phòng nhỏ nhất" 1 1', "Created theater #3.")
    admin.run('add-theater 1 "Phòng lớn nhất" 26 20', "Created theater #4.")
    admin.run("theaters cinema_id=1", "1x1 seats", "26x20 seats", absent=("Cinema Da Nang",))
    lab.step("Vượt giới hạn hoặc sai rạp")
    admin.run('add-theater 1 "Quá nhiều hàng" 27 20', "INVALID_REQUEST")
    admin.run('add-theater 1 "Quá nhiều cột" 26 21', "INVALID_REQUEST")
    admin.run('add-theater 999 "Phòng 1" 5 5', "NOT_FOUND: Cinema not found.")
    admin.run("theaters cinema_id=999", "NOT_FOUND")
    lab.step("Số hàng bằng 0: client chặn từ đầu, nên gửi thẳng bằng socket để thử server")
    admin.run('add-theater 1 "Phòng 0" 0 5', "Usage: add-theater", absent=("SEND",))
    raw = lab.raw().login("admin")
    reply = raw.call("ADD_THEATER", show=True, cinema_id=1, name="Phòng 0", rows=0, columns=5)
    lab.check("server cũng từ chối", code(reply) == "INVALID_REQUEST")
    lab.check("theaters.json có đúng 4 phòng", len(lab.rows("theaters")) == 4)


ADMIN_ACTIONS = {
    "CREATE_USER": {"username": "hacker", "password": "Hacker1234", "role": "ADMIN"},
    "SET_ROLE": {"user_id": 3, "new_role": "ADMIN"},
    "ADD_CINEMA": {"name": "X", "location": "Y"},
    "ADD_THEATER": {"cinema_id": 1, "name": "X", "rows": 5, "columns": 5},
}
MANAGER_ACTIONS = {
    "ADD_MOVIE": {"title": "X", "genre": "Y", "description": "", "duration": 90},
    "ADD_SHOWING": {"movie_id": 1, "slots": [{"theater_id": 1, "starts_at": "2031-01-01 10:00"}]},
    "UPDATE_SHOWING": {"showing_id": 1, "starts_at": "2031-01-01 10:00"},
}
BUYER_ACTIONS = {
    "GET_SEATS": {"showing_id": 2},
    "BOOK_TICKETS": {"showing_id": 2, "seats": ["A1"]},
    "LIST_BOOKINGS": {},
    "CANCEL_BOOKING": {"booking_id": 1},
}


def refuse(lab, who, actions, expected="PERMISSION_DENIED"):
    raw = lab.raw(who)
    if who != "guest":
        raw.login(who)
    for action, data in actions.items():
        lab.check(f"{who} gửi {action}: {expected}", code(raw.call(action, **data)) == expected)


@scenario("A6", "Ranh giới quyền của Admin")
def admin_boundary(lab):
    names = ("users", "cinemas", "theaters", "movies", "showings", "bookings")
    before = {name: lab.rows(name) for name in names}
    lab.step("Vai trò khác gửi thẳng action của Admin qua socket, không qua menu của client")
    refuse(lab, "guest", ADMIN_ACTIONS, "NOT_LOGGED_IN")
    refuse(lab, "buyer_a", ADMIN_ACTIONS)
    refuse(lab, "manager", ADMIN_ACTIONS)
    lab.step("Admin cũng không làm thay Manager và Buyer")
    refuse(lab, "admin", {**MANAGER_ACTIONS, **BUYER_ACTIONS, "SEARCH_MOVIES": {"title": "a"}})
    lab.check("không tệp dữ liệu nào thay đổi", before == {name: lab.rows(name) for name in names})


@scenario("A7", "Hai Admin thao tác cùng lúc")
def admin_race(lab):
    first = lab.raw("admin").login("admin")
    lab.require(code(first.call("CREATE_USER", username="admin2", password="Admin21234", role="ADMIN")) == "OK")
    second = lab.raw("admin2")
    lab.require(code(second.call("LOGIN", username="admin2", password="Admin21234")) == "OK")
    lab.step("20 vòng: hai Admin cùng tạo một tên tài khoản")
    winners = []
    for number in range(20):
        user = {"username": f"trung_{number}", "password": "Trung1234", "role": "BUYER"}
        replies = together(lambda: first.call("CREATE_USER", **user), lambda: second.call("CREATE_USER", **user))
        winners.append(sorted(map(code, replies)))
    lab.check("vòng nào cũng một OK, một USERNAME_TAKEN", all(w == ["OK", "USERNAME_TAKEN"] for w in winners))
    lab.step("Hai Admin cùng hạ quyền của nhau")
    replies = together(lambda: first.call("SET_ROLE", user_id=5, new_role="BUYER"),
                       lambda: second.call("SET_ROLE", user_id=1, new_role="BUYER"))
    print("    Kết quả:", ", ".join(map(code, replies)))
    lab.check("một lệnh thành công, một lệnh bị từ chối", sorted(map(code, replies)) == ["OK", "PERMISSION_DENIED"])
    lab.check("users.json còn đúng 1 Admin", sum(user["role"] == "ADMIN" for user in lab.rows("users")) == 1)


# ---------------------------------------------------------------- Manager

@scenario("M1", "Thêm phim")
def add_movies(lab):
    manager = lab.client("manager").login()
    manager.run('add-movie "Mùa Hè Xanh" "Gia đình" 110 "Chuyện một mùa hè."', "Created movie #3.")
    manager.run('search "mùa hè"', "#3 Mùa Hè Xanh | Gia đình | 110 min")
    lab.step("Ca biên của thời lượng: 1 đến 500 phút; mô tả được để trống")
    manager.run('add-movie "Phim ngắn" "Hài" 1 ""', "Created movie #4.")
    manager.run('add-movie "Phim dài" "Hài" 500 ""', "Created movie #5.")
    manager.run('add-movie "Quá dài" "Hài" 501 ""', "INVALID_REQUEST")
    manager.run('add-movie "" "Hài" 90 ""', "INVALID_REQUEST")
    manager.run(f'add-movie "{"a" * 101}" "Hài" 90 ""', "INVALID_REQUEST")
    lab.step("Sai cú pháp: client nhắc cách dùng, không gửi gì")
    manager.run('add-movie "Thiếu thời lượng" "Hài"', "Usage: add-movie", absent=("SEND",))
    lab.check("movies.json có đúng 5 phim", len(lab.rows("movies")) == 5)


@scenario("M2", "Thêm suất chiếu, kiểm tra ngày giờ")
def add_showings(lab):
    manager = lab.client("manager").login()
    manager.run('add-showing 1 1 "2030-01-16 18:00"', "Created showings #5.")
    manager.run("showings 1", "#5 Đại Dương", "2030-01-16 18:00")
    manager.run('add-showing 1 1 "2028-02-29 18:00"', "Created showings #6.")
    lab.step("Ngày giờ hoặc ID không hợp lệ")
    manager.run('add-showing 1 1 "2030-02-29 18:00"', "INVALID_REQUEST")
    manager.run('add-showing 1 1 "2030-01-16 24:00"', "INVALID_REQUEST")
    manager.run('add-showing 1 1 "16/01/2030 18:00"', "INVALID_REQUEST")
    manager.run('add-showing 1 1 "2020-01-16 18:00"', "INVALID_REQUEST: A showing must start in the future.")
    manager.run('add-showing 999 1 "2030-01-17 18:00"', "NOT_FOUND: Movie not found.")
    manager.run('add-showing 1 999 "2030-01-17 18:00"', "NOT_FOUND: Theater not found.")
    lab.check("showings.json có đúng 6 suất", len(lab.rows("showings")) == 6)


@scenario("M3", "Trùng lịch, đúng tới từng phút")
def overlaps(lab):
    manager = lab.client("manager").login()
    lab.step("Phòng 1 đang có suất #1 (18:00–20:00) và suất #3 (20:00–21:30)")
    manager.run('add-showing 1 1 "2030-01-15 21:29"', "SHOWING_CONFLICT")
    manager.run('add-showing 1 1 "2030-01-15 21:30"', "Created showings #5.")
    lab.step("Phim 2 dài 90 phút, xếp ngay trước suất 18:00")
    manager.run('add-showing 2 1 "2030-01-15 16:31"', "SHOWING_CONFLICT")
    manager.run('add-showing 2 1 "2030-01-15 16:30"', "Created showings #6.")
    lab.step("Suất nằm gọn trong giờ của suất khác; cùng giờ nhưng khác phòng thì được")
    manager.run('add-showing 2 1 "2030-01-15 18:15"', "SHOWING_CONFLICT")
    manager.run('add-showing 2 2 "2030-01-15 18:00"', "Created showings #7.")
    lab.step("Qua nửa đêm: suất 23:30 dài 120 phút kết thúc 01:30 hôm sau")
    manager.run('add-showing 1 1 "2030-01-15 23:30"', "Created showings #8.")
    manager.run('add-showing 1 1 "2030-01-16 01:29"', "SHOWING_CONFLICT")
    manager.run('add-showing 1 1 "2030-01-16 01:30"', "Created showings #9.")


@scenario("M4", "Thêm nhiều suất: được hết hoặc không suất nào")
def batches(lab):
    manager = lab.client("manager").login()
    manager.run('add-showing 2 1 "2030-02-01 08:00" 1 "2030-02-01 10:00" 2 "2030-02-01 08:00"',
                "Created showings #5 #6 #7.")
    before = lab.rows("showings")
    lab.step("Lô có hai suất tốt và một suất trùng giờ")
    manager.run('add-showing 2 1 "2030-02-02 08:00" 2 "2030-02-02 08:00" 1 "2030-02-01 08:30"', "SHOWING_CONFLICT")
    lab.step("Hai suất trong cùng một lô trùng nhau")
    manager.run('add-showing 2 1 "2030-02-03 08:00" 1 "2030-02-03 09:00"', "SHOWING_CONFLICT")
    lab.check("showings.json giữ nguyên, không có suất nào lọt vào", lab.rows("showings") == before)
    lab.step("Tối đa 10 suất mỗi lô; thử thẳng qua socket")
    raw = lab.raw().login("manager")
    slots = [{"theater_id": 1, "starts_at": f"2030-03-{day:02d} 08:00"} for day in range(1, 12)]
    lab.check("11 suất: INVALID_REQUEST", code(raw.call("ADD_SHOWING", movie_id=2, slots=slots)) == "INVALID_REQUEST")
    lab.check("10 suất: OK", code(raw.call("ADD_SHOWING", movie_id=2, slots=slots[:10])) == "OK")
    lab.check("thêm đúng 10 suất", len(lab.rows("showings")) == len(before) + 10)


@scenario("M5", "Sửa suất chiếu")
def update_showings(lab):
    manager = lab.client("manager").login()
    manager.run('update-showing 1 starts_at="2030-01-15 17:30"', "Showing #1 updated to theater #1 at 2030-01-15 17:30.")
    lab.step("Vừa rồi giờ mới chồng lên giờ cũ của chính nó, nhưng không bị tính là trùng")
    manager.run("update-showing 3 theater_id=2", "SHOWING_CONFLICT")
    manager.run('update-showing 3 theater_id=2 starts_at="2030-01-15 21:30"',
                "Showing #3 updated to theater #2 at 2030-01-15 21:30.")
    lab.step("Các thay đổi không hợp lệ")
    manager.run('update-showing 1 starts_at="2020-01-15 17:30"', "INVALID_REQUEST")
    manager.run("update-showing 1 theater_id=999", "NOT_FOUND: Theater not found.")
    manager.run("update-showing 999 theater_id=1", "NOT_FOUND: Showing not found.")
    manager.run("update-showing 1", "Usage: update-showing", absent=("SEND",))
    rows = {row["id"]: (row["theater_id"], row["starts_at"]) for row in lab.rows("showings")}
    lab.check("tệp chỉ có hai thay đổi hợp lệ",
              (rows[1], rows[3]) == ((1, "2030-01-15 17:30"), (2, "2030-01-15 21:30")))


@scenario("M6", "Suất đã có người đặt")
def booked_showing(lab):
    manager, buyer = lab.client("manager").login(), lab.client("buyer_a").login()
    lab.step("Buyer mở sơ đồ ghế, rồi Manager đổi giờ trước khi Buyer đặt")
    buyer.run("seats 1", "2030-01-15 18:00")
    manager.run('update-showing 1 starts_at="2030-01-15 17:00"', "Showing #1 updated")
    buyer.run("book 1 A1", "SHOWING_CHANGED")
    buyer.run("seats 1", "2030-01-15 17:00")
    buyer.run("book 1 A1", "Booking #2 confirmed.")
    lab.step("Đã có vé thì không đổi được; hủy vé xong lại đổi được")
    manager.run('update-showing 1 starts_at="2030-01-15 16:00"', "SHOWING_HAS_BOOKINGS")
    buyer.run("cancel-booking 2", "Booking #2 cancelled.")
    manager.run('update-showing 1 starts_at="2030-01-15 16:00"', "Showing #1 updated")


@scenario("M7", "Ranh giới quyền của Manager")
def manager_boundary(lab):
    names = ("users", "cinemas", "theaters", "movies", "showings", "bookings")
    before = {name: lab.rows(name) for name in names}
    lab.step("Vai trò khác gửi thẳng action của Manager")
    refuse(lab, "guest", MANAGER_ACTIONS, "NOT_LOGGED_IN")
    refuse(lab, "buyer_a", MANAGER_ACTIONS)
    refuse(lab, "admin", MANAGER_ACTIONS)
    lab.step("Manager không đặt vé và không quản trị tài khoản, rạp")
    refuse(lab, "manager", {**BUYER_ACTIONS, **ADMIN_ACTIONS})
    lab.check("không tệp dữ liệu nào thay đổi", before == {name: lab.rows(name) for name in names})
    lab.step("Manager vẫn tra cứu được phim, lịch và phòng để xếp suất")
    manager = lab.client("manager").login()
    manager.run('browse location="Da Nang"', "#2 Đại Dương", absent=("Cinema Hanoi",))
    manager.run("theaters", "#1 Cinema Hanoi / Room 1", "6x10 seats")


@scenario("M8", "Hai Manager, hoặc Manager và Buyer, thao tác cùng lúc")
def manager_race(lab):
    first, second = lab.raw("manager 1").login("manager"), lab.raw("manager 2").login("manager")
    lab.step("20 vòng: hai kết nối cùng xếp một phòng, giờ chồng nhau")
    results = []
    for day in range(1, 21):
        slots = [[{"theater_id": 1, "starts_at": f"2030-05-{day:02d} {hour}"}] for hour in ("18:00", "18:30")]
        results.append(sorted(map(code, together(
            lambda: first.call("ADD_SHOWING", movie_id=1, slots=slots[0]),
            lambda: second.call("ADD_SHOWING", movie_id=1, slots=slots[1])))))
    lab.check("vòng nào cũng một OK, một SHOWING_CONFLICT", all(r == ["OK", "SHOWING_CONFLICT"] for r in results))
    lab.check("lưu đúng 20 suất", len(lab.rows("showings")) == 24)

    lab.step("20 vòng: Manager đổi giờ đúng lúc Buyer đặt vé theo giờ cũ")
    buyer, outcomes = lab.raw("buyer").login("buyer_a"), []
    for showing in [row for row in lab.rows("showings") if row["id"] > 4]:
        seen = {"theater_id": 1, "starts_at": showing["starts_at"]}
        later = showing["starts_at"][:11] + "21:00"
        outcomes.append(tuple(map(code, together(
            lambda: first.call("UPDATE_SHOWING", showing_id=showing["id"], starts_at=later),
            lambda: buyer.call("BOOK_TICKETS", showing_id=showing["id"], seats=["A1"], expected_showing=seen)))))
    changed, booked = ("OK", "SHOWING_CHANGED"), ("SHOWING_HAS_BOOKINGS", "OK")
    print(f"    Manager đổi được {outcomes.count(changed)} lần, Buyer đặt được {outcomes.count(booked)} lần")
    lab.check("luôn đúng một bên thành công", all(outcome in (changed, booked) for outcome in outcomes))


# ---------------------------------------------------------------- Phối hợp

@scenario("X1", "Trọn quy trình Admin → Manager → Buyer, rồi khởi động lại server")
def whole_flow(lab):
    admin = lab.client("admin").login()
    admin.run("create-user quanly2 MANAGER QuanLy1234", "Created user #5.")
    admin.run('add-cinema "Rạp Huế" "Huế"', "Created cinema #3.")
    admin.run('add-theater 3 "Phòng 1" 5 8', "Created theater #3.")
    manager = lab.client("quanly2")
    manager.run("login quanly2 QuanLy1234", "Logged in as MANAGER (user #5).")
    manager.run('add-movie "Mùa Hè Xanh" "Gia đình" 110 ""', "Created movie #3.")
    manager.run('add-showing 3 3 "2030-06-01 19:00"', "Created showings #5.")
    buyer = lab.client("buyer_a").login()
    buyer.run('browse location="Huế"', "#5 Mùa Hè Xanh")
    buyer.run("seats 5", "E1")
    buyer.run("book 5 C4 C5", "Booking #2 confirmed.")
    lab.step("Dừng server rồi bật lại: mọi thứ Admin và Manager tạo vẫn còn")
    lab.stop()
    lab.start()
    buyer = lab.client("buyer_a").login()
    buyer.run('browse location="Huế"', "#5 Mùa Hè Xanh")
    buyer.run("bookings", "Booking #2 | Mùa Hè Xanh | CONFIRMED", "C4 C5")
    lab.client("quanly2").run("login quanly2 QuanLy1234", "Logged in as MANAGER")


def run(key, step_by_step):
    title, function = SCENARIOS[key]
    print("\n" + paint("1;44", f" {key}. {title} "))
    lab = Lab(step_by_step)
    try:
        lab.start()
        function(lab)
    except (RuntimeError, OSError) as error:
        lab.check(f"kịch bản chạy tới cuối ({error})", False)
    finally:
        lab.cleanup()
    print(f"\n  {key}: {lab.passed} đạt, {len(lab.failed)} không đạt")
    return lab


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("what", nargs="+", metavar="list|admin|manager|all|MÃ")
    parser.add_argument("--pause", action="store_true", help="bấm Enter trước mỗi bước")
    options = parser.parse_args()
    if options.what == ["list"]:
        for key, (title, _) in SCENARIOS.items():
            print(f"  {key}  {title}")
        return
    if not (BIN / "server").exists() or not (BIN / "client").exists():
        sys.exit(f"Chưa có chương trình trong {BIN}. Chạy `make` trước.")
    groups = {"all": "AMX", "admin": "A", "manager": "M"}
    keys = []
    for word in options.what:
        found = [key for key in SCENARIOS if key[0] in groups.get(word, "") or key == word.upper()]
        if not found:
            parser.error(f"không có kịch bản {word}; xem danh sách bằng list")
        keys += found
    results = [(key, run(key, options.pause)) for key in keys]
    print("\n" + paint("1", "Tổng kết"))
    for key, lab in results:
        mark = paint("32", "ĐẠT      ") if not lab.failed else paint("1;31", "KHÔNG ĐẠT")
        print(f"  {mark} {key}  {SCENARIOS[key][0]} ({lab.passed}/{lab.passed + len(lab.failed)})")
        for text in lab.failed:
            print(f"               ✗ {text}")
    sys.exit(any(lab.failed for _, lab in results))


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        sys.exit("\nĐã dừng.")
