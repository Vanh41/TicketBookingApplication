# Báo cáo chạy demo và kiểm chứng

> Báo cáo này mô tả lượt chạy ngày 15/12/2026. Thư mục `logs/cli` đã được ghi lại ngày 22/12/2026 với kịch bản mới (86/86 kết quả khớp), nên số liệu trong đó khác các bảng dưới đây.

Báo cáo này ghi lại một lượt chạy đầy đủ kịch bản trong [docs/DEMO.md](../DEMO.md) bằng CLI, rồi chạy các luồng tương ứng trên giao diện web, trên cùng server và cùng thư mục dữ liệu. Mọi output, ảnh và số liệu dưới đây đều lấy từ lượt chạy thật ngày 15/12/2026 trong WSL Ubuntu.

Lượt chạy dùng nhánh `trace-and-docs-sync` sau khi merge commit `a3833ce` của `main`: server lưu dữ liệu trong 6 tệp JSON dưới `data/`, không còn SQLite. Bản báo cáo trước đó, chạy trên bản SQLite, đã được thay bằng bản này.

## Tóm tắt

| Hạng mục | Kết quả | Bằng chứng |
| --- | --- | --- |
| AT-01 · `make test` | ✅ 60/60 ca, 24.065 s | [logs/at01_make_test.txt](logs/at01_make_test.txt) |
| AT-02 · build ASan + UBSan, chạy lại toàn bộ test | ✅ 60/60 ca, 25.017 s, không có lỗi sanitizer | [logs/at02_sanitizer.txt](logs/at02_sanitizer.txt) |
| Kịch bản CLI trong DEMO.md, cảnh 1–9 | ✅ 68/68 kết quả mong đợi khớp | [logs/cli/transcript.txt](logs/cli/transcript.txt), [checks.json](logs/cli/checks.json) |
| Luồng web trên cùng server | ✅ 13 màn hình, đủ Buyer, Manager, Admin, mất kết nối | ảnh `img/web_*.png` |
| Frame trên Network Inspector so với trace server | ✅ 28/28 frame giống từng byte, kích thước byte đúng 28/28 | [logs/web_check.json](logs/web_check.json) |
| Web và CLI cùng tranh một ghế | ✅ CLI đặt C2 trước, web nhận `SEAT_UNAVAILABLE`, không ghế nào bị giữ | ảnh `web_05`, `cli_web_race_buyer_b`, `server_web_race` |

## Cách chạy và cách kiểm chứng

1. **Test tự động:** chạy `make test` và bản build sanitizer đúng như AT-01, AT-02 trong [tests/DEMO_TEST_PLAN.md](../../tests/DEMO_TEST_PLAN.md).
2. **CLI:** một harness đọc DEMO.md và chạy nguyên văn từng khối lệnh có thẻ `replay`, theo đúng thứ tự trong tài liệu:
   - Mỗi terminal trong tài liệu là một tiến trình `./bin/client` thật, chạy qua pty.
   - Mỗi lệnh được gõ từng dòng, và toàn bộ màn hình client, gồm cả dòng trace `SEND`/`RECV`, được ghi lại theo từng lệnh.
   - Khối `bash` chạy trong một shell riêng, đóng vai terminal 5.
   - Output của server được ghi vào [logs/cli/server.txt](logs/cli/server.txt).
3. **Đối chiếu CLI:** mỗi kết quả mong đợi trong các bảng của DEMO.md được so tự động với output thật. Với sơ đồ ghế, bộ so đọc đúng vị trí `XX` trong lưới. Với trace, bộ so kiểm tra cặp `RECV`/`SEND` cùng `id`, cùng `fd`.
4. **Web:** sau cảnh 8 (server đã khởi động lại), server được giữ chạy. Giao diện web kết nối vào đúng server đó và dùng dữ liệu vừa tạo từ CLI:
   - Mọi thao tác đi qua chính các nút và ô nhập của trang: sự kiện click và input được phát vào DOM, qua cùng handler như khi người dùng bấm.
   - Ảnh chụp lấy từ Chrome ở độ phân giải gấp đôi, khung nhìn 1442×766.
5. **Đối chiếu web:** xuất toàn bộ frame mà Network Inspector ghi được, rồi so từng frame với dòng `RECV`/`SEND` tương ứng của server, theo thứ tự trên cùng socket `fd=5`.

Ảnh terminal được dựng từ đúng các dòng output đã ghi, không sửa chữ nào, chỉ tô màu:
- Lệnh gõ vào màu xanh dương.
- Trace frame màu xám.
- Lỗi màu đỏ, thành công màu xanh lá.

Dòng `> lệnh` trong ảnh là lệnh harness gõ vào stdin. Client không tự in lại lệnh này vì stdin không phải terminal.

Giờ trong trace server là giờ UTC, ví dụ `04:55:05`. Giờ trên Inspector của web là giờ máy (UTC+7), ví dụ `11:55:05`. Hai bên lệch nhau đúng 7 giờ, phần phút, giây và mili giây khớp nhau trong khoảng 1–2 ms.

## Phần 1 · Kịch bản CLI theo DEMO.md

### Chuẩn bị

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| P-1 | server | `make; --init-admin; server 43636` | An admin account is configured. · Ticket server listening on TCP port 43636 | <code>make: Nothing to be done for 'all'.<br>[2026-12-15 04:53:42] INIT_ADMIN status=STARTED<br>[2026-12-15 04:53:42] INIT_ADMIN status=CREATED user_id=1 username=admin<br>…</code> | ✅ |
| P-2 | clients | `./bin/client 127.0.0.1 43636` | ✓ Connected to server successfully! (mỗi client) · server in CONNECT fd=N | <code>staff: Connecting to 127.0.0.1:43636 ... \| ✓ Connected to server successfully!<br>buyer_a: Connecting to 127.0.0.1:43636 ... \| ✓ Connected to server successfully!<br>buyer_b: Connecting to 127.0.0.1:43636 ... \| ✓ Connected to server successfully!<br>…</code> | ✅ |

**Terminal server: khởi tạo admin, lắng nghe cổng 43636, rồi các frame của cảnh 1**

![Terminal server: khởi tạo admin, lắng nghe cổng 43636, rồi các frame của cảnh 1](img/server_c0_c1.png)

### Cảnh 1 · Admin và phân quyền

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 1-1 | staff | `search "Đại Dương"` | NOT_LOGGED_IN: Log in to use this action. | <code>NOT_LOGGED_IN: Log in to use this action.</code> | ✅ |
| 1-2 | staff | `login admin Admin1234` | Logged in as ADMIN (user #1). | <code>Logged in as ADMIN (user #1).</code> | ✅ |
| 1-3 | staff | `create-user manager BUYER Manager1234` | Created user #2. | <code>Created user #2.</code> | ✅ |
| 1-4 | staff | `set-role 2 MANAGER` | User #2 now has the MANAGER role. | <code>User #2 now has the MANAGER role.</code> | ✅ |
| 1-5 | staff | `create-user buyer_b BUYER BuyerB1234` | Created user #3. | <code>Created user #3.</code> | ✅ |
| 1-6 | staff | `set-role 999 BUYER` | NOT_FOUND: User not found. | <code>NOT_FOUND: User not found.</code> | ✅ |
| 1-7 | staff | `set-role 1 BUYER` | PERMISSION_DENIED: At least one admin account must remain. | <code>PERMISSION_DENIED: At least one admin account must remain.</code> | ✅ |
| 1-8 | staff | `logout` | Logged out. | <code>Logged out.</code> | ✅ |
| 1-9 | server | `trace RECV/SEND cùng id` | Có cặp RECV fd=N \| {"id":k,...} và SEND fd=N \| {"id":k,...} | <code>[04:53:43.876] RECV fd=4 \| {"id":2,"action":"LOGIN","data":{"username":"admin","password":"Admin1234"}}<br>[04:53:43.936] SEND fd=4 \| {"id":2,"status":"OK","data":{"user_id":1,"role":"ADMIN"}}</code> | ✅ |

**Terminal 2 (staff)**

![Terminal 2 (staff)](img/cli_c1_staff.png)

### Cảnh 2 · Manager thêm phim và lịch chiếu

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 2-1 | staff | `login manager Manager1234` | Logged in as MANAGER (user #2). | <code>Logged in as MANAGER (user #2).</code> | ✅ |
| 2-2 | staff | `theaters` | #1 · Hanoi · 6x10 · #2 · 5x8 · #3 · Da Nang · #4 · 4x8 | <code>#1 Cinema Hanoi / Room 1 \| Hanoi \| 6x10 seats<br>#2 Cinema Hanoi / Room 2 \| Hanoi \| 5x8 seats<br>#3 Cinema Da Nang / Room 1 \| Da Nang \| 6x10 seats<br>…</code> | ✅ |
| 2-3 | staff | `add-movie "Đại Dương" "Phiêu lưu" 120 "Chuyến đi biển."` | Created movie #1. | <code>Created movie #1.</code> | ✅ |
| 2-4 | staff | `add-movie "Đêm Thành Phố" "Tâm lý" 90 "Một đêm trong thành phố."` | Created movie #2. | <code>Created movie #2.</code> | ✅ |
| 2-5 | staff | `add-showing 1 1 "2030-01-15 18:00" 3 "2030-01-15 18:00" 1 "2030-01-15 ` | Created showings #1 #2 #3. | <code>Created showings #1 #2 #3.</code> | ✅ |
| 2-6 | staff | `add-showing 2 2 "2030-01-15 19:30"` | Created showings #4. | <code>Created showings #4.</code> | ✅ |
| 2-7 | staff | `update-showing 2 theater_id=4 starts_at="2030-01-15 19:30"` | Showing #2 updated to theater #4 at 2030-01-15 19:30. | <code>Showing #2 updated to theater #4 at 2030-01-15 19:30.</code> | ✅ |
| 2-8 | staff | `showings 1` | #1 · 18:00 · #2 · 19:30 · #3 · 20:00 | <code>#1 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 18:00<br>#2 Đại Dương \| Phiêu lưu \| Cinema Da Nang / Room 2 \| Da Nang \| 2030-01-15 19:30<br>#3 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 20:00</code> | ✅ |
| 2-9 | staff | `add-showing 1 1 "2030-01-15 19:59"` | SHOWING_CONFLICT: The theater already has an overlapping showing. | <code>SHOWING_CONFLICT: The theater already has an overlapping showing.</code> | ✅ |
| 2-10 | staff | `update-showing 3 starts_at="2030-01-15 19:30"` | SHOWING_CONFLICT: The theater already has an overlapping showing. | <code>SHOWING_CONFLICT: The theater already has an overlapping showing.</code> | ✅ |
| 2-11 | staff | `add-showing 1 3 "2030-01-16 18:00" 999 "2030-01-16 18:00"` | NOT_FOUND: Theater not found. | <code>NOT_FOUND: Theater not found.</code> | ✅ |
| 2-12 | staff | `showings 1` | #1 · #2 · #3 | <code>#1 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 18:00<br>#2 Đại Dương \| Phiêu lưu \| Cinema Da Nang / Room 2 \| Da Nang \| 2030-01-15 19:30<br>#3 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 20:00</code><br>*Lô có phòng #999 bị bỏ cả lô, kể cả suất hợp lệ ở phòng #3* | ✅ |

**Terminal 2 (staff)**

![Terminal 2 (staff)](img/cli_c2_staff.png)

### Cảnh 3 · Buyer tìm phim và đặt nhiều ghế

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 3-1 | buyer_a | `browse` | NOT_LOGGED_IN: Log in to use this action. | <code>NOT_LOGGED_IN: Log in to use this action.</code> | ✅ |
| 3-2 | buyer_a | `login buyer_a BuyerA1234` | INVALID_CREDENTIALS: Invalid username or password. | <code>INVALID_CREDENTIALS: Invalid username or password.</code> | ✅ |
| 3-3 | buyer_a | `register buyer_a BuyerA1234` | Created user #4. | <code>Created user #4.</code> | ✅ |
| 3-4 | buyer_a | `register buyer_a BuyerA1234` | USERNAME_TAKEN: That username already exists. | <code>USERNAME_TAKEN: That username already exists.</code> | ✅ |
| 3-5 | buyer_a | `login buyer_a SaiMatKhau1` | INVALID_CREDENTIALS: Invalid username or password. | <code>INVALID_CREDENTIALS: Invalid username or password.</code><br>*Giống hệt thông báo khi tài khoản không tồn tại* | ✅ |
| 3-6 | buyer_a | `login buyer_a BuyerA1234` | Logged in as BUYER (user #4). | <code>Logged in as BUYER (user #4).</code> | ✅ |
| 3-7 | buyer_a | `search "đẠI dƯƠNG"` | #1 Đại Dương \| Phiêu lưu \| 120 min | <code>#1 Đại Dương \| Phiêu lưu \| 120 min</code> | ✅ |
| 3-8 | buyer_a | `search "khong co phim nay"` | No movies found. | <code>No movies found.</code> | ✅ |
| 3-9 | buyer_a | `browse location="Hanoi"` | Suất #1, #3, #4 | <code>#1 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 18:00<br>#3 Đại Dương \| Phiêu lưu \| Cinema Hanoi / Room 1 \| Hanoi \| 2030-01-15 20:00<br>#4 Đêm Thành Phố \| Tâm lý \| Cinema Hanoi / Room 2 \| Hanoi \| 2030-01-15 19:30</code> | ✅ |
| 3-10 | buyer_a | `browse time=19:30` | Suất #2, #4 | <code>#2 Đại Dương \| Phiêu lưu \| Cinema Da Nang / Room 2 \| Da Nang \| 2030-01-15 19:30<br>#4 Đêm Thành Phố \| Tâm lý \| Cinema Hanoi / Room 2 \| Hanoi \| 2030-01-15 19:30</code> | ✅ |
| 3-11 | buyer_a | `browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30` | Suất #2 | <code>#2 Đại Dương \| Phiêu lưu \| Cinema Da Nang / Room 2 \| Da Nang \| 2030-01-15 19:30</code> | ✅ |
| 3-12 | buyer_a | `seats 2` | Theater #4, 2030-01-15 19:30 · 4 hàng A–D × 8 cột · mọi ghế trống | <code>Theater #4, 2030-01-15 19:30<br>Screen<br> A1  A2  A3  A4  A5  A6  A7  A8 <br>…</code> | ✅ |
| 3-13 | buyer_a | `book 2 A1 A2` | Booking #1 confirmed. | <code>Booking #1 confirmed.</code> | ✅ |
| 3-14 | buyer_a | `seats 2` | A1, A2 là XX | <code>Theater #4, 2030-01-15 19:30<br>Screen<br> XX  XX  A3  A4  A5  A6  A7  A8 <br>…</code> | ✅ |
| 3-15 | buyer_a | `book 2 A2 A1` | SEAT_UNAVAILABLE: Seat A2 is already booked. | <code>SEAT_UNAVAILABLE: Seat A2 is already booked.</code> | ✅ |
| 3-16 | buyer_a | `book 2 A1 A1` | INVALID_REQUEST: Select each seat only once. | <code>INVALID_REQUEST: Select each seat only once.</code> | ✅ |
| 3-17 | buyer_a | `book 2 E1` | INVALID_REQUEST: At least one seat is outside the theater layout. | <code>INVALID_REQUEST: At least one seat is outside the theater layout.</code> | ✅ |
| 3-18 | buyer_a | `add-movie "X" "Y" 90 "Z"` | PERMISSION_DENIED: Your role cannot use this action. | <code>PERMISSION_DENIED: Your role cannot use this action.</code> | ✅ |

**Terminal 3 (Buyer A)**

![Terminal 3 (Buyer A)](img/cli_c3_buyer_a.png)

### Cảnh 4 · Ghế đã đặt và lượt đặt bị từ chối cả lô

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 4-1 | buyer_b | `login buyer_b BuyerB1234` | Logged in as BUYER (user #3). | <code>Logged in as BUYER (user #3).</code> | ✅ |
| 4-2 | buyer_b | `book 2 B1 A2` | SEAT_UNAVAILABLE: Seat A2 is already booked. | <code>SEAT_UNAVAILABLE: Seat A2 is already booked.</code> | ✅ |
| 4-3 | buyer_b | `seats 2` | A1, A2 là XX, B1 vẫn trống | <code>Theater #4, 2030-01-15 19:30<br>Screen<br> XX  XX  A3  A4  A5  A6  A7  A8 <br>…</code> | ✅ |
| 4-4 | buyer_b | `book 2 B1` | Booking #2 confirmed. | <code>Booking #2 confirmed.</code> | ✅ |
| 4-5 | staff | `update-showing 2 starts_at="2030-01-15 20:00"` | SHOWING_HAS_BOOKINGS: A showing with bookings cannot be changed. | <code>SHOWING_HAS_BOOKINGS: A showing with bookings cannot be changed.</code> | ✅ |

**Terminal 4 (Buyer B)**

![Terminal 4 (Buyer B)](img/cli_c4_buyer_b.png)

**Terminal 2 (staff)**

![Terminal 2 (staff)](img/cli_c4_staff.png)

### Cảnh 5 · Hai Buyer tranh ghế cùng lúc

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 5-1 | observer | `race buyer_a B1 B2 & buyer_b B3 B2` | Đúng một Booking #3 confirmed. và một SEAT_UNAVAILABLE | <code>Booking #3 confirmed.<br>SEAT_UNAVAILABLE: Seat B2 is already booked.</code> | ✅ |
| 5-2 | server | `trace BOOK_TICKETS suất 1` | Hai RECV BOOK_TICKETS suất 1 từ hai fd khác nhau, cách nhau vài ms | <code>[04:54:04.170] RECV fd=7 \| {"id":2,"action":"BOOK_TICKETS","data":{"showing_id":1,"seats":["B1","B2"]}}<br>[04:54:04.232] RECV fd=8 \| {"id":2,"action":"BOOK_TICKETS","data":{"showing_id":1,"seats":["B3","B2"]}}</code><br>*cách nhau 62.0 ms* | ✅ |
| 5-3 | buyer_a | `seats 1` | Hàng B có đúng hai ghế XX (B1 B2 hoặc B2 B3) | <code>Theater #1, 2030-01-15 18:00<br>Screen<br> A1  A2  A3  A4  A5  A6  A7  A8  A9  A10<br>…</code><br>*người thắng: buyer_a (B1 B2)* | ✅ |

**Terminal 5: hai client chạy song song**

![Terminal 5: hai client chạy song song](img/cli_c5_observer.png)

**Terminal server: hai BOOK_TICKETS từ fd=7 và fd=8**

![Terminal server: hai BOOK_TICKETS từ fd=7 và fd=8](img/server_c5_race.png)

**Terminal 3: sơ đồ suất 1 sau tranh chấp**

![Terminal 3: sơ đồ suất 1 sau tranh chấp](img/cli_c5_buyer_a.png)

### Cảnh 6 · Sơ đồ ghế cũ sau khi Manager đổi lịch

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 6-1 | buyer_a | `seats 3` | Theater #1, 2030-01-15 20:00 | <code>Theater #1, 2030-01-15 20:00<br>Screen<br> A1  A2  A3  A4  A5  A6  A7  A8  A9  A10<br>…</code> | ✅ |
| 6-2 | staff | `update-showing 3 starts_at="2030-01-15 20:30"` | Showing #3 updated to theater #1 at 2030-01-15 20:30. | <code>Showing #3 updated to theater #1 at 2030-01-15 20:30.</code> | ✅ |
| 6-3 | buyer_a | `book 3 C1` | SHOWING_CHANGED: The showing changed. Open the seat map again before booking. | <code>SHOWING_CHANGED: The showing changed. Open the seat map again before booking.</code> | ✅ |
| 6-4 | buyer_a | `seats 3` | Theater #1, 2030-01-15 20:30 | <code>Theater #1, 2030-01-15 20:30<br>Screen<br> A1  A2  A3  A4  A5  A6  A7  A8  A9  A10<br>…</code> | ✅ |
| 6-5 | buyer_a | `book 3 C1` | Booking #4 confirmed. | <code>Booking #4 confirmed.</code> | ✅ |

**Terminal 3 (Buyer A)**

![Terminal 3 (Buyer A)](img/cli_c6_buyer_a.png)

**Terminal 2 (staff)**

![Terminal 2 (staff)](img/cli_c6_staff.png)

### Cảnh 7 · Frame thô, TCP bị chia nhỏ và timeout

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 7-1 | observer | `3 frame trong một lần gửi (nc)` | {"id":1,"status":"ERROR","error":{"code":"NOT_LOGGED_IN","message":"Log in to use this action."}}<br>{"id":null,"status":"ERROR","error":{"code":"INVALID_REQUEST","message":"Expected a JSON object with a positive id, action, and data object."}}<br>{"id":2,"status":"ERROR","error":{"code":"UNKNOWN_ACTION","message":"Unknown action."}} | <code>{"id":1,"status":"ERROR","error":{"code":"NOT_LOGGED_IN","message":"Log in to use this action."}}<br>{"id":null,"status":"ERROR","error":{"code":"INVALID_REQUEST","message":"Expected a JSON object with a positive id, action, and data object."}}<br>{"id":2,"status":"ERROR","error":{"code":"UNKNOWN_ACTION","message":"Unknown a…</code> | ✅ |
| 7-2 | observer | `frame chia hai mảnh cách 2 s` | {"id":7,...NOT_LOGGED_IN...} sau khoảng 2 s | <code>{"id":7,"status":"ERROR","error":{"code":"NOT_LOGGED_IN","message":"Log in to use this action."}}</code><br>*lệnh mất 2.0 s* | ✅ |
| 7-3 | server | `trace frame ghép` | Một dòng RECV duy nhất chứa frame đầy đủ | <code>[04:54:09.962] RECV fd=7 \| {"id":7,"action":"LOGOUT","data":{}}</code> | ✅ |
| 7-4 | observer | `frame bỏ dở không LF` | cat không in gì, kết thúc sau khoảng 10 s | <code>real	0m10.012s<br>user	0m0.003s<br>sys	0m0.000s</code><br>*real 10.012 s* | ✅ |
| 7-5 | server | `trace timeout` | TIMEOUT fd=N incomplete request rồi DISCONNECT fd=N | <code>[2026-12-15 04:54:04] DISCONNECT fd=8<br>[2026-12-15 04:54:19] TIMEOUT fd=8 incomplete request<br>[2026-12-15 04:54:19] DISCONNECT fd=8</code> | ✅ |

**Terminal 5 (quan sát)**

![Terminal 5 (quan sát)](img/cli_c7_observer.png)

**Terminal server**

![Terminal server](img/server_c7_raw.png)

### Cảnh 8 · Log và dữ liệu bền vững

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 8-1 | observer | `grep LOGIN trong server.log` | Mật khẩu là <redacted> | <code>[2026-12-15 04:53:43] RECV fd=4 id=2 action=LOGIN user_id=0 data={"username":"admin","password":"<redacted>"}<br>[2026-12-15 04:53:43] SEND fd=4 id=2 action=LOGIN status=OK code=- response={"id":2,"status":"OK","data":{"user_id":1,"role":"ADMIN"}}<br>[2026-12-15 04:53:47] RECV fd=4 id=9 action=LOGIN user_id=0 data={"username…</code> | ✅ |
| 8-2 | observer | `grep lỗi trong server.log` | Có SEAT_UNAVAILABLE, SHOWING_CHANGED, TIMEOUT | <code>[2026-12-15 04:53:43] RECV fd=4 id=2 action=LOGIN user_id=0 data={"username":"admin","password":"<redacted>"}<br>[2026-12-15 04:53:43] SEND fd=4 id=2 action=LOGIN status=OK code=- response={"id":2,"status":"OK","data":{"user_id":1,"role":"ADMIN"}}<br>[2026-12-15 04:53:47] RECV fd=4 id=9 action=LOGIN user_id=0 data={"username…</code> | ✅ |
| 8-3 | observer | `bookings.json` | Suất 1: hai ghế của booking 3 · Suất 2: A1 A2 (booking 1), B1 (booking 2) · Suất 3: C1 (booking 4) | <code>1 B1 B2 booking 3<br>2 A1 A2 booking 1<br>2 B1 booking 2<br>…</code> | ✅ |
| 8-4 | observer | `movies` | Hai phim giữ đúng tên, thời lượng, mô tả tiếng Việt | <code>1 Đại Dương 120 Chuyến đi biển.<br>2 Đêm Thành Phố 90 Một đêm trong thành phố.</code> | ✅ |
| 8-5 | observer | `users.json` | Bốn user, chỉ có password_hash 64 ký tự hex và salt 32 ký tự hex | <code>1 admin ADMIN 64 32<br>2 manager MANAGER 64 32<br>3 buyer_b BUYER 64 32<br>…</code> | ✅ |
| 8-6 | server | `khởi động lại server` | Ticket server listening on TCP port 43636 | <code>[2026-12-15 04:54:20] Ticket server listening on TCP port 43636</code> | ✅ |
| 8-7 | buyer_a_new | `login buyer_a BuyerA1234` | Logged in as BUYER (user #4). | <code>Logged in as BUYER (user #4).</code> | ✅ |
| 8-8 | buyer_a_new | `seats 2` | A1, A2, B1 vẫn là XX sau khi khởi động lại | <code>Theater #4, 2030-01-15 19:30<br>Screen<br> XX  XX  A3  A4  A5  A6  A7  A8 <br>…</code> | ✅ |

**Terminal 5: server.log và các tệp JSON**

![Terminal 5: server.log và các tệp JSON](img/cli_c8_observer.png)

**Terminal server: khởi động lại**

![Terminal server: khởi động lại](img/server_c8_restart.png)

**Terminal 3: client mới sau khi restart**

![Terminal 3: client mới sau khi restart](img/cli_c8_buyer_a_new.png)

### Cảnh 9 · Ca kiểm thử tự động

| # | Terminal | Lệnh | Kết quả mong đợi | Kết quả thực tế | Khớp |
| --- | --- | --- | --- | --- | --- |
| 9-1 | observer | `tests 33, 51, 59, 60` | Ran 4 tests · OK | <code>test_59_server_keeps_accepting_after_running_out_of_descriptors (__main__.NetworkTests.test_59_server_keeps_accepting_after_running_out_of_descriptors) ... ok<br>test_60_read_timeouts_close_idle_and_incomplete_requests (__main__.NetworkTests.test_60_read_timeouts_close_idle_and_incomplete_requests) ... ok<br>----------------…</code><br>*5.8 s* | ✅ |

**Terminal 5**

![Terminal 5](img/cli_c9_observer.png)

### Những điểm đáng chú ý trong lượt chạy CLI

- **Cảnh 5, tranh ghế:** hai lệnh `BOOK_TICKETS` của suất 1 đến từ `fd=7` và `fd=8`, cách nhau 62.0 ms. Bên thắng là buyer_a (B1 B2).
  - Hai `LOGIN` đến cùng lúc (`.107`). Với bản JSON, mọi request chạy lần lượt dưới cùng một khóa: buyer_a được xử lý trước và nhận trả lời ở `.169`, rồi `LOGIN` của buyer_b mới được băm và trả lời ở `.232`.
  - Lệnh đặt của buyer_a đến ở `.170`, nhưng phải chờ phần băm mật khẩu của buyer_b xong mới được xử lý, nên cũng trả lời ở `.232`. Đây là cái giá của khóa chung: một lệnh đặt vé nhanh có thể phải chờ khoảng 60 ms sau một lệnh `LOGIN`.
  - Vì vậy hai lệnh đặt cách nhau khoảng 62 ms, xa hơn nhiều so với 3 ms ở bản SQLite. Kết quả vẫn đúng: chỉ một bên được ghế.
  - Bên thua nhận `SEAT_UNAVAILABLE: Seat B2 is already booked.` và ghế B3 của bên thua không bị giữ.
- **Cảnh 7, frame bỏ dở:** server đóng kết nối sau 10.012 s, đúng với `TICKET_FRAME_TIMEOUT=10`. Frame chia hai mảnh được ghép thành một dòng `RECV` duy nhất, cả lệnh mất 2.0 s.
- **Cảnh 8, dữ liệu bền vững:**
  - `server.log` thay mật khẩu bằng `<redacted>`.
  - `users.json` chỉ lưu `password_hash` 64 ký tự hex (32 byte) và `salt` 32 ký tự hex (16 byte) của PBKDF2-HMAC-SHA256, không có mật khẩu gốc.
  - `bookings.json` có đúng 4 booking, mỗi booking giữ danh sách ghế của nó.
  - Sau khi khởi động lại, suất 2 vẫn còn A1, A2, B1.
- **Cảnh 9:** 4 ca 33, 51, 59, 60 qua trong 5.8 s.

## Phần 2 · Giao diện web trên cùng server

Server vẫn là tiến trình đã khởi động lại ở cảnh 8, nên dữ liệu web nhìn thấy chính là dữ liệu CLI vừa tạo: 4 user, 2 phim, suất 1–4, các booking 1–4.

Bridge chạy bằng lệnh `python web/bridge.py`. Trang web kết nối tới `127.0.0.1:43636` và được server cấp `fd=5`, từ cổng cục bộ `127.0.0.1:52045`.

### W-1 · Kết nối và đăng nhập sai

Frame: #1 `LOGIN` → INVALID_CREDENTIALS (64.73 ms).

Thông báo `INVALID_CREDENTIALS` giống hệt CLI ở cảnh 3. RTT khoảng 65 ms do PBKDF2 600 000 vòng. Inspector hiện frame response nguyên văn kèm ký tự LF.

![W-1 · Kết nối và đăng nhập sai](img/web_01_login_invalid.png)

### W-2 · Buyer A đăng nhập, xem tất cả suất

Frame: #2 `LOGIN` → OK (62.28 ms), #3 `BROWSE_MOVIES` → OK (1.13 ms).

Danh sách 4 suất được xếp theo giờ: #1 18:00, #2 19:30, #4 19:30, #3 20:30. Suất #3 hiện 20:30 vì Manager đã dời ở cảnh 6.

![W-2 · Buyer A đăng nhập, xem tất cả suất](img/web_02_browse_all.png)

### W-3 · Tìm "đẠI dƯƠNG" và lọc location Hanoi

Frame: #4 `SEARCH_MOVIES` → OK (1.14 ms), #5 `BROWSE_MOVIES` → OK (1.07 ms).

Tìm kiếm không phân biệt hoa thường, kể cả chữ có dấu, ra phim #1 Đại Dương. Lọc Hanoi ra suất #1, #3, #4, giống `browse location="Hanoi"` ở cảnh 3.

![W-3 · Tìm "đẠI dƯƠNG" và lọc location Hanoi](img/web_03_search_filter.png)

### W-4 · Sơ đồ suất #2

Frame: #7 `GET_SEATS` → OK (1.27 ms).

Ghế đã đặt là A1, A2, B1, đúng với lệnh `seats 2` của client mới ở cảnh 8.

![W-4 · Sơ đồ suất #2](img/web_04_seats_showing2.png)

### W-5 · Web và CLI tranh ghế C2

Frame: #8 `BOOK_TICKETS` → SEAT_UNAVAILABLE (1.42 ms), #9 `GET_SEATS` → OK (1.32 ms).

Web chọn C1, C2. Một client CLI thật đăng nhập buyer_b và đặt C2 trước (booking #5). Khi web bấm BOOK với sơ đồ cũ, server trả `SEAT_UNAVAILABLE: Seat C2 is already booked.`, C2 bị gắn nhãn TAKEN, C1 vẫn được chọn, không ghế nào bị giữ, sơ đồ tự tải lại.

![W-5 · Web và CLI tranh ghế C2](img/web_05_seat_taken.png)

**Terminal 4: client CLI của buyer_b đặt C2 trong lúc web đang chọn ghế**

![CLI buyer_b](img/cli_web_race_buyer_b.png)

**Terminal server: web (`fd=5`) xem sơ đồ, CLI (`fd=4`) kết nối, đặt C2 rồi ngắt, sau đó lệnh đặt của web bị từ chối**

![Server trace](img/server_web_race.png)

### W-6 · Đặt lại C1

Frame: #10 `BOOK_TICKETS` → OK (2.01 ms), #11 `GET_SEATS` → OK (1.59 ms).

Booking #6 thành công. Sơ đồ còn A1, A2, B1, C1, C2 đã đặt.

![W-6 · Đặt lại C1](img/web_06_booked.png)

### W-7 · Manager mở lịch chiếu

Frame: #13 `LOGIN` → OK (71.98 ms), #14 `LIST_THEATERS` → OK (2.27 ms), #15 `BROWSE_MOVIES` → OK (2.23 ms), #16 `SEARCH_MOVIES` → OK (1.23 ms), #17 `SEARCH_MOVIES` → OK (1.59 ms).

Timeline 4 phòng khớp lệnh `theaters` ở cảnh 2. Suất #1 và #3 cùng phòng #1, suất #3 đã dời về 20:30. Trang tự gửi #16 để lấy tên phim #2. Frame #17 trùng nội dung là do harness bấm thêm nút tìm phim, không ảnh hưởng gì.

![W-7 · Manager mở lịch chiếu](img/web_07_schedule.png)

### W-8 · Xếp suất 19:59 ở phòng #1

Frame: #18 `ADD_SHOWING` → SHOWING_CONFLICT (1.5 ms).

Server từ chối bằng `SHOWING_CONFLICT`, giống cảnh 2. Timeline vẽ khối đỏ nét đứt ở đúng vị trí bị trùng với suất 18:00–20:00.

![W-8 · Xếp suất 19:59 ở phòng #1](img/web_08_showing_conflict.png)

### W-9 · Dời suất #2 đã có vé

Frame: #19 `UPDATE_SHOWING` → SHOWING_HAS_BOOKINGS (1.38 ms).

Server từ chối bằng `SHOWING_HAS_BOOKINGS`, giống cảnh 4. Thông báo lỗi hiện ngay ở đầu trang, khối #2 chuyển sang trạng thái khóa với nhãn `locked`.

![W-9 · Dời suất #2 đã có vé](img/web_09_has_bookings.png)

### W-10 · Thêm phim và xếp hai suất trong một lệnh

Frame: #20 `ADD_MOVIE` → OK (1.64 ms), #21 `ADD_SHOWING` → OK (2.96 ms).

Phim #3 Mùa Gió được tạo, sau đó suất #5 và #6 được tạo trong một lần `ADD_SHOWING` (cả lô cùng được lưu hoặc cùng bị bỏ). Suất #6 bắt đầu 21:00, nối đúng biên với suất #4 kết thúc lúc 21:00.

![W-10 · Thêm phim và xếp hai suất trong một lệnh](img/web_10_publish_ok.png)

### W-11 · Admin tạo tài khoản và đổi quyền

Frame: #26 `CREATE_USER` → OK (74.13 ms), #27 `SET_ROLE` → NOT_FOUND (1.3 ms), #28 `SET_ROLE` → PERMISSION_DENIED (1.33 ms).

Tạo được user #5. Đổi quyền user 999 ra `NOT_FOUND`. Hạ quyền admin #1 ra `PERMISSION_DENIED`. Cả hai lỗi giống cảnh 1.

![W-11 · Admin tạo tài khoản và đổi quyền](img/web_11_admin.png)

### W-12 · Raw request của LOGIN

Frame: #25 `LOGIN` → OK (64.47 ms).

Inspector che mật khẩu thành dấu chấm trên màn hình, còn trên dây và trên terminal server mật khẩu vẫn là chữ thường.

![W-12 · Raw request của LOGIN](img/web_12_inspector_login_masked.png)

### W-13 · Dừng server khi web đang kết nối

Frame: —.

Web báo `CONNECTION CLOSED: server closed the connection.`, quay về màn Connect, trạng thái TCP chuyển sang CLOSED.

![W-13 · Dừng server khi web đang kết nối](img/web_13_server_stopped.png)

## Phần 3 · Inspector so với trace server

Mỗi dòng dưới đây là một frame Network Inspector ghi được. Cột **Khớp** nghĩa là request và response trên web trùng từng byte với dòng `RECV` và dòng `SEND` liền sau nó trên cùng `fd=5` của server, theo đúng thứ tự.

Cột byte tính cả ký tự LF và khớp với độ dài UTF-8 thật của frame. RTT do bridge đo, từ lúc ghi frame vào socket đến lúc đọc đủ dòng trả lời.

Phiên web bắt đầu ở dòng `[2026-12-15 04:54:44] CONNECT fd=5 peer=127.0.0.1` của trace server.

| id | Action | Kết quả | Request | Response | RTT | Server nhận → gửi (UTC) | Khớp |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | `LOGIN` | INVALID_CREDENTIALS | 81 B | 107 B | 64.73 ms | 04:54:44.598 → 04:54:44.662 | ✅ |
| 2 | `LOGIN` | OK | 80 B | 59 B | 62.28 ms | 04:54:52.030 → 04:54:52.091 | ✅ |
| 3 | `BROWSE_MOVIES` | OK | 44 B | 698 B | 1.13 ms | 04:54:52.117 → 04:54:52.118 | ✅ |
| 4 | `SEARCH_MOVIES` | OK | 68 B | 114 B | 1.14 ms | 04:54:59.037 → 04:54:59.037 | ✅ |
| 5 | `BROWSE_MOVIES` | OK | 62 B | 532 B | 1.07 ms | 04:54:59.397 → 04:54:59.398 | ✅ |
| 6 | `BROWSE_MOVIES` | OK | 44 B | 698 B | 1.42 ms | 04:55:05.029 → 04:55:05.029 | ✅ |
| 7 | `GET_SEATS` | OK | 54 B | 131 B | 1.27 ms | 04:55:05.407 → 04:55:05.408 | ✅ |
| 8 | `BOOK_TICKETS` | SEAT_UNAVAILABLE | 144 B | 101 B | 1.42 ms | 04:55:18.711 → 04:55:18.712 | ✅ |
| 9 | `GET_SEATS` | OK | 54 B | 136 B | 1.32 ms | 04:55:18.720 → 04:55:18.720 | ✅ |
| 10 | `BOOK_TICKETS` | OK | 140 B | 48 B | 2.01 ms | 04:55:25.189 → 04:55:25.190 | ✅ |
| 11 | `GET_SEATS` | OK | 55 B | 142 B | 1.59 ms | 04:55:25.205 → 04:55:25.205 | ✅ |
| 12 | `LOGOUT` | OK | 38 B | 34 B | 2.03 ms | 04:55:32.051 → 04:55:32.052 | ✅ |
| 13 | `LOGIN` | OK | 82 B | 62 B | 71.98 ms | 04:55:32.416 → 04:55:32.487 | ✅ |
| 14 | `LIST_THEATERS` | OK | 45 B | 424 B | 2.27 ms | 04:55:32.503 → 04:55:32.504 | ✅ |
| 15 | `BROWSE_MOVIES` | OK | 45 B | 699 B | 2.23 ms | 04:55:32.531 → 04:55:32.532 | ✅ |
| 16 | `SEARCH_MOVIES` | OK | 73 B | 115 B | 1.23 ms | 04:55:32.566 → 04:55:32.567 | ✅ |
| 17 | `SEARCH_MOVIES` | OK | 73 B | 115 B | 1.59 ms | 04:55:33.664 → 04:55:33.665 | ✅ |
| 18 | `ADD_SHOWING` | SHOWING_CONFLICT | 113 B | 123 B | 1.5 ms | 04:55:41.308 → 04:55:41.308 | ✅ |
| 19 | `UPDATE_SHOWING` | SHOWING_HAS_BOOKINGS | 91 B | 122 B | 1.38 ms | 04:55:47.366 → 04:55:47.367 | ✅ |
| 20 | `ADD_MOVIE` | OK | 133 B | 46 B | 1.64 ms | 04:55:57.286 → 04:55:57.287 | ✅ |
| 21 | `ADD_SHOWING` | OK | 161 B | 53 B | 2.96 ms | 04:55:57.971 → 04:55:57.972 | ✅ |
| 22 | `LIST_THEATERS` | OK | 45 B | 424 B | 1.67 ms | 04:55:58.003 → 04:55:58.003 | ✅ |
| 23 | `BROWSE_MOVIES` | OK | 45 B | 1003 B | 1.71 ms | 04:55:58.043 → 04:55:58.043 | ✅ |
| 24 | `LOGOUT` | OK | 38 B | 34 B | 1.52 ms | 04:56:10.998 → 04:56:10.998 | ✅ |
| 25 | `LOGIN` | OK | 78 B | 60 B | 64.47 ms | 04:56:11.378 → 04:56:11.441 | ✅ |
| 26 | `CREATE_USER` | OK | 107 B | 45 B | 74.13 ms | 04:56:12.539 → 04:56:12.612 | ✅ |
| 27 | `SET_ROLE` | NOT_FOUND | 72 B | 84 B | 1.3 ms | 04:56:13.078 → 04:56:13.078 | ✅ |
| 28 | `SET_ROLE` | PERMISSION_DENIED | 70 B | 116 B | 1.33 ms | 04:56:13.444 → 04:56:13.444 | ✅ |

Nhận xét về số liệu:
- Các thao tác đọc và ghi mất khoảng 1–3 ms, kể cả khi mỗi request phải đọc lại 6 tệp JSON.
- `LOGIN` và `CREATE_USER` mất khoảng 62–74 ms, chủ yếu là thời gian băm PBKDF2.
- Frame lớn nhất là `BROWSE_MOVIES` với 6 suất, 1003 B, vẫn dưới giới hạn 4096 B.

## Phát hiện và việc còn lại

Không có kết quả nào lệch với tài liệu.

Các lỗi hiển thị phát hiện ở lượt chạy trước (bản SQLite) đều đã được sửa trong [web/static/app.js](../../web/static/app.js), và lượt chạy này xác nhận lại:
- Nhãn trên khối suất bị khóa gọn thành `locked`, câu đầy đủ nằm trong tooltip (ảnh W-9).
- Thông báo mới luôn hiện trong khung nhìn, kể cả khi trang đang cuộn xuống (ảnh W-9).
- Bấm UPDATE khi chưa đổi gì chỉ hiện `NO CHANGE`, không gửi frame nào.

Khác biệt so với lượt chạy trên bản SQLite:
- Bộ test tự động mất khoảng 24–25 s, so với 27–28 s ở lượt chạy trên bản SQLite.
- Ở cảnh 5, hai lệnh đặt ghế cách nhau khoảng 62 ms thay vì 3 ms, do mọi request, kể cả `LOGIN`, chạy lần lượt dưới cùng một khóa.
- Ở cảnh 8, dữ liệu được đọc từ `data/*.json` thay vì truy vấn SQLite.
- Lệnh `--init-admin` in thêm các dòng `INIT_ADMIN status=...` trước câu `An admin account is configured.`

Hai dòng chữ trên giao diện web đã được sửa trước lượt chụp này để khớp với bản lưu JSON:
- Khung Publish: `one transaction · all or nothing` thành `one request · all or nothing` (ảnh W-10).
- Màn Accounts: `Roles are re-read from the database…` thành `Roles are re-read from users.json…` (ảnh W-11, W-12).

Các điểm còn lại:
- **Hành vi hiện có của CLI:** lệnh `book` gõ khi chưa chạy `seats` sẽ gửi `BOOK_TICKETS` không kèm `expected_showing`, và server vẫn chấp nhận (xem ảnh trace CLI của buyer_b). Đây là hành vi có từ trước, đúng với việc trường này là tùy chọn. Nhưng nên nói rõ khi trình bày cảnh 6, vì bảo vệ chống đặt nhầm suất đã đổi chỉ có tác dụng khi client gửi trường này.
- **Trình bày:** client CLI và terminal server in mật khẩu dạng chữ thường trong trace, như DEMO.md đã cảnh báo. File [logs/web_frames.json](logs/web_frames.json) và các ảnh terminal cũng chứa mật khẩu demo.
- **Phần chưa chạy:** demo trên hai máy vẫn chưa được thử, giống ghi chú trong DEMO.md.

## File trong thư mục này

| File | Nội dung |
| --- | --- |
| `logs/at01_make_test.txt`, `logs/at02_sanitizer.txt` | Toàn bộ output của hai lượt test tự động |
| `logs/cli/transcript.txt` | Toàn bộ màn hình của mọi terminal theo từng lệnh, đã nhóm theo cảnh |
| `logs/cli/server.txt` | Toàn bộ output terminal server, gồm cả phần web ở cuối |
| `logs/cli/steps.json`, `logs/cli/checks.json` | Dữ liệu gốc của lượt chạy và kết quả đối chiếu từng mục |
| `logs/web_frames.json`, `logs/web_check.json` | Frame web xuất từ Inspector và kết quả so với trace server |
| `logs/web_race_cli.txt` | Màn hình client CLI trong ca tranh ghế với web |
| `img/cli_*.png`, `img/server_*.png` | Ảnh terminal dựng từ output thật |
| `img/web_*.png` | Ảnh chụp giao diện web |
