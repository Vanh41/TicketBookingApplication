# Kịch bản kiểm thử theo demo

Tài liệu này dùng để kiểm thử thủ công trước buổi thuyết trình và ghi lại kết quả cho slide. Mỗi ca ứng với một cảnh trong [kịch bản demo](../docs/DEMO.md), một mục chấm và các ca tự động liên quan trong [TEST_CASES.md](TEST_CASES.md). Chạy các cảnh đúng thứ tự, vì ID phụ thuộc vào thứ tự lệnh.

Cách ghi kết quả: điền `Đạt` hoặc `Không đạt` vào cột cuối. Nếu không đạt, ghi lại kết quả thực tế. Lưu màn hình các client bằng `script` như hướng dẫn trong phần chuẩn bị của kịch bản demo. Ảnh chụp terminal server dùng được trực tiếp cho slide.

## Thông tin lần chạy

| Mục | Giá trị |
| --- | --- |
| Ngày chạy | |
| Người chạy | |
| Commit (`git log -1 --format=%h`) | |
| Máy và hệ điều hành | |
| Thư mục dữ liệu demo | |

## Bước 0. Kiểm thử tự động

Chạy trước khi kiểm thử thủ công. Nếu ca tự động hỏng thì sửa trước, không demo trên bản build lỗi.

| Mã | Thao tác | Kết quả mong đợi | Kết quả |
| --- | --- | --- | --- |
| AT-01 | `make test` | `Ran 69 tests`, `OK`, khoảng 10 giây. | |
| AT-02 | Lệnh sanitizer bên dưới (tùy chọn). Binary build vào `/tmp/ticket-asan`, không ghi đè `bin/` dùng cho demo. | `Ran 69 tests`, `OK`, không có báo cáo của AddressSanitizer hay UndefinedBehaviorSanitizer. | |

```bash
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 make test BIN_DIR=/tmp/ticket-asan \
  CFLAGS="-O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -fno-pie -no-pie"
```

## Kết nối socket client/server (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-01 | Chuẩn bị | Khởi động server, mở ba client. | Server in `Ticket server listening on TCP port 43636`. Mỗi client hiện menu Guest (`Movie tickets | Guest`). Server in một dòng `CONNECT fd=N peer=127.0.0.1` cho mỗi client, mỗi client một `fd` khác nhau. | 01 | |
| MT-02 | 7 | Gửi ba frame trong một lần bằng `nc`. | Ba phản hồi theo đúng thứ tự: `NOT_LOGGED_IN` với `id` 1, `INVALID_REQUEST` với `id: null`, `UNKNOWN_ACTION` với `id` 2. Frame lỗi không làm đóng kết nối. | 02, 04 | |
| MT-03 | 7 | Gửi một frame thành hai mảnh cách nhau 2 giây. | Phản hồi `id` 7 chỉ đến sau mảnh thứ hai. Server in một dòng `RECV` duy nhất chứa frame đầy đủ. | 02 | |
| MT-04 | 7 | Gửi frame dở không có LF. | `cat` kết thúc sau khoảng 10 giây và không nhận được byte nào. Server in `TIMEOUT fd=N incomplete request` rồi `DISCONNECT fd=N`. | 60 | |
| MT-05 | 5 | Hai client đặt ghế cùng lúc. | Server in hai dòng `RECV` chứa `BOOK_TICKETS` từ hai `fd` khác nhau, cách nhau vài mili giây. Mỗi client nhận đúng phản hồi của mình. | 33, 51 | |
| MT-06 | 11 (tùy chọn) | Chạy ca 59 và 60. | `OK`. Server tiếp tục nhận kết nối sau khi `accept()` lỗi vì hết file descriptor. | 59, 60 | |

## Log tin nhận và tin gửi (1 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-07 | 1 | Quan sát terminal server khi Admin gõ lệnh. | Mỗi lệnh có một cặp `RECV fd=N \| {...}` và `SEND fd=N \| {...}` cùng `id`. Client cũng in dòng `SEND` và `RECV` của chính nó. | 58 | |
| MT-08 | 8 | `grep` các dòng `LOGIN` và các mã lỗi trong `data/server.log`. | Các dòng `LOGIN` hiện `"password":"<redacted>"`. Log có `SEAT_UNAVAILABLE`, `SHOWING_CHANGED` và `TIMEOUT`, kèm thời gian và `fd`. | 06 | |

## Tạo tài khoản Buyer (1 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-09 | 3 | `browse` khi chưa đăng nhập. | `NOT_LOGGED_IN: Log in to use this action.` | 08, 45 | |
| MT-10 | 3 | `register buyer_a BuyerA1234`, `logout`, rồi đăng ký lại cùng tên. | Lần đầu `Created user #4.`, rồi client tự đăng nhập: `Logged in as BUYER (user #4).` và `Account created successfully.` Lần hai `USERNAME_TAKEN: That username already exists.` | 07, 13, 41 | |
| MT-11 | 8 | Xem tên trường của `data/users.json` bằng Python. | Bốn tài khoản, mỗi tài khoản có `id`, `password`, `role`, `username`. Mật khẩu được lưu nguyên văn, không băm. | 12 | |

## Đăng nhập (1 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-12 | 3 | `login buyer_a` trước khi đăng ký, và sau khi đăng ký nhưng sai mật khẩu. | Cả hai lần đều `INVALID_CREDENTIALS: Invalid username or password.`, cùng một thông báo. | 08 | |
| MT-13 | 1, 2, 3 | Đăng nhập Admin, Manager, Buyer bằng mật khẩu đúng. | `Logged in as ADMIN (user #1).`, `Logged in as MANAGER (user #2).`, `Logged in as BUYER (user #4).` | 08, 39 | |
| MT-14 | 8 | Khởi động lại server, chạy client mới và đăng nhập lại. | Client cũ báo mất kết nối ở lệnh tiếp theo. Client mới đăng nhập được với tài khoản đã tạo trước đó. | 37 | |
| MT-45 | 10 (tùy chọn) | Đăng nhập sai sáu lần liên tiếp với một username không có thật. | Năm lần `INVALID_CREDENTIALS`, lần thứ sáu `TOO_MANY_ATTEMPTS`. | 66 | |

## Tìm phim theo tên (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-15 | 3 | `search "đẠI dƯƠNG"` | `#1 Đại Dương \| Phiêu lưu \| 120 min`, dù chữ hoa thường trộn lẫn. | 17 | |
| MT-16 | 3 | `search "khong co phim nay"` | `No movies found.` | 17 | |

## Lọc phim theo loại, địa điểm và giờ chiếu (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-17 | 3 | `browse location="Hanoi"` | Suất #1, #3, #4. Không có suất ở Đà Nẵng. | 18 | |
| MT-18 | 3 | `browse time=19:30` | Suất #2 và #4. | 19 | |
| MT-19 | 3 | Kết hợp bốn bộ lọc thể loại, địa điểm, ngày, giờ. | Chỉ suất #2. | 18, 19 | |

## Xem sơ đồ và đặt một hoặc nhiều ghế (3 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-20 | 3 | `seats 2`, `book 2 A1 A2`, `seats 2` | Sơ đồ 4×8, phòng #4, 19:30. `Booking #1 confirmed.` Lần xem sau A1, A2 hiện `XX`. | 29, 31 | |
| MT-21 | 3 | `book 2 A2 A1`, `book 2 A1 A1`, `book 2 E1` | `SEAT_UNAVAILABLE: Seat A2 is already booked.`, `INVALID_REQUEST: Select each seat only once.`, `INVALID_REQUEST: At least one seat is outside the theater layout.` | 30, 32 | |
| MT-22 | 4 | Buyer B `book 2 B1 A2`, `seats 2`, `book 2 B1` | Lượt đầu `SEAT_UNAVAILABLE`, B1 vẫn trống. Lượt sau `Booking #2 confirmed.` | 32 | |
| MT-23 | 5 | Hai client đặt B1 B2 và B3 B2 của suất #1 cùng lúc, rồi `seats 1`. | Một dòng `Booking #3 confirmed.` và một dòng `SEAT_UNAVAILABLE: Seat ... is already booked.` Hàng B có đúng hai ghế `XX` của bên thắng. Bên thắng có thể khác nhau giữa các lần chạy. | 33, 51 | |
| MT-24 | 6 | `seats 3`, Manager dời suất #3 sang 20:30, `book 3 C1`, `seats 3`, `book 3 C1` | `SHOWING_CHANGED: The showing changed. Open the seat map again before booking.` Sau khi xem lại thấy 20:30, đặt lại được `Booking #4 confirmed.` | 34, 35, 42 | |
| MT-25 | 8 | Xem `data/bookings.json` và sơ đồ suất #2 sau khi khởi động lại server. | Suất #1 có hai ghế của booking #3, suất #2 có A1, A2 của booking #1 và B1 của booking #2, suất #3 có C1 của booking #4. Sau khi khởi động lại, `seats 2` vẫn hiện A1, A2, B1 là `XX`. | 37, 50 | |
| MT-42 | 9 | Buyer A chạy `bookings`, `cancel-booking 2`, `cancel-booking 4`, `bookings`, `seats 3`. | Chỉ thấy vé của mình. Hủy vé của Buyer B trả `NOT_FOUND`. `Booking #4 cancelled.`, lịch sử hiện `CANCELLED`, ghế C1 trống trở lại. | 63, 64 | |

## Thêm phim với tên, mô tả, thời lượng (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-26 | 2 | Hai lệnh `add-movie` với tên và mô tả tiếng Việt. | `Created movie #1.` và `Created movie #2.` | 15 | |
| MT-27 | 8 | Xem bảng `movies` bằng Python. | `1 Đại Dương 120 Chuyến đi biển.` và `2 Đêm Thành Phố 90 Một đêm trong thành phố.`, dấu tiếng Việt giữ nguyên. | 16, 48 | |
| MT-28 | 3 | Buyer gõ `add-movie`. | `PERMISSION_DENIED: Your role cannot use this action.` | 45 | |

## Công bố suất theo phòng và khung giờ (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-29 | 2 | `theaters` | Bốn phòng Admin đã tạo ở cảnh 1, tại Hà Nội và Đà Nẵng, kích thước 6x10, 5x8, 6x10, 4x8. | 21, 62 | |
| MT-30 | 2 | Công bố ba suất trong một lệnh, rồi thêm suất phim #2. | `Created showings #1 #2 #3.` và `Created showings #4.` Suất 18:00 và 20:00 cùng phòng #1 nối đúng biên 120 phút. | 22, 24 | |
| MT-31 | 2 | Thêm suất 19:59 ở phòng #1. | `SHOWING_CONFLICT: The theater already has an overlapping showing.` | 23, 24 | |
| MT-32 | 2 | Lô có một phòng không tồn tại, rồi `showings 1`. | `NOT_FOUND: Theater not found.` `showings 1` vẫn chỉ có ba suất, suất hợp lệ trong lô cũng không được tạo. | 25 | |
| MT-43 | 9 | Thêm suất năm 1999. | `INVALID_REQUEST: A showing must start in the future.` | 65 | |

## Sửa suất chiếu (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-33 | 2 | Chuyển suất #2 sang phòng #4 lúc 19:30, rồi `showings 1`. | `Showing #2 updated to theater #4 at 2030-01-15 19:30.` Danh sách hiện suất #2 ở Da Nang. | 26 | |
| MT-34 | 2 | Dời suất #3 về 19:30, trùng suất 18:00 cùng phòng. | `SHOWING_CONFLICT: The theater already has an overlapping showing.` | 26 | |
| MT-35 | 4 | Dời suất #2 khi đã có vé. | `SHOWING_HAS_BOOKINGS: A showing with bookings cannot be changed.` | 27 | |
| MT-36 | 6 | Dời suất #3 chưa có vé sang 20:30. | `Showing #3 updated to theater #1 at 2030-01-15 20:30.` | 26, 34 | |
| MT-44 | 9 | Dời suất #3 sau khi Buyer A đã hủy vé duy nhất. | `Showing #3 updated to theater #1 at 2030-01-15 20:00.` | 63 | |

## Admin tạo tài khoản và quản lý quyền (2 điểm)

| Mã | Cảnh | Thao tác | Kết quả mong đợi | Ca tự động | Kết quả |
| --- | --- | --- | --- | --- | --- |
| MT-37 | 1 | `create-user manager BUYER`, `set-role 2 MANAGER`, `create-user buyer_b BUYER` | `Created user #2.`, `User #2 now has the MANAGER role.`, `Created user #3.` | 10, 11 | |
| MT-38 | 2 | Manager đăng nhập sau khi được đổi quyền. | `Logged in as MANAGER (user #2).` và dùng được `theaters`, `add-movie`. | 10 | |
| MT-39 | 1 | `set-role 999 BUYER` | `NOT_FOUND: User not found.` | 11 | |
| MT-40 | 1 | `set-role 1 BUYER` khi chỉ có một Admin. | `PERMISSION_DENIED: At least one admin account must remain.` | 14 | |
| MT-41 | 1 | Hai lệnh `add-cinema`, bốn lệnh `add-theater`, rồi `theaters`. | `Created cinema #1.`, `#2.`, `Created theater #1.` đến `#4.`, danh sách có bốn phòng. | 61, 62 | |

## Tổng kết

| Mục chấm | Điểm | Các ca | Số ca đạt |
| --- | ---: | --- | --- |
| Kết nối socket client/server | 2 | MT-01 – MT-06 | /6 |
| Log tin nhận và tin gửi | 1 | MT-07, MT-08 | /2 |
| Tạo tài khoản Buyer | 1 | MT-09 – MT-11 | /3 |
| Đăng nhập | 1 | MT-12 – MT-14, MT-45 | /4 |
| Tìm phim theo tên | 2 | MT-15, MT-16 | /2 |
| Lọc phim | 2 | MT-17 – MT-19 | /3 |
| Sơ đồ và đặt ghế | 3 | MT-20 – MT-25, MT-42 | /7 |
| Thêm phim | 2 | MT-26 – MT-28 | /3 |
| Công bố suất | 2 | MT-29 – MT-32, MT-43 | /5 |
| Sửa suất | 2 | MT-33 – MT-36, MT-44 | /5 |
| Admin và quyền | 2 | MT-37 – MT-41 | /5 |

## Lần chạy tham chiếu

Ngày 2026-12-22 (lần ghi cuối cùng, theo `docs/demo-report/logs/cli/server.txt`), trên nhánh `trace-and-docs-sync` sau khi merge `origin/main` (`7c7bde0`, thêm lịch sử và hủy vé) và thêm các kiểm tra chống lạm dụng, WSL Ubuntu. Toàn bộ kịch bản demo được chạy lại tự động bằng đúng các lệnh trong tài liệu. Mỗi client chạy trong một terminal giả (pty) cho cả đầu vào lẫn đầu ra, nên menu, việc xóa màn hình và tự đăng nhập sau khi đăng ký giống hệt lúc trình chiếu. Cả 45 ca thủ công cho kết quả như mong đợi, và 4 ca tự động ở cảnh 11 đạt. Bên thắng ở cảnh 5 có thể khác nhau giữa các lần chạy. Phần demo trên hai máy chưa được kiểm tra.
