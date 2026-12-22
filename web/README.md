# CINELINE web UI

Giao diện web cho server đặt vé. Mỗi tab trình duyệt có một kết nối TCP riêng tới server C và dùng đúng giao thức JSON Lines mà CLI dùng. Server không cần sửa gì.

```text
Trình duyệt ──WebSocket──► web/bridge.py ──TCP, JSON Lines──► bin/server
  (UI + Network Inspector)    (chuyển nguyên frame)              (C, pthread)
```

Trình duyệt không mở được socket TCP thô, nên `bridge.py` đứng giữa. Bridge không đọc nội dung giao thức:

- Mỗi frame trang web gửi được ghi nguyên văn vào socket TCP, kèm LF.
- Mỗi dòng nhận từ server được chuyển nguyên văn về trang.
- Bridge chỉ thêm thời điểm gửi/nhận và số byte để Network Inspector hiển thị.

Bridge chỉ dùng thư viện chuẩn của Python 3, không cần cài thêm gì.

## Chạy

Terminal 1 (WSL) chạy server. Muốn có dữ liệu mới cho buổi demo thì dùng khối chuẩn bị trong [docs/DEMO.md](../docs/DEMO.md). Chạy nhanh từ thư mục gốc cũng được, CSDL nằm ở `data/` và đã có trong `.gitignore`:

```bash
make
TICKET_ADMIN_PASSWORD=Admin1234 ./bin/server --init-admin admin
./bin/server 43636
```

Terminal 2 chạy bridge, trên Windows hoặc trong WSL đều được:

```bash
python3 web/bridge.py            # Windows: python web/bridge.py
```

Mở `http://127.0.0.1:8080`, nhập `127.0.0.1` và `43636`, bấm **CONNECT**, rồi đăng nhập.

- Nếu bridge chạy trên Windows còn server chạy trong WSL, `127.0.0.1` vẫn tới được server nhờ WSL chuyển tiếp localhost.
- Đổi cổng web bằng `--listen 127.0.0.1:9000`.
- Mở nhiều tab để có nhiều client cùng lúc. Mỗi tab là một kết nối TCP và một `fd` riêng trên server.

## Chạy song song với CLI

Web UI và `bin/client` là hai client ngang hàng của cùng một server. Khi demo nên mở cạnh nhau:

| Cửa sổ | Thấy được gì |
| --- | --- |
| Terminal server | Dòng `RECV`/`SEND fd=N` cho mọi frame, của cả web lẫn CLI |
| Network Inspector trên web | Cùng frame đó, kèm giờ gửi/nhận, RTT, kích thước so với giới hạn 4096 B |
| `./bin/client 127.0.0.1 43636` | Một client khác, ví dụ để đặt mất ghế khi web đang chọn ghế |

Frame trong Inspector và dòng tương ứng trên terminal server phải giống nhau từng byte. Đây là cách kiểm chứng giao diện không tự bịa dữ liệu.

## Các màn hình

| Vai trò | Màn hình | Action dùng |
| --- | --- | --- |
| Khách | Connect · Sign in · Register | `LOGIN`, `REGISTER` |
| Buyer | Browse | `SEARCH_MOVIES`, `BROWSE_MOVIES` (lọc genre, location, date, time; trang theo `after_id`), `GET_SHOWINGS` |
| Buyer | Seats | `GET_SEATS`, `BOOK_TICKETS` kèm `expected_showing` |
| Buyer | My tickets | `LIST_BOOKINGS` (tải hết các trang, mới nhất ở trên), `CANCEL_BOOKING` (hỏi lại trước khi gửi) |
| Manager | Schedule | `LIST_THEATERS`, `BROWSE_MOVIES`, `ADD_MOVIE`, `ADD_SHOWING` (nhiều suất trong một lần ghi, lỗi một suất thì bỏ cả lô), `UPDATE_SHOWING` |
| Admin | Accounts & venues | `CREATE_USER`, `SET_ROLE`, `LIST_CINEMAS`, `LIST_THEATERS`, `ADD_CINEMA`, `ADD_THEATER` |
| Mọi vai trò | Nút tên người dùng ở góc phải | `LOGOUT` |

Đủ 19 action. Server không có action liệt kê người dùng, nên bảng tài khoản trên màn Admin chỉ ghi những tài khoản đã xuất hiện trong các phản hồi của phiên này.

## Network Inspector

- **Thống kê:** số frame gửi/nhận, tổng byte, RTT trung bình, số lỗi, đồng hồ đếm ngược thời gian chờ khi rảnh (30 phút, tính lại từ mỗi lần gửi).
- **Mỗi cặp frame:** số `id`, giờ gửi ↑ và giờ nhận ↓ đến mili giây, action hoặc mã lỗi, kích thước kèm thanh so với 4096 B, RTT.
- **Raw frame:** bấm một cặp frame để xem nguyên văn request hoặc response, kể cả ký tự LF kết thúc. Mật khẩu được che trên giao diện, bấm *show* để hiện. Trên dây và trên terminal server, mật khẩu vẫn là chữ thường.
- **Socket:** địa chỉ và cổng cục bộ của kết nối, địa chỉ server, trạng thái TCP.

RTT đo từ lúc bridge ghi frame vào socket đến lúc nó đọc đủ dòng trả lời. Con số này gồm thời gian server xử lý. Trên localhost, mọi thao tác thường chỉ mất khoảng 1–2 ms.

## Kịch bản demo nhanh trên web

1. Đăng nhập sai mật khẩu, thấy `INVALID_CREDENTIALS`. Đăng nhập lại đúng.
2. Với dữ liệu mới, Admin tạo rạp và phòng ở phần **Cinemas & theaters** của màn Admin. Manager chỉ xếp lịch được vào phòng đã có.
3. Buyer tìm `ocean`, lọc theo location, mở một suất, chọn hai ghế.
4. Từ CLI, đặt trước một trong hai ghế đó. Bấm **BOOK** trên web, thấy `SEAT_UNAVAILABLE`, ghế bị đánh dấu `TAKEN`, không ghế nào bị giữ, sơ đồ tự tải lại.
5. Manager xếp một suất trùng giờ, thấy khối đỏ nét đứt `SHOWING_CONFLICT` trên timeline. Sửa một suất đã có người đặt, thấy `SHOWING_HAS_BOOKINGS` và suất bị đánh dấu *locked*.
6. Buyer mở **My tickets**, hủy vé vừa đặt. Vé chuyển sang `CANCELLED`, ghế mở lại trên sơ đồ, và Manager bấm **RELOAD** rồi dời được suất đó nếu không còn vé nào khác.
7. Admin đổi vai trò của chính mình, thấy `PERMISSION_DENIED`, vì phải luôn còn ít nhất một admin.
8. Tắt server: web hiện `CONNECTION CLOSED` và quay về màn Connect.

## Giới hạn

- Chỉ thiết kế cho màn hình máy tính, chiều rộng từ 1280 px.
- Server đếm đăng nhập sai theo địa chỉ IP và username. Mọi trình duyệt đi qua cùng một bridge có chung địa chỉ IP, nên một người nhập sai 5 lần sẽ khiến người khác trên bridge đó cũng phải chờ 30 giây với username này.
- Bridge nghe ở `127.0.0.1` và chỉ nhận WebSocket từ chính trang của nó. Khi demo hai máy, chạy bridge trên máy client rồi nhập IP của máy server ở bước Connect.
- Bridge không kiểm tra hay sửa frame. Mọi kiểm tra hợp lệ, phân quyền và giới hạn 4096 B đều do server C làm.
