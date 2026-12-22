# Kiến trúc và cách đọc mã nguồn

Đồ án IT4062 có hai chương trình C. Client đọc lệnh trong terminal và gửi JSON qua TCP IPv4. Server giữ phiên riêng cho mỗi kết nối, điều phối yêu cầu theo vai trò và lưu từng nhóm dữ liệu trong một tệp JSON. Có thể bắt đầu bằng [demo ba vai trò](../README.md#luồng-demo), rồi đọc theo thứ tự các hàm bên dưới.

## Bản đồ mã nguồn

| Mã nguồn | Điểm vào và trách nhiệm |
| --- | --- |
| [Makefile](../Makefile) | Build `bin/server` và `bin/client`. Hai chương trình dùng chung `network.c`, `ticket_protocol.c` và json-c. Server dùng thêm pthread. |
| [src/client/main.c](../src/client/main.c) · [include/client.h](../include/client.h) | `main()` đọc IPv4 và cổng, gọi `connect()`, chuyển socket vào `client_main_loop()`, rồi đóng socket khi vòng lặp kết thúc. |
| [src/client/ticket_cli.c](../src/client/ticket_cli.c) | `commands[]` ánh xạ lệnh sang action. `split_words()` tách tham số, `fill_data()` tạo payload, `exchange()` gửi và đọc phản hồi, `show_success()` hiển thị dữ liệu. |
| [src/common/ticket_protocol.c](../src/common/ticket_protocol.c) · [include/ticket_protocol.h](../include/ticket_protocol.h) | `TicketStream` giữ các byte chưa đọc hết và hai thời hạn đọc. `ticket_read_line()` chờ bằng `poll()` trước mỗi `recv()`, tách thông điệp theo LF, `ticket_send_json()` thêm LF, `ticket_parse_json()` kiểm tra UTF-8 rồi parse JSON ở chế độ strict. `trace_frame()` in nguyên bản mỗi frame ra terminal, riêng byte điều khiển được đổi thành dạng `\x1B`: `SEND` ngay trước khi gửi, `RECV` ngay khi gặp LF. Đặt `TICKET_TRACE=0` để tắt. |
| [src/common/network.c](../src/common/network.c) · [include/network.h](../include/network.h) | `send_all()` gửi tiếp từ vị trí đã gửi nếu một lần `send()` chỉ ghi được một phần. |
| [src/server/main.c](../src/server/main.c) · [include/common.h](../include/common.h) | `main()` khởi tạo thư mục và các tệp dữ liệu. `serve()` lắng nghe và nhận kết nối. `client_worker()` phục vụ một socket cho đến khi đóng kết nối, hết thời hạn đọc hoặc gặp lỗi I/O. `read_timeout()` đọc `TICKET_IDLE_TIMEOUT` và `TICKET_FRAME_TIMEOUT`. |
| [src/server/request_handler.c](../src/server/request_handler.c) · [src/server/ticket_server.h](../src/server/ticket_server.h) | `ticket_handle_request()` đọc envelope, tra `actions[]`, kiểm tra quyền và gọi hàm nghiệp vụ. `TicketSession` giữ `user_id`, địa chỉ IP của client và tham chiếu dữ liệu trong lúc xử lý yêu cầu. `TicketResult` mang dữ liệu thành công hoặc mã lỗi và thông báo. |
| [src/server/ticket_auth.c](../src/server/ticket_auth.c) | Đăng ký, xác thực, chuyển trạng thái phiên, tạo tài khoản và đổi quyền. `ticket_bootstrap_admin()` phục vụ chế độ `--init-admin`. |
| [src/server/ticket_catalog.c](../src/server/ticket_catalog.c) | Tìm phim, lọc suất, phân trang, liệt kê phòng, thêm phim, thêm và sửa suất. `check_slot()` kiểm tra khoảng giờ chiếu trên cùng phòng. `ticket_bookings()` trả lịch sử đặt vé của Buyer. |
| [src/server/ticket_booking.c](../src/server/ticket_booking.c) | `ticket_get_seats()` đọc sơ đồ. `ticket_book()` kiểm tra toàn bộ lựa chọn rồi tạo một lượt đặt chứa mảng ghế. `ticket_cancel_booking()` hủy lượt đặt của chính Buyer. |
| [src/server/ticket_store.c](../src/server/ticket_store.c) | Tệp JSON, khởi tạo dữ liệu rỗng, khóa đọc và ghi, cập nhật tệp bằng `rename()`, so khớp chuỗi, kiểm tra ngày giờ và so giờ chiếu với giờ hiện tại. |
| [src/common/utils.c](../src/common/utils.c) | Hai hàm ghi log dùng chung một mutex. `log_activity()` ghi xuống `data/server.log` và in ra console, dùng cho `CONNECT`, `DISCONNECT`, `TIMEOUT` và lỗi gửi. `log_record()` chỉ ghi xuống tệp, dùng cho các dòng `RECV` và `SEND` đã che mật khẩu, vì console đã có phần in frame của `trace_frame()`. |
| [tests/ticket_booking_test.py](../tests/ticket_booking_test.py) | Test tích hợp qua TCP. Một nhóm test chạy binary CLI thật, các nhóm còn lại có thể gọi trực tiếp action JSON và đối chiếu các tệp JSON. |

## Vòng đời kết nối và phiên

1. `main()` nạp các tệp JSON hoặc khởi tạo sáu mảng JSON rỗng lần đầu. Chế độ `--init-admin` khởi tạo tài khoản Admin đầu tiên rồi thoát. Chế độ thông thường tiếp tục vào `serve()`.
2. `serve()` gọi `socket()`, `bind()`, `listen()` và `accept()`. Mỗi kết nối được nhận có một `pthread` tách rời. Bộ đếm `active_clients` dùng atomic và giới hạn hiện tại là 100 kết nối đang phục vụ. Khi đã đủ, `ticket_reject_busy()` gửi `SERVER_BUSY` cho kết nối mới rồi đóng nó. Lỗi `accept()` của một kết nối hoặc do hết file descriptor không dừng server: vòng lặp ghi lỗi rồi nhận kết nối tiếp theo, chỉ dừng khi socket lắng nghe hỏng.
3. Mỗi `client_worker()` tạo `TicketSession` và đọc từng dòng JSON theo thứ tự trên socket đó. Các worker khác có thể đọc và xử lý socket của mình cùng lúc. Worker đóng kết nối khi phiên không gửi request mới trong 30 phút, hoặc khi một request đã bắt đầu mà chưa có LF sau 30 giây. `SO_SNDTIMEO` ngắt client không chịu đọc phản hồi.
4. Phiên mới có `user_id = 0`. `ticket_login()` tra username và so sánh mật khẩu với trường `password` trong bảng `users`. Khi khớp, hàm ghi ID tài khoản vào phiên. Sau 5 lần sai liên tiếp từ cùng địa chỉ, `login_wait()` bắt chờ 30 giây. `ticket_logout()` đặt lại về 0. Mở socket mới bắt đầu một phiên Guest mới.
5. Với mỗi yêu cầu hợp lệ, handler giữ mutex từ lúc đọc dữ liệu đến lúc xử lý xong. `authorize()` tra vai trò hiện tại theo `user_id`. Bảng `actions[]` quyết định vai trò nào được gọi hàm tương ứng. Xem [bảng action](PROTOCOL.md#bảng-action) để tra nhanh.

Trong `ticket_handle_request()`, trường `handle` là con trỏ tới hàm nghiệp vụ. Với `BOOK_TICKETS`, bảng `actions[]` gán nó cho `ticket_book()`. Handler chỉ gọi con trỏ hàm khi kiểm tra quyền trả về kết quả không có mã lỗi. [Nhánh điều phối](../src/server/request_handler.c)

```c
result = authorize(session, action);
if (!result.code)
    result = action->handle(session, data);
```

Mật khẩu được lưu nguyên văn (không băm) trong trường `password` của `users.json`. `log_request()` che các trường có tên `password` khi ghi log. [Xác thực](../src/server/ticket_auth.c) · [Ghi log yêu cầu](../src/server/request_handler.c)

## Từ lệnh đặt ghế đến file JSON

1. Với `seats 2`, server trả kích thước phòng, ghế đã đặt, phòng và giờ chiếu. CLI in `XX` cho ghế đã đặt và ghi nhớ phòng và giờ của suất. [Đọc sơ đồ](../src/server/ticket_booking.c) · [Hiển thị và ghi nhớ sơ đồ](../src/client/ticket_cli.c#L448)
2. Với `book 2 A1 A2`, client gửi `showing_id`, danh sách ghế và `expected_showing` nếu đã xem sơ đồ. [Tạo và gửi yêu cầu](../src/client/ticket_cli.c#L644)
3. Handler giữ mutex, đọc các tệp JSON rồi xác thực vai trò. `ticket_book()` đối chiếu phòng, giờ và kiểm tra tất cả ghế. Nếu có ghế đã đặt, server trả `SEAT_UNAVAILABLE`. [Điều phối](../src/server/request_handler.c) · [Kiểm tra ghế](../src/server/ticket_booking.c)
4. Khi các ghế hợp lệ, server thêm một lượt vào `bookings.json`, ghi ra tệp tạm cùng thư mục rồi dùng `rename()` để cập nhật. Server nhả khóa và gửi kết quả sau bước lưu. [Lưu dữ liệu](../src/server/ticket_store.c) · [Đóng gói phản hồi](../src/server/request_handler.c)

## Mô hình dữ liệu

```mermaid
erDiagram
    CINEMAS ||--o{ THEATERS : "có phòng"
    THEATERS ||--o{ SHOWINGS : "chứa suất"
    MOVIES ||--o{ SHOWINGS : "được chiếu"
    USERS ||--o{ BOOKINGS : "đặt vé"
    SHOWINGS ||--o{ BOOKINGS : "nhận lượt đặt"
```

| Tệp | Quan hệ và ràng buộc |
| --- | --- |
| `users.json` | Username duy nhất. Vai trò thuộc `BUYER`, `MANAGER`, `ADMIN`. |
| `movies.json` | Tên, thể loại, mô tả và thời lượng phim. |
| `cinemas.json`, `theaters.json` | Một rạp có địa điểm và nhiều phòng. Mỗi phòng lưu số hàng và cột. Bản cài mới có danh sách rạp và phòng rỗng. Admin tạo rạp và phòng qua `ticket_add_cinema()` và `ticket_add_theater()`. |
| `showings.json` | Mỗi suất nối phim với phòng và giờ bắt đầu. `check_slot()` chặn các suất chồng giờ trong cùng phòng. |
| `bookings.json` | Mỗi lượt chứa `user_id`, `showing_id`, `created_at`, mảng `seats` và trạng thái. Lượt hủy giữ ID, lưu phòng và giờ chiếu tại thời điểm hủy, đồng thời giải phóng ghế. |

Server giữ một mutex trong nội bộ tiến trình và dùng `flock()` trên `data/.tickets.lock` để đồng bộ với tiến trình khởi tạo hoặc chuyển dữ liệu. Mỗi yêu cầu ghi chỉ cập nhật tệp chứa nhóm bản ghi vừa thay đổi. [Đọc và ghi tệp](../src/server/ticket_store.c)

## Cách lần theo các chức năng khác

- **Đăng ký và phân quyền.** Từ `REGISTER`, `CREATE_USER` và `SET_ROLE` trong `actions[]`, đọc `insert_user()` và `ticket_set_role()`. Server chỉ hạ quyền Admin khi còn một Admin khác. [Nghiệp vụ tài khoản](../src/server/ticket_auth.c)
- **Tìm phim và duyệt suất.** `ticket_search()` tìm chuỗi con trong tên phim. `ticket_browse()` ghép phim, suất, phòng và rạp theo ID rồi kết hợp các bộ lọc. Cả hai phân trang theo ID. [Danh mục và phân trang](../src/server/ticket_catalog.c)
- **Xếp lịch.** Đọc `ticket_add_showing()`, `ticket_update_showing()` và `check_slot()`. Server giữ mutex trong cả bước kiểm tra và ghi. Suất nối đúng giờ kết thúc của suất trước được chấp nhận. Suất còn booking đã xác nhận bị khóa sửa giờ và phòng. [Xếp lịch](../src/server/ticket_catalog.c)

Các quy tắc giữ dữ liệu nhất quán, tình huống còn mở và cách đối chiếu bằng log và tệp JSON nằm trong [tài liệu xử lý đồng thời và kiểm thử](RELIABILITY.md).
