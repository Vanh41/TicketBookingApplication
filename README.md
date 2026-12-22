# Online Movie Ticket Booking System

Ứng dụng đặt vé xem phim của môn IT4062. Client dòng lệnh gửi yêu cầu qua TCP đến server C đa luồng. Server lưu tài khoản, phim, suất chiếu và vé trong các tệp JSON.

## Tài liệu dự án

| Bạn muốn | Đọc |
| --- | --- |
| Build, chạy và demo bằng ba vai trò | [Cài đặt và chạy](#cài-đặt-và-chạy) · [Luồng demo](#luồng-demo) |
| Hiểu đường đi của một yêu cầu và trách nhiệm của từng file C | [Kiến trúc và cách đọc mã nguồn](docs/ARCHITECTURE.md) |
| Tra cú pháp CLI, payload JSON, quyền và mã lỗi | [Giao thức TCP và lệnh CLI](docs/PROTOCOL.md) |
| Hiểu race condition, các trường hợp còn mở và cách kiểm tra | [Xử lý đồng thời, tình huống biên và kiểm thử](docs/RELIABILITY.md) |
| Chạy demo từng cảnh trước lớp | [Kịch bản demo](docs/DEMO.md) |
| Tự chạy từng kịch bản để hiểu và kiểm chứng | [Tự kiểm thử](docs/SELF_TEST.md) |
| Kiểm thử chức năng Admin và Manager | [Kiểm thử Admin, Manager](docs/STAFF_TEST.md) |
| Ôn bảo vệ, đối chiếu rubric và chạy demo tự động | [Hướng dẫn bảo vệ](docs/DEFENSE_GUIDE.md) |
| Kiểm thử thủ công theo rubric và ghi kết quả | [Kịch bản kiểm thử theo demo](tests/DEMO_TEST_PLAN.md) |
| Chạy giao diện web và Network Inspector | [CINELINE web UI](web/README.md) |
| Xem các ca kiểm thử tự động và đối chiếu rubric | [Bảng ca kiểm thử](tests/TEST_CASES.md) |

## Cài đặt và chạy

Cần trình biên dịch C, Make và json-c. Nếu thiếu thư viện, chạy dòng phù hợp với máy.

```bash
# macOS với Homebrew
brew install json-c pkgconf

# Debian/Ubuntu
sudo apt install build-essential pkg-config libjson-c-dev
```

Nếu dữ liệu đang ở bản SQLite hoặc bản JSON dùng tên tệp tiếng Việt, dừng server cũ và chạy `python3 scripts/migrate_to_json.py` một lần từ thư mục dự án. Lệnh chuyển dữ liệu cũ sang các tệp JSON riêng theo bảng bên dưới và hỏi mật khẩu mới cho từng tài khoản lưu theo định dạng cũ.

Nếu `data/users.json` đang chứa `password_hash` của phiên bản trước, dừng server và chạy `python3 scripts/migrate_to_json.py --reset-passwords`. Nhập mật khẩu mới khi được hỏi. ID và vai trò của các tài khoản được giữ nguyên.

Mở **terminal server** từ thư mục dự án và chạy.

```bash
make
./bin/server --init-admin admin
./bin/server
```

Lệnh `--init-admin` tạo tài khoản quản trị đầu tiên rồi thoát. Khi khởi tạo từ thư mục mới, các tệp danh mục và đặt vé đều rỗng. Nhập mật khẩu khi được hỏi, ví dụ `Admin1234` cho dữ liệu demo. Từ lần chạy sau, chỉ cần `./bin/server`. Với script tự động, có thể truyền mật khẩu qua biến môi trường `TICKET_ADMIN_PASSWORD`. Khi server in `Ticket server listening on TCP port 123`, để terminal này tiếp tục chạy.

Mở **terminal client** từ thư mục dự án.

```bash
./bin/client 127.0.0.1 123
```

Khi thấy dấu nhắc `tickets>`, nhập các lệnh ở phần demo. Server mặc định dùng cổng `123`. Nếu cổng đã có tiến trình khác dùng, có thể chạy server bằng `./bin/server 40123` và client bằng `./bin/client 127.0.0.1 40123`. Nếu mở thêm client, chạy cùng lệnh ở một terminal khác.

## Luồng demo

Client vẽ lại màn hình sau mỗi lệnh, hiển thị menu theo vai trò và kết quả vừa nhận trước dấu nhắc `tickets>`. Nhập `clear` để làm mới màn hình, `help` để xem toàn bộ lệnh. Trong terminal, các lệnh dưới đây hỏi mật khẩu và ẩn khi gõ. Đặt giá trị có khoảng trắng trong dấu ngoặc kép.

**Admin** đăng nhập bằng mật khẩu đã đặt, tạo tài khoản quản lý với mật khẩu demo `Manager1234`, rồi tạo rạp và phòng chiếu.

```text
login admin
create-user manager MANAGER
cinemas
add-cinema "Cinema Hanoi" "Hanoi"
add-cinema "Cinema Da Nang" "Da Nang"
add-theater 1 "Room 1" 6 10
add-theater 1 "Room 2" 5 8
add-theater 2 "Room 1" 6 10
add-theater 2 "Room 2" 4 8
theaters
logout
```

`create-user USER ROLE` hỗ trợ `BUYER`, `MANAGER` và `ADMIN`. Dùng `set-role USER_ID ROLE` để đổi quyền. Server kiểm tra quyền hiện tại cho mỗi yêu cầu. Trên dữ liệu mới, hai rạp có ID 1–2 và bốn phòng có ID 1–4. Dùng ID thực tế từ phản hồi nếu đã có dữ liệu. Mỗi phòng có 1–26 hàng và 1–20 cột ghế.

**Sales Manager** đăng nhập bằng `Manager1234`, thêm phim, công bố suất ở nhiều phòng rồi đổi giờ một suất.

```text
login manager
theaters
add-movie "Đại Dương" "Phiêu lưu" 120 "Một chuyến đi biển."
add-showing 1 1 "2030-01-15 18:00" 3 "2030-01-15 19:00"
update-showing 2 starts_at="2030-01-15 19:30"
logout
```

Trên dữ liệu mới, server tạo phim #1, suất #1 ở Hà Nội và suất #2 ở Đà Nẵng. Sau khi sửa, suất #2 bắt đầu lúc 19:30. Dùng ID từ phản hồi nếu đã có dữ liệu. `theaters` liệt kê bốn phòng do Admin vừa tạo. `update-showing` nhận `theater_id=ID`, `starts_at="YYYY-MM-DD HH:MM"`, hoặc cả hai. Server từ chối lịch chồng giờ trong cùng phòng và khóa chỉnh sửa suất đã có vé đặt.

**Buyer** đăng ký với mật khẩu demo `Buyer1234`. Client tương tác tự đăng nhập sau khi đăng ký thành công. Sau đó Buyer tìm phim, lọc suất, xem sơ đồ và đặt hai ghế.

```text
register buyer
cinemas
theaters cinema_id=2
search "đại dương"
browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30
showings 1
seats 2
book 2 A1 A2
seats 2
bookings
exit
```

Các bộ lọc của `browse` có thể dùng riêng hoặc kết hợp. Sơ đồ hiển thị mã của ghế trống và `XX` cho ghế đã đặt. Một yêu cầu đặt được 1–10 ghế. Nếu một ghế đã có người đặt, giao dịch hủy toàn bộ lựa chọn và người dùng có thể mở lại sơ đồ để chọn ghế khác. Khi phòng hoặc giờ đã khác sơ đồ vừa xem, server trả `SHOWING_CHANGED` và CLI hiển thị yêu cầu mở lại sơ đồ.

Đặt thành công sẽ thấy `Booking #1 confirmed.` trên dữ liệu demo mới. Sau đó `seats 2` hiện `XX` tại A1 và A2. Để quan sát hai chiều gửi nhận, mở một terminal khác từ thư mục đã chạy server.

```bash
tail -f data/server.log
```

Dùng `exit` để đóng client và Ctrl+C ở terminal server để dừng server. Khi chạy lại server trong cùng thư mục, tài khoản, phim, suất chiếu và vé vẫn còn trong các tệp JSON dưới `data/`.

## Đọc code theo một lượt đặt ghế

Dùng lệnh `book 2 A1 A2` sau khi đã mở `seats 2`. Đây là đường đi của request và response.

```mermaid
sequenceDiagram
    participant C as Client CLI
    participant T as Luồng TCP của client
    participant H as Request handler
    participant D as Tệp JSON
    C->>T: BOOK_TICKETS qua TCP
    T->>H: Dòng JSON đầy đủ
    H->>D: Đọc, kiểm tra và ghi dưới mutex
    D-->>H: Dữ liệu đã lưu hoặc lỗi
    H-->>C: OK hoặc ERROR với cùng ID qua TCP
```

Ví dụ dòng JSON do CLI gửi khi Buyer đã xem sơ đồ của suất #2. Ký tự LF kết thúc dòng sau dấu ngoặc nhọn cuối.

```json
{"id":16,"action":"BOOK_TICKETS","data":{"showing_id":2,"seats":["A1","A2"],"expected_showing":{"theater_id":3,"starts_at":"2030-01-15 19:30"}}}
```

1. **Kết nối client.** `main` kiểm tra IP và cổng, gọi `socket` và `connect`, rồi chuyển socket vào `client_main_loop`. Khi kết thúc phiên, `main` đóng socket. [Client main](src/client/main.c)
2. **Đổi lệnh thành request.** `commands[]` ánh xạ `book` sang `BOOK_TICKETS`. `split_words` đọc tham số và dấu ngoặc kép. `fill_data` tạo `data`, rồi `exchange` gắn ID request, gửi và chờ phản hồi. Nếu vừa xem sơ đồ, CLI gửi kèm phòng và giờ chiếu mà Buyer đã thấy. [Client CLI](src/client/ticket_cli.c)
3. **Gửi và nhận trên TCP.** `ticket_send_json` thêm LF. `send_all` lặp cho đến khi gửi hết byte. `ticket_read_line` giữ phần byte chưa dùng và đọc đến LF, vì một lần `recv` có thể trả nửa dòng hoặc nhiều dòng. [Giao thức](src/common/ticket_protocol.c) · [TCP gửi đủ dữ liệu](src/common/network.c)
4. **Tạo luồng và phiên.** Server gọi `bind`, `listen` rồi lặp `accept`. Mỗi socket nhận được có một `pthread`. `client_worker` giữ phiên riêng, đọc từng dòng rồi gọi handler. `user_id = 0` là khách. Sau khi đăng nhập, mỗi request dùng `user_id` để tra quyền từ dữ liệu vừa đọc dưới mutex. [Server main](src/server/main.c) · [Request handler](src/server/request_handler.c)
5. **Điều phối và thực hiện nghiệp vụ.** `ticket_handle_request` kiểm tra JSON, ID và quyền theo bảng `actions[]`. Với `BOOK_TICKETS`, handler gọi `ticket_book`. Server kiểm tra suất, phòng, giờ và các ghế, rồi lưu booking và mảng ghế của lượt đó trong một lần thay tệp JSON. [Request handler](src/server/request_handler.c) · [Đặt vé](src/server/ticket_booking.c)
6. **Trả kết quả và đối chiếu log.** `send_result` trả lại cùng ID request. CLI kiểm tra ID, trạng thái và cấu trúc phản hồi, rồi hiển thị mã đặt chỗ hoặc lỗi. Trong log, tìm `RECV` và `SEND` theo cùng `fd` và ID. Mutex trong `log_activity` bảo vệ các lần ghi log của nhiều luồng. [Client CLI](src/client/ticket_cli.c) · [Ghi log](src/common/utils.c)

### Các module nghiệp vụ và dữ liệu

| Module                                             | Khi nào đọc                                                                                                                                                                                 |
| -------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [`ticket_auth.c`](src/server/ticket_auth.c)       | Muốn theo dõi `register`, `login`, `logout`, tạo tài khoản và đổi quyền. Login so sánh mật khẩu rồi gắn `user_id` vào phiên, logout đặt lại về 0. |
| [`ticket_catalog.c`](src/server/ticket_catalog.c) | Muốn theo dõi tìm phim, bộ lọc, danh sách phòng, thêm phim và xếp lịch. Lịch được kiểm tra theo thời lượng phim trước khi công bố hoặc cập nhật.                     |
| [`ticket_booking.c`](src/server/ticket_booking.c) | Muốn hiểu cách dựng sơ đồ ghế, từ chối ghế ngoài phòng hay đã đặt, và bỏ cả lượt khi một ghế lỗi.                                                                |
| [`ticket_store.c`](src/server/ticket_store.c) | Muốn xem cách đọc tệp JSON, khởi tạo dữ liệu rỗng, khóa dữ liệu và ghi tệp tạm trước khi thay tệp chính. |

Mỗi phần tử `showings` nối phim với phòng và giờ. Phòng thuộc một rạp. `bookings` nối Buyer với suất chiếu và chứa mảng `seats` của lượt đặt. Server kiểm tra ghế trong từng suất trước khi ghi, nên mỗi suất có thể có ghế A1 riêng.

`include/client.h` khai báo điểm vào CLI. `include/network.h` khai báo hàm gửi đủ byte. `include/ticket_protocol.h` mô tả bộ đệm TCP và kích thước thông điệp. `include/common.h` chứa cổng và đường dẫn dữ liệu. `src/server/ticket_server.h` khai báo phiên, kết quả và các hàm nghiệp vụ. Makefile tập hợp các file để tạo hai chương trình `bin/client` và `bin/server`.

### Ba tình huống nên chạy khi đọc code

- **Một request đến từng mảnh.** Ca 02 chia một dòng JSON qua hai lần gửi, rồi kiểm tra client khác vẫn được phục vụ trong lúc chờ.
- **Hai Buyer tranh ghế.** Ca 33 gửi đồng thời hai lượt có một ghế chung. Một lượt đặt thành công, lượt còn lại trả `SEAT_UNAVAILABLE` và các ghế trong lượt đó vẫn trống.
- **Mất phản hồi.** Ca 47 cho peer đóng kết nối giữa chừng hoặc gửi phản hồi sai cấu trúc. CLI báo lỗi và thoát với mã khác 0.

## Giao thức và lưu trữ

- Mỗi yêu cầu và phản hồi là một đối tượng JSON UTF-8 kết thúc bằng LF, tối đa 4096 byte tính cả LF. Server trả trạng thái `OK` hoặc `ERROR` và phản hồi cùng `id` nếu đã đọc được ID hợp lệ. Lỗi không có ID hợp lệ và lỗi dòng quá dài trả `id: null`.
- `SEARCH_MOVIES`, `BROWSE_MOVIES`, `GET_SHOWINGS`, `LIST_CINEMAS`, `LIST_THEATERS` và `LIST_BOOKINGS` hỗ trợ `after_id`. Dùng `next_after_id` trong phản hồi để lấy trang tiếp theo. Buyer, Manager và Admin có thể liệt kê rạp bằng `cinemas` và lọc phòng theo rạp bằng `theaters cinema_id=ID`.
- Buyer dùng `bookings` để xem lịch sử lượt đặt của mình. `cancel-booking BOOKING_ID` hủy toàn bộ lượt đặt, lưu trạng thái `CANCELLED` và giải phóng ghế. Sử dụng ID booking từ danh sách. Lượt đã hủy giữ thông tin suất ban đầu để đối chiếu lịch sử.
- Client và server in mọi frame ra terminal theo dạng `[giờ] SEND|RECV fd=N | <frame>`. Dòng `SEND` được in ngay trước khi gửi, dòng `RECV` ngay khi nhận đủ đến LF, trước khi parse. Phần sau dấu `|` là nguyên bản frame trên socket, kể cả mật khẩu. Riêng byte điều khiển được in ở dạng `\x1B` để không làm hỏng màn hình. Đặt `TICKET_TRACE=0` để tắt.
- Server đóng kết nối không có request mới sau 30 phút và request gửi dở chưa có LF sau 30 giây, rồi ghi `TIMEOUT` vào log. Client không đọc phản hồi cũng bị ngắt sau 30 giây. Đặt `TICKET_IDLE_TIMEOUT` hoặc `TICKET_FRAME_TIMEOUT` (giây, 0 là tắt) trước khi chạy server để đổi, ví dụ `TICKET_IDLE_TIMEOUT=0 ./bin/server` khi demo dài.
- `data/server.log` ghi `RECV` và `SEND`, với giá trị trường mật khẩu được che. Tài khoản, rạp, phòng, phim, suất và vé nằm trong các tệp JSON dưới `data/`. Mật khẩu được lưu nguyên văn (không băm) trong trường `password` của `users.json`.
- `GET_SEATS` trả thêm thông tin `showing` gồm phòng và giờ chiếu. CLI gửi lại thông tin đó qua `expected_showing` trong `BOOK_TICKETS`. Server trả `SHOWING_CHANGED` nếu phòng hoặc giờ đã đổi. Trường này là tùy chọn đối với client gửi request trực tiếp.
- Server từ chối đặt hoặc hủy vé của suất đã bắt đầu (`SHOWING_STARTED`) và từ chối xếp lịch trong quá khứ. Giờ so sánh là giờ của máy chạy server.
- Đăng nhập sai 5 lần liên tiếp thì phải chờ 30 giây (`TOO_MANY_ATTEMPTS`). Server phục vụ tối đa 100 kết nối; kết nối tiếp theo nhận `SERVER_BUSY`.
- Mutex giữ cả bước đọc, kiểm tra và ghi. Hai lượt đặt cùng ghế được xử lý lần lượt. Server ghi ra tệp tạm rồi dùng `rename()` để thay tệp chính sau khi ghi thành công.
- Client xác nhận đặt vé bằng mã đặt chỗ. Giao thức TCP của đồ án truyền dữ liệu trực tiếp và phù hợp để demo trên localhost hoặc mạng lớp học.

Mỗi tệp bên dưới chứa một mảng JSON, có thể mở trực tiếp trong editor.

| Tệp | Nội dung |
| --- | --- |
| `data/users.json` | Tài khoản và vai trò. |
| `data/movies.json` | Phim, thể loại, mô tả và thời lượng. |
| `data/cinemas.json` | Rạp và địa điểm. |
| `data/theaters.json` | Phòng và kích thước sơ đồ ghế. |
| `data/showings.json` | Phim, phòng và giờ của từng suất. |
| `data/bookings.json` | Lượt đặt, danh sách ghế và trạng thái `CONFIRMED` hoặc `CANCELLED`. |

## Kiểm thử

Chạy `make test` với Python 3 để build và kiểm thử client/server qua TCP localhost. Xem đầu vào, kết quả mong đợi và đối chiếu điểm rubric trong [bảng test case](tests/TEST_CASES.md).
