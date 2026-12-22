# Kịch bản demo

Kịch bản chạy trên một máy, trong WSL Ubuntu hoặc Linux, với năm terminal mở từ thư mục dự án. Phần chính mất khoảng 11 phút. Các cảnh đánh dấu *tùy chọn* dùng khi còn thời gian hoặc khi giảng viên hỏi thêm. Mỗi cảnh có lệnh gõ nguyên văn và kết quả mong đợi. Ghi kết quả thực tế vào [kịch bản kiểm thử](../tests/DEMO_TEST_PLAN.md).

Gõ lệnh đúng thứ tự trong tài liệu. ID của user, suất chiếu và mã đặt chỗ phụ thuộc vào thứ tự đó. Nếu server trả ID khác, dùng ID thực tế cho các bước sau.

| Terminal | Vai trò trong demo |
| --- | --- |
| 1. Server | Chạy server. Màn hình in `CONNECT`, `DISCONNECT`, `TIMEOUT` và mọi frame `RECV`/`SEND`. |
| 2. Quản trị | Đăng nhập Admin, sau đó đăng xuất và đăng nhập Manager trên cùng client. |
| 3. Buyer A | Người mua thứ nhất. |
| 4. Buyer B | Người mua thứ hai, dùng khi tranh ghế. |
| 5. Quan sát | Gửi frame thô, xem log và các tệp dữ liệu JSON. |

Client tương tác hiện menu theo vai trò. Mỗi lệnh xóa màn hình và vẽ lại menu của vai trò hiện tại, rồi in dòng `SEND`, dòng `RECV` và kết quả bên dưới. Khi đăng nhập, đăng xuất hoặc đổi quyền, menu của vai trò mới được in thêm dưới kết quả. Lệnh `clear` vẽ lại menu, `help` in mọi lệnh của cả bốn vai trò.

Bản cài mới không có rạp và phòng mẫu. Admin tạo hai rạp và bốn phòng ở cảnh 1 trước khi Manager xếp lịch.

Lưu ý khi chiếu màn hình: client và server in nguyên bản frame, nên dòng `SEND` của lệnh `login`, `register` và `create-user` hiện mật khẩu. Mật khẩu trong tài liệu chỉ dùng cho dữ liệu demo. Trong `data/server.log`, mật khẩu đã được thay bằng `<redacted>`. Muốn ẩn hoàn toàn phần in frame, chạy client với `TICKET_TRACE=0`.

## Chuẩn bị trước buổi thuyết trình

Terminal 1 build, tạo thư mục dữ liệu mới, khởi tạo Admin rồi chạy server ở cổng 43636. Thời hạn frame gửi dở đặt 10 giây để cảnh timeout không phải chờ 30 giây. Phiên rảnh vẫn giữ mặc định 30 phút.

<!-- replay: server -->
```bash
make
project_root="$PWD"
demo_dir="$(mktemp -d /tmp/it4062-ticket.XXXXXX)"
echo "$demo_dir" > /tmp/it4062-demo-dir
cd "$demo_dir"
TICKET_ADMIN_PASSWORD=Admin1234 "$project_root/bin/server" --init-admin admin
TICKET_FRAME_TIMEOUT=10 "$project_root/bin/server" 43636
```

Kết quả mong đợi: `make` không có cảnh báo, lệnh khởi tạo in `An admin account is configured.`, server in `Ticket server listening on TCP port 43636`.

Terminal 2, 3 và 4 chạy client từ thư mục dự án. Mỗi client hiện menu Guest (`Movie tickets | Guest`) và terminal server in `CONNECT fd=N peer=127.0.0.1`.

```bash
./bin/client 127.0.0.1 43636
```

Muốn lưu lại toàn bộ màn hình một client để làm slide, chạy client qua `script`. Lệnh này giữ nguyên thứ tự hiển thị, còn `tee` có thể làm chậm phần in ra.

```bash
mkdir -p demo-out
script -q -c "./bin/client 127.0.0.1 43636" demo-out/buyer_a.txt
```

Terminal 5 lấy đường dẫn dữ liệu demo để dùng ở các cảnh sau.

```bash
demo_dir="$(cat /tmp/it4062-demo-dir)"
```

Kiểm tra lần cuối: bốn client đã kết nối, terminal server có bốn dòng `CONNECT`. Nếu cổng 43636 đang bận, đổi sang cổng khác ở cả server và các lệnh trong tài liệu.

## Cảnh 1. Admin, phân quyền và rạp chiếu (khoảng 1,5 phút)

Ý chính cần nói: kết nối mới luôn là Guest. Server đọc lại role từ `users.json` ở mỗi request, nên đổi quyền có hiệu lực ngay. Admin cũng quản lý rạp và phòng chiếu, nên Manager chỉ xếp lịch vào phòng đã có.

<!-- replay: client staff -->
```text
search "Đại Dương"
login admin Admin1234
create-user manager BUYER Manager1234
set-role 2 MANAGER
create-user buyer_b BUYER BuyerB1234
set-role 999 BUYER
set-role 1 BUYER
add-cinema "Cinema Hanoi" "Hanoi"
add-cinema "Cinema Da Nang" "Da Nang"
add-theater 1 "Room 1" 6 10
add-theater 1 "Room 2" 5 8
add-theater 2 "Room 1" 6 10
add-theater 2 "Room 2" 4 8
theaters
logout
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `search` khi chưa đăng nhập | `NOT_LOGGED_IN: Log in to use this action.` |
| `login admin` | `Logged in as ADMIN (user #1).` |
| `create-user manager` | `Created user #2.` |
| `set-role 2 MANAGER` | `User #2 now has the MANAGER role.` |
| `create-user buyer_b` | `Created user #3.` |
| `set-role 999 BUYER` | `NOT_FOUND: User not found.` |
| `set-role 1 BUYER` | `PERMISSION_DENIED: At least one admin account must remain.` |
| Hai lệnh `add-cinema` | `Created cinema #1.` và `Created cinema #2.` |
| Bốn lệnh `add-theater` | `Created theater #1.` đến `Created theater #4.` |
| `theaters` | Bốn phòng: #1 Hanoi 6x10, #2 Hanoi 5x8, #3 Da Nang 6x10, #4 Da Nang 4x8. |
| `logout` | `Logged out.` Menu Guest hiện bên dưới. |

Trên terminal server, chỉ ra một cặp `RECV fd=N | {"id":...}` và `SEND fd=N | {"id":...}` có cùng `id`. Đó là định dạng JSON Lines: mỗi request và phản hồi là một dòng kết thúc bằng LF.

## Cảnh 2. Manager thêm phim và lịch chiếu (khoảng 2 phút)

Ý chính cần nói: một lệnh `add-showing` có thể công bố nhiều suất trong một lần ghi: nếu một suất lỗi thì không suất nào trong lô được lưu. Server kiểm tra trùng giờ trên cùng phòng, có tính thời lượng phim.

<!-- replay: client staff -->
```text
login manager Manager1234
theaters
add-movie "Đại Dương" "Phiêu lưu" 120 "Chuyến đi biển."
add-movie "Đêm Thành Phố" "Tâm lý" 90 "Một đêm trong thành phố."
add-showing 1 1 "2030-01-15 18:00" 3 "2030-01-15 18:00" 1 "2030-01-15 20:00"
add-showing 2 2 "2030-01-15 19:30"
update-showing 2 theater_id=4 starts_at="2030-01-15 19:30"
showings 1
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `login manager` | `Logged in as MANAGER (user #2).` |
| `theaters` | Bốn phòng Admin vừa tạo: #1 Hanoi 6x10, #2 Hanoi 5x8, #3 Da Nang 6x10, #4 Da Nang 4x8. |
| Hai lệnh `add-movie` | `Created movie #1.` và `Created movie #2.` |
| `add-showing 1 ...` ba suất | `Created showings #1 #2 #3.` Suất #1 và #3 cùng phòng #1, nối đúng biên 120 phút. |
| `add-showing 2 2 ...` | `Created showings #4.` |
| `update-showing 2 ...` | `Showing #2 updated to theater #4 at 2030-01-15 19:30.` |
| `showings 1` | Ba suất: #1 Hanoi 18:00, #2 Da Nang 19:30, #3 Hanoi 20:00. |

Tiếp theo là các lệnh bị từ chối:

<!-- replay: client staff -->
```text
add-showing 1 1 "2030-01-15 19:59"
update-showing 3 starts_at="2030-01-15 19:30"
add-showing 1 3 "2030-01-16 18:00" 999 "2030-01-16 18:00"
showings 1
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| Suất 19:59 ở phòng #1 | `SHOWING_CONFLICT: The theater already has an overlapping showing.` Suất 18:00 dài 120 phút nên còn chiếu tới 20:00. |
| Dời suất #3 về 19:30 | `SHOWING_CONFLICT: The theater already has an overlapping showing.` |
| Lô có phòng #999 | `NOT_FOUND: Theater not found.` |
| `showings 1` | Vẫn chỉ có ba suất #1, #2, #3. Suất hợp lệ ở phòng #3 trong lô cũng không được tạo, nghĩa là server bỏ cả lô. |

## Cảnh 3. Buyer tìm phim và đặt nhiều ghế (khoảng 2 phút)

Ý chính cần nói: tìm kiếm không phân biệt hoa thường, kể cả chữ có dấu. Một lần đặt gồm nhiều ghế, hoặc được hết hoặc không được ghế nào. Client tương tác tự đăng nhập ngay sau khi đăng ký thành công, nên cần `logout` trước khi thử đăng ký trùng tên.

<!-- replay: client buyer_a -->
```text
browse
login buyer_a BuyerA1234
register buyer_a BuyerA1234
logout
register buyer_a BuyerA1234
login buyer_a SaiMatKhau1
login buyer_a BuyerA1234
search "đẠI dƯƠNG"
search "khong co phim nay"
browse location="Hanoi"
browse time=19:30
browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30
seats 2
book 2 A1 A2
seats 2
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `browse` khi chưa đăng nhập | `NOT_LOGGED_IN: Log in to use this action.` |
| `login buyer_a` khi chưa có tài khoản | `INVALID_CREDENTIALS: Invalid username or password.` |
| `register buyer_a` | Client gửi `REGISTER` rồi tự gửi `LOGIN`: `Created user #4.`, `Logged in as BUYER (user #4).` và `Account created successfully.` |
| `logout` | `Logged out.` |
| `register buyer_a` lần hai | `USERNAME_TAKEN: That username already exists.` |
| `login buyer_a` sai mật khẩu | `INVALID_CREDENTIALS: Invalid username or password.` Thông báo giống hệt trường hợp tài khoản không tồn tại, nên `LOGIN` không cho biết username nào có thật. `REGISTER` thì vẫn báo `USERNAME_TAKEN`. |
| `login buyer_a` đúng mật khẩu | `Logged in as BUYER (user #4).` |
| `search "đẠI dƯƠNG"` | `#1 Đại Dương \| Phiêu lưu \| 120 min` |
| `search "khong co phim nay"` | `No movies found.` |
| `browse location="Hanoi"` | Suất #1, #3 và #4. |
| `browse time=19:30` | Suất #2 và #4. |
| Kết hợp bốn bộ lọc | Chỉ suất #2. |
| `seats 2` lần đầu | `Theater #4, 2030-01-15 19:30`, sơ đồ 4 hàng A–D, 8 cột, mọi ghế còn trống. |
| `book 2 A1 A2` | `Booking #1 confirmed.` |
| `seats 2` lần hai | A1 và A2 hiện `XX`. |

Thử các lệnh đặt sai và một lệnh vượt quyền:

<!-- replay: client buyer_a -->
```text
book 2 A2 A1
book 2 A1 A1
book 2 E1
add-movie "X" "Y" 90 "Z"
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| Đặt lại A2, A1 | `SEAT_UNAVAILABLE: Seat A2 is already booked.` |
| Ghế lặp A1 A1 | `INVALID_REQUEST: Select each seat only once.` |
| Ghế ngoài sơ đồ E1 | `INVALID_REQUEST: At least one seat is outside the theater layout.` Phòng #4 chỉ có hàng A–D. |
| Buyer thêm phim | `PERMISSION_DENIED: Your role cannot use this action.` |

## Cảnh 4. Ghế đã đặt và lượt đặt bị từ chối cả lô (khoảng 1 phút)

Ý chính cần nói: lượt B1 + A2 hỏng vì A2 đã có người đặt. B1 không bị giữ lại, vì server chỉ lưu khi cả danh sách ghế hợp lệ.

<!-- replay: client buyer_b -->
```text
login buyer_b BuyerB1234
book 2 B1 A2
seats 2
book 2 B1
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `login buyer_b` | `Logged in as BUYER (user #3).` |
| `book 2 B1 A2` | `SEAT_UNAVAILABLE: Seat A2 is already booked.` |
| `seats 2` | A1, A2 là `XX`, B1 vẫn trống. |
| `book 2 B1` | `Booking #2 confirmed.` |

Suất đã có vé thì không đổi lịch được:

<!-- replay: client staff -->
```text
update-showing 2 starts_at="2030-01-15 20:00"
```

Kết quả mong đợi: `SHOWING_HAS_BOOKINGS: A showing with bookings cannot be changed.`

## Cảnh 5. Hai Buyer tranh ghế cùng lúc (khoảng 1 phút)

Gõ tay ở hai terminal thì hai lệnh vẫn đến server lần lượt, nên không chứng minh được xử lý đồng thời. Cảnh này chạy hai client cùng lúc từ terminal 5. Cả hai muốn ghế B2 của suất #1.

<!-- replay: bash -->
```bash
race() { printf 'login %s\nbook 1 %s\nexit\n' "$1" "$2" | TICKET_TRACE=0 ./bin/client 127.0.0.1 43636 | grep -E 'Booking|SEAT'; }
race "buyer_a BuyerA1234" "B1 B2" & race "buyer_b BuyerB1234" "B3 B2" & wait
```

Kết quả mong đợi: đúng một dòng `Booking #3 confirmed.` và một dòng `SEAT_UNAVAILABLE: Seat ... is already booked.` Người thắng có thể khác nhau giữa các lần chạy. Trên terminal server, hai dòng `RECV` chứa `BOOK_TICKETS` của suất 1 đến từ hai `fd` khác nhau, cách nhau vài mili giây.

<!-- replay: client buyer_a -->
```text
seats 1
```

Kết quả mong đợi: hàng B có đúng hai ghế `XX`, B1 và B2 hoặc B2 và B3, tùy người thắng. Không có ghế nào của bên thua bị giữ lại.

Cách giải thích: mỗi worker phải giữ mutex dữ liệu (và `flock` trên `data/.tickets.lock`) trong suốt bước đọc, kiểm tra và ghi. Worker vào sau đọc được lượt vừa lưu, thấy B2 đã có người đặt và trả `SEAT_UNAVAILABLE` trước khi ghi bất cứ ghế nào. Lượt thắng được lưu bằng cách ghi `bookings.json` ra tệp tạm rồi `rename()`, nên tệp không bao giờ ở trạng thái ghi dở. Ca tự động 33 và 51 đồng bộ thời điểm gửi chính xác hơn và còn kiểm tra các tệp JSON. Có thể chạy chúng ở cảnh 11.

## Cảnh 6. Sơ đồ ghế cũ sau khi Manager đổi lịch (khoảng 1 phút)

Ý chính cần nói: client gửi kèm phòng và giờ chiếu đã thấy khi xem sơ đồ. Server so lại trong cùng vùng khóa với lúc kiểm tra và lưu ghế, nên Buyer không mua nhầm suất đã đổi.

<!-- replay: client buyer_a -->
```text
seats 3
```

Kết quả mong đợi: `Theater #1, 2030-01-15 20:00`.

<!-- replay: client staff -->
```text
update-showing 3 starts_at="2030-01-15 20:30"
```

Kết quả mong đợi: `Showing #3 updated to theater #1 at 2030-01-15 20:30.`

<!-- replay: client buyer_a -->
```text
book 3 C1
seats 3
book 3 C1
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `book 3 C1` lần đầu | `SHOWING_CHANGED: The showing changed. Open the seat map again before booking.` |
| `seats 3` | `Theater #1, 2030-01-15 20:30`. |
| `book 3 C1` lần hai | `Booking #4 confirmed.` |

## Cảnh 7. Frame thô, TCP bị chia nhỏ và timeout (khoảng 1,5 phút)

Ý chính cần nói: TCP là luồng byte, không giữ ranh giới thông điệp. Server tự ghép byte cho tới khi gặp LF, nhận được nhiều frame trong một lần gửi, và vẫn phục vụ tiếp sau frame lỗi.

Gửi ba frame trong một lần, gồm một dòng không phải JSON và một action không tồn tại:

<!-- replay: bash -->
```bash
printf '{"id":1,"action":"LOGOUT","data":{}}\nkhong phai json\n{"id":2,"action":"FLY","data":{}}\n' | nc -q 1 127.0.0.1 43636
```

Kết quả mong đợi, ba dòng theo đúng thứ tự:

```text
{"id":1,"status":"ERROR","error":{"code":"NOT_LOGGED_IN","message":"Log in to use this action."}}
{"id":null,"status":"ERROR","error":{"code":"INVALID_REQUEST","message":"Expected a JSON object with a positive id, action, and data object."}}
{"id":2,"status":"ERROR","error":{"code":"UNKNOWN_ACTION","message":"Unknown action."}}
```

Gửi một frame thành hai mảnh cách nhau 2 giây. Server chỉ trả lời khi nhận đủ đến LF:

<!-- replay: bash -->
```bash
exec 3<>/dev/tcp/127.0.0.1/43636
printf '{"id":7,"action":"LOG' >&3; sleep 2; printf 'OUT","data":{}}\n' >&3
head -n 1 <&3
exec 3<&-
```

Kết quả mong đợi: sau khoảng 2 giây in `{"id":7,"status":"ERROR","error":{"code":"NOT_LOGGED_IN",...}}`. Terminal server in một dòng `RECV` duy nhất chứa frame đã ghép đủ.

Gửi một frame rồi bỏ dở, không có LF:

<!-- replay: bash -->
```bash
exec 3<>/dev/tcp/127.0.0.1/43636
printf '{"id":8,"action":"GET_SEA' >&3
time cat <&3
exec 3<&-
```

Kết quả mong đợi: `cat` không in gì và kết thúc sau khoảng 10 giây, khi server đóng kết nối. Terminal server in `TIMEOUT fd=N incomplete request` rồi `DISCONNECT fd=N`. Nếu không có thời hạn này, một client gửi dở sẽ giữ worker mãi mãi.

## Cảnh 8. Log và dữ liệu bền vững (khoảng 1 phút)

Ở terminal 5, xem các dòng đăng nhập trong log. Mật khẩu phải là `<redacted>`.

<!-- replay: bash -->
```bash
grep 'action=LOGIN' "$demo_dir/data/server.log" | head -n 3
grep -E 'SEAT_UNAVAILABLE|SHOWING_CHANGED|TIMEOUT' "$demo_dir/data/server.log"
```

Xem ghế đã lưu và các trường của tài khoản trong các tệp JSON:

<!-- replay: bash -->
```bash
python3 - "$demo_dir/data" <<'EOF'
import json, sys
from pathlib import Path
data = Path(sys.argv[1])
load = lambda name: json.loads((data / f"{name}.json").read_text(encoding="utf-8"))
for booking in sorted(load("bookings"), key=lambda b: (b["showing_id"], b["id"])):
    print(booking["showing_id"], " ".join(booking["seats"]), "booking", booking["id"])
for movie in load("movies"):
    print(movie["id"], movie["title"], movie["duration"], movie["description"])
for user in load("users"):
    print(user["id"], user["username"], user["role"], "fields:", " ".join(sorted(user)))
EOF
```

Kết quả mong đợi:
- Suất #1 có hai ghế của booking #3.
- Suất #2 có A1, A2 thuộc booking #1 và B1 thuộc booking #2.
- Suất #3 có C1 thuộc booking #4.
- Hai phim giữ đúng tên, thời lượng và mô tả tiếng Việt.
- Bốn user với các trường `id password role username`. Mật khẩu được lưu nguyên văn trong `users.json`, không băm. Lệnh trên chỉ in tên trường để không chiếu mật khẩu lên màn hình.

Ở terminal 1, dừng server bằng Ctrl+C rồi chạy lại trên cùng thư mục dữ liệu:

<!-- replay: server-restart -->
```bash
TICKET_FRAME_TIMEOUT=10 "$project_root/bin/server" 43636
```

Các client cũ báo mất kết nối ở lệnh tiếp theo. Ở terminal 3, chạy lại client và kiểm tra:

<!-- replay: client buyer_a_new -->
```text
login buyer_a BuyerA1234
seats 2
```

Kết quả mong đợi: `Logged in as BUYER (user #4).` Sơ đồ suất #2 vẫn có A1, A2 và B1 là `XX`.

## Cảnh 9. Xem lịch sử và hủy vé (khoảng 1 phút)

Ý chính cần nói: Buyer chỉ thấy và chỉ hủy được vé của mình. Hủy vé không xóa bản ghi: lượt đặt chuyển sang `CANCELLED`, ghế mở lại, và Manager sửa được suất khi không còn vé nào.

Tiếp tục trên client Buyer A vừa đăng nhập lại:

<!-- replay: client buyer_a_new -->
```text
cinemas
bookings
cancel-booking 2
cancel-booking 4
bookings
seats 3
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `cinemas` | Hai rạp: #1 Cinema Hanoi, #2 Cinema Da Nang. |
| `bookings` lần đầu | Lượt #1 (ghế A1, A2) và #4 (ghế C1), đều `CONFIRMED`. Có thêm lượt #3 nếu Buyer A thắng ở cảnh 5. Lượt #2 của Buyer B không xuất hiện. |
| `cancel-booking 2` | `NOT_FOUND: Booking not found.` Vé của người khác được trả lời giống như vé không tồn tại. |
| `cancel-booking 4` | `Booking #4 cancelled.` |
| `bookings` lần hai | Lượt #4 vẫn còn trong lịch sử với trạng thái `CANCELLED`. |
| `seats 3` | C1 trống trở lại. |

Mở lại một client ở terminal 2 cho Manager:

<!-- replay: client staff_new -->
```text
login manager Manager1234
update-showing 3 starts_at="2030-01-15 20:00"
add-showing 1 1 "1999-12-29 20:30"
```

| Lệnh | Kết quả mong đợi |
| --- | --- |
| `update-showing 3 ...` | `Showing #3 updated to theater #1 at 2030-01-15 20:00.` Suất #3 không còn vé nên sửa được. |
| Suất năm 1999 | `INVALID_REQUEST: A showing must start in the future.` |

## Cảnh 10 (tùy chọn). Chặn dò mật khẩu

Ở terminal 5, gửi sáu lần đăng nhập sai liên tiếp. Dùng một username không có thật để không khóa tài khoản đang demo.

<!-- replay: bash -->
```bash
for i in 1 2 3 4 5 6; do echo "login khach_la SaiMatKhau$i"; done |
  TICKET_TRACE=0 ./bin/client 127.0.0.1 43636 | grep -oE '(INVALID|TOO)_[A-Z_]+: .*'
```

Kết quả mong đợi: năm dòng `INVALID_CREDENTIALS: Invalid username or password.` rồi một dòng `TOO_MANY_ATTEMPTS: Too many failed logins. Try again in 30 seconds.` Số giây có thể là 29. Bộ đếm tính theo cặp địa chỉ IP và username, nên tài khoản khác không bị ảnh hưởng. Khi demo trên một máy, mọi client có chung địa chỉ `127.0.0.1`.

## Cảnh 11 (tùy chọn). Chạy ca kiểm thử tự động

Dùng khi giảng viên hỏi về xử lý đồng thời, lỗi `accept()` hoặc timeout. Chạy từ thư mục dự án, server demo không cần dừng vì mỗi ca tự dùng cổng riêng.

<!-- replay: bash -->
```bash
TICKET_TEST_BIN="$PWD/bin" python3 tests/ticket_booking_test.py \
  BookingTests.test_33_concurrent_overlapping_and_disjoint_bookings \
  BookingTests.test_51_concurrent_batches_leave_only_the_winning_seats \
  NetworkTests.test_59_server_keeps_accepting_after_running_out_of_descriptors \
  NetworkTests.test_60_read_timeouts_close_idle_and_incomplete_requests
```

Kết quả mong đợi: `Ran 4 tests` và `OK`, mất khoảng 10 giây.

- Ca 33 và 51 cho nhiều client cùng đặt ghế tại một thời điểm, rồi kiểm tra chỉ có một bên thắng và không còn ghế lẻ của bên thua.
- Ca 59 giới hạn số file descriptor của server để `accept()` lỗi `EMFILE`, rồi kiểm tra server vẫn nhận kết nối sau đó.
- Ca 60 kiểm tra thời hạn đọc của phiên rảnh và frame gửi dở.

Chạy toàn bộ 69 ca bằng `make test`, mất khoảng 10 giây.

## Demo trên hai máy (chưa kiểm tra)

Server lắng nghe trên mọi địa chỉ IPv4 (`INADDR_ANY`). Client chỉ nhận địa chỉ IPv4 dạng số như `192.168.1.10`, không nhận tên máy. Phần này chưa được chạy thử. Cần thử trước buổi thuyết trình:

1. Máy chạy server dùng Linux thật, hoặc WSL với chế độ mạng mirrored. WSL mặc định dùng NAT nên máy khác không kết nối vào được.
2. Mở cổng 43636 trên tường lửa của máy chạy server.
3. Trên máy client, chạy `./bin/client <IP của máy server> 43636`.

Nếu không kịp chuẩn bị, demo trên một máy vẫn chạy đủ các cảnh trên, vì mọi trao đổi đều qua socket TCP thật trên localhost.

## Khi gặp sự cố

| Hiện tượng | Cách xử lý |
| --- | --- |
| Server báo không bind được cổng | Một server cũ còn chạy. Dừng nó, hoặc đổi cổng ở mọi lệnh. |
| Server báo `Permission denied` khi chạy không kèm cổng | Cổng mặc định là 123, dưới 1024 nên Linux chỉ cho root dùng. Luôn truyền cổng, ví dụ `43636`. |
| `add-showing` trả `NOT_FOUND: Theater not found.` | Chưa tạo rạp và phòng. Chạy các lệnh `add-cinema` và `add-theater` của cảnh 1 bằng tài khoản Admin. |
| Client in `Connection closed` | Server đã dừng hoặc đã đóng phiên rảnh quá 30 phút. Chạy lại client rồi đăng nhập lại. |
| Client in `SERVER_BUSY` | Server đang giữ đủ 100 kết nối. Đóng bớt client rồi chạy lại. |
| Đăng nhập trả `TOO_MANY_ATTEMPTS` | Đã nhập sai mật khẩu của tài khoản đó 5 lần. Chờ 30 giây kể từ lần sai cuối rồi đăng nhập lại. |
| Mọi client đứng im | Terminal server đang bị tạm dừng, thường do bấm Ctrl+S hoặc bôi đen chữ. Bấm Ctrl+Q hoặc Esc ở terminal đó. |
| ID khác với tài liệu | Có lệnh chạy sai thứ tự hoặc thư mục dữ liệu không mới. Dùng ID thực tế, hoặc làm lại phần chuẩn bị với thư mục mới. |
| `nc: command not found` | Cài bằng `sudo apt install netcat-openbsd`, hoặc bỏ qua lệnh đầu của cảnh 7. Hai lệnh `/dev/tcp` vẫn chạy được. |
