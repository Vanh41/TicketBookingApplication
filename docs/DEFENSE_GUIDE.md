# Hướng dẫn chạy demo và bảo vệ IT4062

Bản này đối chiếu mã nguồn trên nhánh `trace-and-docs-sync` tại `d6f1470` cùng các sửa đổi có trong thư mục làm việc ngày **22/12/2026**. Phiên bản này có **19 action**, dùng **TCP IPv4, JSON Lines UTF-8, một worker thread mỗi kết nối và lưu dữ liệu trong tệp JSON**. Admin tạo rạp và phòng cho danh mục mới.

[Trang môn học của giảng viên](https://users.soict.hust.edu.vn/linhtd/courses/NetworkProg/) mô tả bài bảo vệ gồm giới thiệu ngắn về ứng dụng và thiết kế, demo, cùng báo cáo nêu thiết kế và đánh giá. Bảng điểm bên dưới theo bản rubric 11 mục mà nhóm ghi trong [TEST_CASES.md](../tests/TEST_CASES.md#đối-chiếu-rubric). Đề gốc riêng của lớp chưa có trong các tài liệu đã đối chiếu. Điểm trong bảng là trọng số, còn kết quả chạy là bằng chứng kỹ thuật.

## Đối chiếu 11 mục

| Mục trong rubric | Điểm | Bằng chứng trong demo | Ca tự động liên quan |
| --- | ---: | --- | --- |
| Kết nối socket client/server | 2 | Client báo kết nối, Guest gửi lệnh nhận phản hồi. Hai Buyer mở hai kết nối riêng. | 01–05, 38, 43, 59–60, 67, 69 |
| Log tin nhận và tin gửi | 1 | Một cặp `RECV` và `SEND` của `BOOK_TICKETS` có cùng `fd` và `id`. Log đăng nhập che mật khẩu. | 01, 06, 58, 68 |
| Tạo tài khoản Buyer | 1 | `register buyer_a` tạo tài khoản. Đăng ký lại từ Guest trả `USERNAME_TAKEN`. | 07, 12–13, 38, 41 |
| Đăng nhập | 1 | Sai mật khẩu trả `INVALID_CREDENTIALS`. Đúng mật khẩu trả người dùng và role. | 08, 37–39, 41, 66 |
| Tìm phim theo tên | 2 | `search "đẠI dƯƠNG"` trả `Đại Dương`. Từ khóa không khớp cho danh sách rỗng. | 17, 20, 38 |
| Lọc phim theo loại, địa điểm, giờ | 2 | Thể loại `Phiêu lưu`, địa điểm `Da Nang`, ngày và giờ `19:30` chỉ khớp suất #2. | 18–21, 38 |
| Xem sơ đồ và đặt một hoặc nhiều ghế | 3 | A đặt A1+A2. B đặt B1+A2 bị từ chối, B1 còn trống và đặt riêng được. | 29–37, 42, 44, 49–52, 62–65 |
| Thêm phim với tên, mô tả, thời lượng | 2 | Manager tạo phim tiếng Việt dài 120 phút. Script đối chiếu cả ba trường trong `movies.json`. | 15–16, 38, 48 |
| Công bố suất theo phòng và khung giờ | 2 | Một yêu cầu tạo hai suất ở hai phòng. Cùng phòng chồng giờ trả `SHOWING_CONFLICT`. Một slot lỗi làm cả lô thất bại. | 22–25, 28, 38, 57, 62 |
| Sửa suất chiếu | 2 | Đổi suất #2 sang 19:30 trước khi có vé. Thử lại sau đặt vé nhận `SHOWING_HAS_BOOKINGS`. | 26–27, 34–35, 38, 42 |
| Admin tạo tài khoản và quản lý quyền | 2 | Admin tạo tài khoản Buyer rồi cấp quyền Manager. Lần thử hạ quyền Admin cuối bị từ chối. | 09–14, 38, 45–46 |
| **Tổng trọng số** | **20** | **Có kịch bản và ca tự động cho cả 11 mục** | |

`LIST_CINEMAS`, `ADD_CINEMA`, `ADD_THEATER` hỗ trợ chuẩn bị danh mục cho luồng trên. `LIST_BOOKINGS` và `CANCEL_BOOKING` là phần làm thêm ngoài đề: Buyer xem lại và hủy vé của mình, xem cảnh 9 trong [DEMO.md](DEMO.md). Giao diện web là cách trình diễn thêm. Nếu dùng web, browser đi qua WebSocket tới Python bridge, bridge chuyển JSON Lines qua TCP đến cùng server C. [Chạy web và Network Inspector](../web/README.md).

## Chạy trước buổi bảo vệ

Trên WSL Ubuntu, vào thư mục dự án và chạy các lệnh sau. Máy mới cần `build-essential`, `pkg-config`, `libjson-c-dev` và Python 3.

```bash
cd /mnt/d/codein/netwking/TicketBookingApplication
qa_dir="$(mktemp -d /tmp/it4062-qa.XXXXXX)"
make test BIN_DIR="$qa_dir/bin" CFLAGS="-O2 -Wall -Wextra -Werror"
python3 scripts/defense_demo.py
```

`make test` khởi động client/server thật qua localhost và dùng dữ liệu tạm cho từng ca. Script demo tạo một thư mục tạm riêng, tự build và chọn cổng còn trống. Nó kiểm tra đầu ra của CLI, tệp JSON, log và hành vi sau khi restart. Script dùng stdin nên có lệnh `login` riêng sau `register`. Trong CLI tương tác, đăng ký thành công sẽ tự gửi thêm `LOGIN`. Script dùng tài khoản mẫu và tắt raw trace ở cả client lẫn server.

Các dòng kết quả cần thấy theo thứ tự:

```text
Ran 69 tests in ...s
OK
```

```text
[Admin and roles]
Logged in as ADMIN (user #1).
User #2 now has the MANAGER role.
[Manager and schedule]
Created movie #1.
Created showings #1 #2.
SHOWING_CONFLICT:
Showing #2 updated to theater #2 at 2030-01-15 19:30.
[Buyer A searches and books]
#1 Đại Dương | Phiêu lưu | 120 min
#2 Đại Dương | Phiêu lưu | Cinema Da Nang / Room 2 | Da Nang | 2030-01-15 19:30
Booking #1 confirmed.
[Buyer B tests all-or-nothing]
SEAT_UNAVAILABLE: Seat A2 is already booked.
Booking #2 confirmed.
[Manager cannot move a booked showing]
SHOWING_HAS_BOOKINGS:
Verified JSON: 1 movie, 2 showings, 2 bookings, seats A1 A2 B1
Verified log: BOOK_TICKETS request and response use the same fd and id
[Buyer reconnects after server restart]
NOT_LOGGED_IN:
Logged in as BUYER (user #3).
XX  XX  A3
XX  B2  B3
PASS: IT4062 defense demo
```

Đây là trích đoạn từ lượt chạy đã kiểm tra. Cổng, thời gian và số `fd` thay đổi giữa các lần. Script ngắn tạo **hai phòng**. Kịch bản dài trong `docs/DEMO.md` tạo **bốn phòng** và có bộ ID khác.

## Kịch bản chiếu trực tiếp trong 5–7 phút

Có thể chạy script demo ngay khi mở phần minh họa. Nếu gõ trực tiếp, mở ba terminal gồm server, client vận hành và client Buyer thứ hai. Chạy server trên dữ liệu mới để các ID khớp các bước bên dưới.

```bash
cd /mnt/d/codein/netwking/TicketBookingApplication
make
project_root="$PWD"
demo_dir="$(mktemp -d /tmp/it4062-live.XXXXXX)"
printf 'Demo data: %s\n' "$demo_dir"
cd "$demo_dir"
TICKET_TRACE=0 "$project_root/bin/server" --init-admin admin
TICKET_TRACE=0 "$project_root/bin/server" 43636
```

Nhập mật khẩu mẫu `AdminDemo123` cho Admin. Terminal client chạy `TICKET_TRACE=0 ./bin/client 127.0.0.1 43636` từ thư mục dự án. Các lệnh hỏi mật khẩu dùng `ManagerDemo123`, `BuyerADemo123`, `BuyerBDemo123` tương ứng. Trong môi trường chiếu trực tiếp, chỉ dùng tài khoản mẫu.

**Cảnh 1 · Admin tạo danh mục và cấp quyền**

```text
browse
login admin
create-user manager BUYER
set-role 2 MANAGER
add-cinema "Cinema Hanoi" "Hanoi"
add-cinema "Cinema Da Nang" "Da Nang"
add-theater 1 "Room 1" 6 10
add-theater 2 "Room 2" 4 8
logout
```

Kết quả cần chỉ cho thầy xem là `NOT_LOGGED_IN` trước khi đăng nhập, `Created user #2.` và `User #2 now has the MANAGER role.` sau khi cấp quyền. Hai phòng mới mang ID #1 và #2.

> “A new TCP connection starts as Guest. The server checks the current account role before it executes a protected action.”

**Cảnh 2 · Manager thêm phim, xếp lịch và sửa giờ**

```text
login manager
add-movie "Đại Dương" "Phiêu lưu" 120 "Một chuyến đi biển."
add-showing 1 1 "2030-01-15 18:00" 2 "2030-01-15 19:00"
add-showing 1 1 "2030-01-15 19:00"
update-showing 2 starts_at="2030-01-15 19:30"
logout
```

Kết quả gồm `Created movie #1.`, `Created showings #1 #2.`, `SHOWING_CONFLICT` và `Showing #2 updated to theater #2 at 2030-01-15 19:30.` Suất #1 kết thúc lúc 20:00 vì phim dài 120 phút, nên thêm suất 19:00 tại phòng #1 bị từ chối.

> “The server checks time intervals in the same theater. A batch of showings is saved only after every slot passes validation.”

**Cảnh 3 · Buyer tìm, lọc, xem sơ đồ và đặt hai ghế**

```text
register buyer_a
search "đẠI dƯƠNG"
browse genre="Phiêu lưu" location="Da Nang" date=2030-01-15 time=19:30
seats 2
book 2 A1 A2
seats 2
```

Terminal tương tác đăng nhập Buyer A sau khi đăng ký. Search trả phim #1, Browse trả suất #2, sơ đồ phòng #2 có 4 hàng và 8 cột. Sau `Booking #1 confirmed.`, A1 và A2 hiện `XX`.

> “GET_SEATS shows current availability. BOOK_TICKETS checks the selected seats again and saves the whole booking before returning its ID.”

**Cảnh 4 · Buyer thứ hai thử lượt đặt gồm ghế trống và ghế đã đặt**

Ở client thứ hai:

```text
register buyer_b
book 2 B1 A2
seats 2
book 2 B1
```

Lệnh đầu nhận `SEAT_UNAVAILABLE: Seat A2 is already booked.`; B1 vẫn hiện trống. Đặt lại B1 nhận `Booking #2 confirmed.` Quay lại client vận hành, đăng xuất Buyer A và đăng nhập Manager rồi thử:

```text
update-showing 2 starts_at="2030-01-15 20:00"
```

Server từ chối với `SHOWING_HAS_BOOKINGS`.

> “Buyer B requested B1 and A2 together. Since A2 was taken, the server saved neither seat from that request. B1 was still available for a new booking.”

**Cảnh 5 · Chỉ ra bằng chứng mạng và dữ liệu**

Ở terminal quan sát, thay đường dẫn bằng thư mục server đã in:

```bash
demo_dir=/tmp/it4062-live.XXXXXX
grep 'action=BOOK_TICKETS' "$demo_dir/data/server.log"
python3 -m json.tool "$demo_dir/data/bookings.json"
```

Chỉ ra một cặp log có cùng `fd` và `id`. Tệp `bookings.json` có hai lượt ở suất #2, lượt A chứa `["A1","A2"]` và lượt B chứa `["B1"]`. Nếu còn thời gian, restart server trong đúng thư mục rồi mở client mới. Client bắt đầu ở Guest, đăng nhập lại thấy A1, A2, B1 vẫn là `XX`.

> “Both the client and server use the same JSON Lines protocol. One message ends at LF. The request ID correlates the response with the request on that connection.”

## Các ca dành cho phản biện

Chạy từ thư mục repo. Mỗi ca tự có server, cổng và dữ liệu thử.

```bash
make
python3 tests/ticket_booking_test.py \
  NetworkTests.test_02_tcp_split_and_pipelined_requests \
  ScheduleTests.test_25_batch_rolls_back_after_internal_conflict_or_missing_room \
  BookingTests.test_33_concurrent_overlapping_and_disjoint_bookings \
  BookingTests.test_35_concurrent_update_and_booking_use_same_showing_state \
  BookingTests.test_36_storage_failure_preserves_file_and_allows_retry \
  BookingTests.test_37_persists_users_catalog_schedule_and_booking_after_restart \
  NetworkTests.test_48_utf8_split_at_frame_byte_limit \
  NetworkTests.test_60_read_timeouts_close_idle_and_incomplete_requests
```

Kết quả mong đợi là `Ran 8 tests` và `OK`. Chạy bằng tài khoản WSL thông thường để ca lỗi quyền ghi tệp được thực thi.

| Nếu thầy hỏi | Ca và kết quả mong đợi |
| --- | --- |
| `send()` và `recv()` có tương ứng từng thông điệp không? | **02** chia một dòng qua nhiều lần gửi rồi gộp các dòng sau. Worker đợi LF, xử lý đúng thứ tự và kết nối khác vẫn được phục vụ. |
| Lô tạo suất có một phòng không tồn tại thì sao? | **25** trả `NOT_FOUND` và danh sách suất giữ nguyên. |
| Hai Buyer thực sự gửi cùng lúc thì sao? | **33** dùng barrier đồng bộ hai client. Một bên nhận `OK`, bên kia `SEAT_UNAVAILABLE`. Ghế riêng của bên thua vẫn trống. |
| Buyer đặt đồng thời với Manager đổi lịch? | **35** có hai kết quả hợp lệ. Nếu lượt đặt lưu trước, Manager nhận `SHOWING_HAS_BOOKINGS`. Nếu lịch đổi trước, request có snapshot cũ nhận `SHOWING_CHANGED`. |
| Ghi file thất bại có mất lượt đặt dở không? | **36** tạo lỗi ghi trong thư mục thử. Server trả `INTERNAL_ERROR` và lượt đặt không xuất hiện trong tệp. Khi ghi được trở lại, khách đặt thành công. |
| Restart có mất dữ liệu hay phiên không? | **37** kiểm tra dữ liệu còn và kết nối mới cần đăng nhập. |
| Giới hạn 4096 tính ký tự hay byte? | **48** thử frame 4096 byte gồm LF với tiếng Việt và emoji, chia giữa byte của chữ Đ. Frame 4097 byte nhận `MESSAGE_TOO_LARGE`, request sau vẫn chạy. |
| Nếu client gửi dở hoặc để phiên rảnh? | **60** dùng timeout ngắn trong môi trường thử. Server ghi `TIMEOUT` và đóng socket. Client đang hoạt động vẫn nhận phản hồi. |
| Có dò mật khẩu liên tục được không? | **66** nhập sai 5 lần rồi thử mật khẩu đúng, nhận `TOO_MANY_ATTEMPTS`. Tài khoản khác vẫn đăng nhập được. |
| Client thứ 101 thấy gì? | **67** mở đủ 100 kết nối. Kết nối tiếp theo nhận `SERVER_BUSY`, log ghi `REFUSED`. Khi có chỗ trống, server nhận client mới. |
| Client gửi mà không bao giờ đọc phản hồi? | **69** làm đầy bộ đệm gửi. Server ngắt client đó sau thời hạn và ghi `SEND_FAILED`, client khác không bị ảnh hưởng. |
| Đặt vé suất đã chiếu? | **65** nhận `SHOWING_STARTED` khi đặt hoặc hủy, `INVALID_REQUEST` khi xếp lịch trong quá khứ. |

## Câu trả lời ngắn và nội dung báo cáo

- **Vì sao chọn TCP?** TCP cho dòng byte theo thứ tự và socket kết nối làm nơi gắn session. Nhóm tự quy định ranh giới message bằng LF, tích lũy byte tới khi có một dòng hoàn chỉnh. [Mã framing](../src/common/ticket_protocol.c).
- **Tại sao hai thread không cấp cùng một ghế?** Mỗi kết nối có worker riêng. Vùng đọc, kiểm tra và ghi dùng mutex cùng khóa file `.tickets.lock`. Lượt sau đọc dữ liệu đã được lượt trước lưu. [Vùng khóa và ghi tệp](../src/server/ticket_store.c).
- **Tại sao nói all-or-nothing?** Server kiểm tra hết ghế rồi mới nối một booking chứa cả mảng ghế. Lượt thành công được lưu bằng tệp tạm, `fsync` tệp và `rename`. Nếu kiểm tra hay lưu thất bại, server trả lỗi. Tính nguyên tử được kiểm chứng trong phạm vi một lượt ghi và các ca hiện có. [Đặt vé](../src/server/ticket_booking.c) · [Lưu tệp](../src/server/ticket_store.c).
- **Mất phản hồi sau khi gửi đủ request thì sao?** Booking có thể đã được lưu. ID dùng đối chiếu response và log. Buyer đăng nhập lại và gõ `bookings` để biết lượt đặt đã lưu hay chưa. Ca 50 cho thấy gửi lại có thể nhận `SEAT_UNAVAILABLE`. [Tình huống còn mở](RELIABILITY.md#các-trường-hợp-còn-mở).
- **Truyền và lưu mật khẩu thế nào?** Phiên bản demo truyền JSON trực tiếp qua TCP, lưu mật khẩu nguyên văn trong `users.json` và che trong `server.log`. Raw trace có thể hiện mật khẩu. Để trình bày message, ưu tiên `BOOK_TICKETS` hoặc dùng tài khoản mẫu, bật trace theo nhu cầu. [Giao thức](PROTOCOL.md) · [Mã in frame](../src/common/ticket_protocol.c).
- **Có dò được tên tài khoản không?** `LOGIN` trả cùng một lỗi cho sai tên và sai mật khẩu. `REGISTER` vẫn cho biết tên đã có qua `USERNAME_TAKEN`, giống nhiều hệ thống thật. Việc dò mật khẩu bị chậm lại vì sau 5 lần sai phải chờ 30 giây.
- **Web có thay server TCP không?** Web dùng bridge để chuyển WebSocket sang kết nối TCP riêng cho mỗi tab. Quyền, xếp lịch và đặt vé vẫn do server C kiểm tra. [Web UI](../web/README.md).

Bố cục báo cáo đề xuất gồm yêu cầu và ma trận đối chiếu, kiến trúc Client–Server, hợp đồng JSON Lines, state machine, cách bảo vệ dữ liệu khi nhiều client đặt vé, kết quả kiểm thử và giới hạn. Dùng một ví dụ `BOOK_TICKETS` xuyên suốt từ request, vùng xử lý ghế, log đến `booking_id`. Tài liệu tham chiếu cho phần kỹ thuật là [kiến trúc](ARCHITECTURE.md), [giao thức](PROTOCOL.md) và [xử lý đồng thời](RELIABILITY.md).

## Kết quả chuẩn bị và điểm cần thống nhất trên slide

| Kiểm tra ngày 22/12/2026 | Quan sát trên WSL Ubuntu, TCP localhost |
| --- | --- |
| Build sạch với `-Werror` | **69/69**, 10,204 giây cho bộ test |
| Build ASan/UBSan, tắt LeakSanitizer | **69/69**, 13,736 giây cho bộ test |
| Script demo trên dữ liệu mới | **PASS**. CLI, log, tệp JSON và kết quả restart khớp kỳ vọng. |

- **Dùng bản Implementation Progress v2** cho số liệu hiện tại, nhất là slide 35–36. Bản Design Review có mô hình lưu trữ và tài khoản cũ, gồm `password_hash`. Khi bảo vệ, mô tả tệp JSON cùng khóa và ghi thay tệp.
- Báo cáo demo lưu ảnh và log các lượt chạy trước, có kết quả **60/60** và bộ dữ liệu khác. Khi trích bằng chứng, ghi phiên bản và ngày chạy. Số đo ở bảng trên áp dụng cho lượt chạy mới, còn kết quả các ảnh cũ thuộc lần ghi tương ứng. [Báo cáo và ảnh trước đó](demo-report/REPORT.md).
- Nêu rõ giới hạn kiểm chứng. Bản chạy này dùng TCP localhost trong WSL. Kịch bản hai máy và Web UI có hướng dẫn riêng. Giữ ghế có thời hạn, thanh toán, TLS và băm mật khẩu nằm ngoài phiên bản hiện tại. [Demo chi tiết](DEMO.md) · [Script thuyết trình đầy đủ theo 37 slide](PRESENTATION_SCRIPT.md).
