# Hướng dẫn kiểm thử ứng dụng đặt vé xem phim IT4062

Rubric có 11 mục, tổng 20 điểm cho nhóm hai người. Theo cách tính của đề, nhóm đạt 20/20 thì tương ứng 10/10 mỗi người. Phần demo bên dưới đi qua cả 11 mục. Các tình huống biên có mã ca riêng để chạy lại và đối chiếu kết quả.

Kiến trúc và hành vi tham chiếu gồm CLI qua TCP, một luồng xử lý cho mỗi client, tệp JSON, JSON Lines UTF-8, ba vai trò và giao dịch đặt ghế. Luồng Buyer kết thúc bằng mã đặt chỗ, theo phạm vi ghi trong thiết kế. [Slide thiết kế và speaker notes](../IT4062_Design_Review_HUST_style.pptx)

## Đối chiếu bài giảng trong thư mục `slide`

| Bài giảng | Phần hiện thực trong đồ án | Ca kiểm chứng |
| --- | --- | --- |
| [Chapter 3, trang 7–10](<../slide/Chapter 3 IT4062.pptx>) và [Chapter 4, trang 4–18](<../slide/Chapter 4 IT4062.pptx>) | Client gọi `socket` và `connect`. Server gọi `socket`, `bind`, `listen` và `accept`. Hai phía dùng `send`, `recv` và `close` để trao đổi qua TCP. | 01, 02, 38, 43, 47 |
| [Chapter 6, trang 3–12](<../slide/Chapter 6 IT4062.pptx>) và [Lecture Notes, mục 3.4](<../slide/IT4062 Lecture Notes 2025-2026.pdf#page=70>) | Server tạo một `pthread` cho mỗi kết nối. Mutex bảo vệ thao tác ghi log và giữ cả bước đọc, kiểm tra và ghi dữ liệu khi hai luồng cùng đặt vé. | 06, 28, 33, 35 |
| [Chapter 7, trang 5–7 và 11–14](<../slide/Chapter 7 IT4062.pptx>) | Mỗi luồng đọc socket theo kiểu blocking. Khi một client chờ nhập lệnh, các kết nối khác vẫn có luồng xử lý riêng. Trước mỗi lần `recv()`, luồng chờ bằng `poll()` với thời hạn, theo cách dùng tham số timeout của `select()` trong bài giảng, để đóng phiên rảnh và frame gửi dở. | 01, 02, 33, 60 |
| [Lecture Notes, mục 4.3](<../slide/IT4062 Lecture Notes 2025-2026.pdf#page=112>) | Giao thức ứng dụng dạng text, có phiên theo kết nối và dùng mô hình request–response. Đồ án chọn JSON Lines với LF làm ranh giới thông điệp. Bộ đệm xử lý cả trường hợp một request đến qua nhiều lần `recv` và nhiều request đến cùng lúc. | 02–06, 08, 10 |

File `main.c` mở socket lắng nghe và tạo một luồng cho mỗi kết nối. Mỗi luồng giữ phiên của client và đọc từng dòng JSON. File `request_handler.c` kiểm tra thông điệp và quyền, gọi module nghiệp vụ rồi gửi phản hồi. Ca 02 minh họa client thứ hai vẫn nhận phản hồi trong lúc luồng của client đầu đang chờ phần còn lại của thông điệp. [Server main](../src/server/main.c) · [Request handler](../src/server/request_handler.c)

## Kiểm thử tự động

Xem [xử lý đồng thời và tình huống biên](../docs/RELIABILITY.md) để lần theo hàm C đứng sau mỗi ca, đọc log và phân biệt các hành vi đã được kiểm thử với các trường hợp còn mở.

Chạy từ thư mục dự án với Python 3, trình biên dịch C và các thư viện trong [README](../README.md).

```bash
make test
```

Bộ test chạy **69 ca** qua TCP IPv4 trên localhost. Mỗi ca có thư mục dữ liệu, log và cổng thử riêng. Các ca CLI chạy binary `client` thật. Các ca đồng thời đồng bộ thời điểm gửi yêu cầu và kiểm tra cả phản hồi lẫn tệp JSON. Kết quả mong đợi là `Ran 69 tests` và `OK`. Bộ test tắt phần in frame (`TICKET_TRACE=0`) để kiểm tra đầu ra bình thường; ca 58 và 68 bật lại và kiểm tra phần in này.

Có thể chạy riêng một ca bằng tên in ra khi chạy bộ test.

```bash
python3 tests/ticket_booking_test.py BookingTests.test_33_concurrent_overlapping_and_disjoint_bookings
```

## Kế hoạch kiểm thử

Phạm vi gồm 19 action hiện có, các thao tác CLI tương ứng, lưu trữ bằng tệp JSON và vòng đời kết nối. Giữ ghế có thời hạn, thanh toán, TLS và đo tải trên mạng thật nằm ngoài đợt này. Ca 50 ghi nhận hành vi hiện tại khi client đóng kết nối sau khi gửi đủ request mà chưa đọc response.

| Bước | Việc thực hiện | Tiêu chí đạt |
| --- | --- | --- |
| 1. Build sạch | Build client và server với `-Wall -Wextra -Werror` trong thư mục binary riêng. Dùng môi trường UTF-8, cơ sở dữ liệu và cổng riêng cho từng ca. | Build thành công và kết quả độc lập với binary cũ và dữ liệu demo. |
| 2. Mạng và log | Ca 01–06, 48, 58–60, 67–69. Kiểm tra phân mảnh TCP, nhiều frame liên tiếp, UTF-8 đúng và sai, ID, giới hạn byte, log hai chiều, hết file descriptor và thời hạn đọc. | Phản hồi đúng ID hoặc `null` theo tình huống. Server tiếp tục nhận frame hợp lệ sau lỗi và tiếp tục nhận kết nối sau khi `accept()` lỗi. Log che mật khẩu. |
| 3. Tài khoản và quyền | Ca 07–14, 45, 66. Thử 19 action với Guest, Buyer, Manager và Admin. Kiểm tra biên dữ liệu, chuyển trạng thái phiên và tác vụ tài khoản đồng thời. | Mọi vai trò nhận đúng quyền, trạng thái phiên, mã lỗi và kết quả lưu trữ. |
| 4. Danh mục và lịch | Ca 15–28. Kiểm tra thêm phim, lọc tiếng Việt, phân trang, lịch chồng qua nửa đêm, tạo nhiều suất và sửa suất. | Kết quả phân trang đầy đủ, đúng thứ tự. Lịch hợp lệ được lưu, batch lỗi không để lại suất tạo dở. |
| 5. Ghế, đồng thời và lưu trữ | Ca 29–37, 44, 49–52, 55, 57, 63–65. Kiểm tra hết ghế, tranh ghế, kết nối đóng, khởi động lại, lỗi ghi, tiến trình khác giữ khóa dữ liệu và giới hạn ID. | Phản hồi khớp dữ liệu trong các tệp JSON. Mỗi ghế có tối đa một lượt đặt trong suất. Lượt thất bại không để lại bản ghi dở. |
| 6. CLI và demo | Ca 38–43, 46–47, 53–54, 56. Dùng binary thật cho ba vai trò và peer thử cục bộ để kiểm tra payload phản hồi. Đổi tài khoản trên cùng socket. | CLI chỉ hiển thị thành công khi payload phù hợp với action. Tài khoản mới sử dụng sơ đồ ghế của phiên hiện tại. |
| 7. Kiểm tra bổ sung | Chạy cả suite với AddressSanitizer và UndefinedBehaviorSanitizer trên Linux. Lặp 5 vòng các ca đồng thời 13, 14, 28, 33, 35 và 51. | Hai bản build đạt 69/69. Sáu ca đồng thời đạt ở mỗi vòng kiểm tra lặp. |

Khi có lỗi, chạy riêng ca thất bại với dữ liệu sạch, đối chiếu response, log và các tệp JSON trong `data/`. Chạy lại toàn bộ suite sau khi sửa.

Để tái hiện hai cấu hình build trên Linux với GCC, chạy các lệnh sau từ thư mục dự án. LeakSanitizer được tắt vì bộ test chủ động dừng server bằng tín hiệu khi kết thúc từng ca.

```bash
qa_dir="$(mktemp -d)"
make test BIN_DIR="$qa_dir/bin" CFLAGS="-O2 -Wall -Wextra -Werror"
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
    make test BIN_DIR="$qa_dir/sanitized" \
    CFLAGS="-O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -fno-pie -no-pie"
```

### Kết quả chạy trên WSL Ubuntu

Lượt xác nhận ngày 22/12/2026 đạt 69/69 ca ở bản build thường và 69/69 ở bản ASan/UBSan. Xem [kết quả và script demo](../docs/DEFENSE_GUIDE.md#kết-quả-chuẩn-bị-và-điểm-cần-thống-nhất-trên-slide). Bảng bên dưới giữ số liệu lần chạy ngày 14/12/2026.

Môi trường thử dùng GCC 15.2.0, Python 3.14.4, json-c 0.18. json-c 0.18 từ chối byte UTF-8 thô ở chế độ strict, nên server chuyển UTF-8 trong chuỗi thành escape `\u` trước khi parse, cả với request lẫn với tệp dữ liệu. Client và server kết nối qua TCP IPv4 trên localhost. Đợt rà soát độc lập đã tái hiện lỗi xác nhận thành công với dữ liệu phản hồi thiếu, cache sơ đồ ghế giữa hai tài khoản và ID được cấp vượt phạm vi giao thức. Các ca 53, 54, 56 và 57 kiểm tra các bản sửa tương ứng.

| Lượt chạy | Kết quả |
| --- | --- |
| Build thường với `-Werror` | 60/60 ca đạt trong 28,137 giây (chạy lại ngày 2026-12-14 sau khi sửa vòng `accept()` và thêm thời hạn đọc). |
| Build với AddressSanitizer và UndefinedBehaviorSanitizer | 60/60 ca đạt trong 32,953 giây (chạy lại ngày 2026-12-14). |
| Sáu ca đồng thời, lặp 5 vòng trên mỗi bản build | 60/60 lượt đạt. |
| Ca 59 và 60 trên server trước bản sửa | Cả hai thất bại: server dừng sau khi `accept()` trả `EMFILE`, và kết nối gửi dở không bao giờ bị đóng. |

Ca 49 và 50 xác nhận kết quả khác nhau tùy server có nhận đủ frame hay chưa. Request thiếu LF bị bỏ. Khi client gửi đủ frame rồi đóng trước lúc đọc phản hồi, booking có thể đã tồn tại. Gửi lại cùng request ID trong ca này trả `SEAT_UNAVAILABLE`. Giao thức chưa có thao tác tra cứu mã đặt chỗ để Buyer tự xác nhận kết quả.

### Quyết định còn mở sau rà soát độc lập

| Tình huống | Hành vi hoặc giới hạn hiện tại | Tiêu chí cần xác định cho đợt tiếp theo |
| --- | --- | --- |
| Tên phim hoặc thể loại có cùng cách hiển thị nhưng khác dạng Unicode | Tìm tên `Đại Dương` với dữ liệu dạng NFC và truy vấn dạng NFD có thể không tìm thấy kết quả. Bộ lọc thể loại có thể trả `INVALID_FILTER`. | Nếu nhóm coi hai dạng là tương đương, chuẩn hóa cả dữ liệu nhập và truy vấn rồi thử NFC → NFD và chiều ngược lại. |
| Mốc dừng bán vé | Server dừng đặt và hủy đúng lúc suất bắt đầu, theo giờ máy server (ca 65). | Chốt múi giờ và có dừng bán sớm hơn hay không. Thử sát mốc bằng đồng hồ có thể kiểm soát. |
| Mất phản hồi sau khi gửi đủ request | Ca 50 xác nhận booking có thể tồn tại dù client chưa nhìn thấy mã xác nhận. Buyer tra lại bằng `bookings`. | Nếu bổ sung gửi lại tự động, thử mất kết nối trước và sau commit, rồi xác nhận vẫn chỉ có một booking. |
| Mạng thật và tải lớn | Đợt này dùng localhost và có ca tám Buyer cùng tranh ghế. Thời hạn đọc đã có (30 phút cho phiên rảnh, 30 giây cho frame gửi dở). Kết nối thứ 101 nhận `SERVER_BUSY` (ca 67). | Chốt số client và độ trễ mục tiêu rồi chạy trên các máy khác nhau. |

## Đối chiếu rubric

| Mục chấm | Điểm | Ca tự động |
| --- | ---: | --- |
| Kết nối socket client/server | 2 | 01–05, 38, 40, 43, 47–50, 59, 60, 67, 69 |
| Log tin nhận và tin gửi | 1 | 01, 06, 58, 68 |
| Tạo tài khoản Buyer | 1 | 07, 12, 13, 38, 41 |
| Đăng nhập | 1 | 08, 37–39, 41, 66 |
| Tìm phim theo tên | 2 | 17, 20, 37, 38 |
| Lọc phim theo loại, địa điểm và giờ chiếu | 2 | 18–21, 38, 39 |
| Xem sơ đồ và đặt một hoặc nhiều ghế | 3 | 29–38, 42, 44, 49–52, 62–65 |
| Thêm phim với tên, mô tả, thời lượng | 2 | 15, 16, 38, 48 |
| Công bố suất theo phòng và khung giờ | 2 | 21–25, 28, 38 |
| Sửa suất chiếu | 2 | 26, 27, 34, 35, 38, 42 |
| Admin tạo tài khoản và quản lý quyền | 2 | 09–14, 38, 45, 46, 61 |
| **Tổng** | **20** | |

## Demo bằng terminal

Kịch bản demo từng cảnh nằm ở [docs/DEMO.md](../docs/DEMO.md), gồm lệnh gõ nguyên văn cho năm terminal và kết quả mong đợi. Bảng kiểm thử thủ công theo từng mục chấm, có cột ghi kết quả, nằm ở [DEMO_TEST_PLAN.md](DEMO_TEST_PLAN.md).

Bản cài mới không còn rạp và phòng mẫu. Trước khi Manager xếp lịch, Admin tạo rạp và phòng bằng `add-cinema` và `add-theater` (ca 61, 62).

## Đối chiếu giao thức và xử lý đồng thời với slide

| Nội dung | Hành vi hiện tại | Ca kiểm thử |
| --- | --- | --- |
| Quy tắc một ghế cho mỗi suất | Nhãn ghế lấy từ số hàng và cột của phòng. Server kiểm tra cặp suất và nhãn ghế dưới mutex. Một lượt chọn nhiều ghế chỉ được xác nhận khi cả lượt ghi thành công. | 29–33, 36 |
| Khám phá phòng và lịch | Người dùng đã đăng nhập dùng `LIST_CINEMAS` và `LIST_THEATERS`, có thể lọc phòng theo rạp. Server phân quyền dựa trên role hiện tại của tài khoản. | 10, 21, 45 |
| Kích cỡ frame 4096 byte | Danh sách dài có `after_id` và `next_after_id`. Frame lỗi không đọc được ID thì phản hồi `id: null`. | 03–05, 20 |
| Sơ đồ cũ sau khi quản lý đổi lịch | `GET_SEATS` trả phòng và giờ hiện tại. CLI gửi lại trong `expected_showing`. Kiểm tra và cấp ghế cùng giao dịch. | 34, 35, 42 |


Ví dụ đặt hai ghế theo định dạng request của slide. Gửi mỗi object thành một dòng và kết thúc bằng LF.

```json
{"id":17,"action":"BOOK_TICKETS","data":{"showing_id":2,"seats":["A1","A2"]}}
```

## Kết nối, giao thức và log

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 01 | Kết nối, gửi một phần JSON rồi đóng chiều gửi. Mở client thứ hai. | Kết nối đầu kết thúc. Client thứ hai gửi lệnh được. Log có IP, sự kiện kết nối và ngắt kết nối. |
| 02 | Chia một request qua hai lần gửi, cho client khác gửi trong lúc chờ và gộp hai request tiếp theo vào cùng lượt gửi TCP. | Client thứ hai nhận phản hồi ngay cả khi client đầu đang gửi dở. Server đợi LF rồi xử lý đủ ba request của client đầu, đúng thứ tự, đúng ID. |
| 03 | Gửi dòng rỗng, JSON hỏng, object thiếu trường, trường sai kiểu, UTF-8 lỗi, NUL thô và dữ liệu thừa sau JSON. | Từng dòng trả `INVALID_REQUEST`. Kết nối vẫn nhận request kế tiếp. |
| 04 | Gửi ID âm, 0, chuỗi, boolean, số lẻ, ID vượt giới hạn và action lạ với ID 2147483647. | ID sai trả `INVALID_REQUEST` với `id: null`. Action lạ trả `UNKNOWN_ACTION` với ID hợp lệ ban đầu. |
| 05 | Gửi frame đúng 4096 byte tính cả LF, frame 4097 byte, frame dài hơn nhiều, rồi một request hợp lệ. | Frame 4096 byte được xử lý. Frame vượt giới hạn trả `MESSAGE_TOO_LARGE`. Frame sau vẫn được đọc đúng. |
| 06 | Đăng ký, đăng nhập, gửi mật khẩu trong trường lồng nhau, gửi JSON hỏng có mật khẩu và yêu cầu đặt ghế cho ID không có. | Có log `RECV` và `SEND` cho cả thành công và lỗi, gồm dữ liệu đặt ghế và mã lỗi. Log che mật khẩu hợp lệ và bỏ nội dung frame hỏng. |
| 58 | Bật `TICKET_TRACE=1`. Gửi tay một frame có khoảng trắng bất thường, rồi chạy CLI với `register`, `login` và tìm phim tiếng Việt. | Server in frame gửi tay đúng từng byte. Client in `SEND` trước `RECV` cho mỗi lệnh. Mỗi dòng `SEND` của client trùng một dòng `RECV` của server và ngược lại. Mật khẩu và chữ tiếng Việt giữ nguyên. |
| 48 | Gửi `ADD_MOVIE` đúng 4096 byte chứa tiếng Việt và emoji, chia frame giữa hai byte của chữ Đ. Gửi tiếp frame 4097 byte và một request tìm phim trên cùng kết nối. | Phim được tạo một lần, tên và mô tả được lưu đúng. Frame quá dài nhận `MESSAGE_TOO_LARGE` với `id: null`. Request tìm phim sau đó trả đúng ID và tiêu đề. |
| 59 | Chạy server với giới hạn 24 file descriptor. Mở từng đợt 20 kết nối cho tới khi `accept()` báo `Too many open files`, đóng hết rồi kết nối lại. | Server vẫn chạy sau lỗi `accept()`, ghi lỗi ra stderr và phục vụ bình thường kết nối mới. |
| 60 | Chạy server với `TICKET_IDLE_TIMEOUT=2` và `TICKET_FRAME_TIMEOUT=1`. Một kết nối gửi dở rồi gửi thêm byte sau 0,5 giây, một kết nối không gửi gì, một kết nối gửi request mỗi 0,5 giây. Thử giá trị thời hạn không hợp lệ. | Kết nối gửi dở bị đóng khoảng 1 giây sau byte đầu. Kết nối im lặng bị đóng sau khoảng 2 giây. Kết nối hoạt động vẫn được phục vụ. Log có đúng một dòng `TIMEOUT` cho mỗi loại. Giá trị không hợp lệ làm server thoát với mã 1. |
| 67 | Mở đủ 100 kết nối, mở thêm một kết nối bằng socket và một bằng CLI, rồi đóng bớt một client. | Kết nối thứ 101 nhận `SERVER_BUSY` với `id: null` rồi bị đóng. CLI in `SERVER_BUSY` và thoát với mã khác 0. Log có `REFUSED`. 100 client cũ vẫn dùng được và server nhận client mới khi có chỗ. |
| 68 | Bật `TICKET_TRACE=1`, gửi frame chứa ESC, CR, DEL và U+009B. Thêm phim có ký tự điều khiển hoặc ký tự đảo chiều chữ trong tên. | Terminal server in các byte đó ở dạng `\x1B`, không có byte thô. Tên phim bị từ chối với `INVALID_REQUEST`. Tiếng Việt, NBSP và emoji vẫn dùng được. |
| 69 | Chạy server với `TICKET_FRAME_TIMEOUT=1`. Một client gửi liên tục nhưng không đọc phản hồi. | Server ngắt client đó và ghi `SEND_FAILED`. Kết nối khác vẫn được phục vụ. |

## Tài khoản và phân quyền

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 07 | Thử username dài 2, 3, 20, 21 ký tự, ký tự ngoài tập cho phép và username trùng. Thử mật khẩu dài 5, 6, 32, 33 ký tự, có khoảng trắng thường, khoảng trắng Unicode, ký tự điều khiển, sai kiểu và tiếng Việt hợp lệ. Gửi thêm role `ADMIN` khi tự đăng ký. | Chỉ dữ liệu đúng giới hạn được tạo. Username trùng trả `USERNAME_TAKEN`. Tài khoản tự đăng ký luôn có role `BUYER`. |
| 08 | Dùng lệnh trước đăng nhập, đăng nhập sai mật khẩu hoặc tài khoản chưa tồn tại, đăng nhập đúng, thử đăng nhập lần hai, logout, rồi đăng nhập lại. Mở thêm socket để kiểm tra độc lập. | Phiên chuyển Guest → Buyer → Guest đúng. Các mã lỗi tương ứng là `NOT_LOGGED_IN`, `INVALID_CREDENTIALS`, `INVALID_REQUEST` hoặc `PERMISSION_DENIED`. Phiên mới bắt đầu là Guest. |
| 09 | Khởi tạo admin với mật khẩu ngắn, chạy lại với thông tin đúng, rồi yêu cầu khởi tạo admin thứ hai. | Lệnh đầu thoát lỗi. Các lần sau kết thúc với đúng một admin. Tài khoản ban đầu đăng nhập được. |
| 10 | Admin đổi một tài khoản đang kết nối từ Buyer → Manager → Admin → Buyer. Gửi lệnh của từng role ngay sau mỗi lần đổi. | Server áp dụng quyền mới trên kết nối đang mở. Lệnh ngoài quyền trả `PERMISSION_DENIED`. |
| 11 | Admin tạo tài khoản trùng tên, gửi role sai, ID sai hoặc không tồn tại và thử hạ quyền admin cuối. | Trả `USERNAME_TAKEN`, `INVALID_REQUEST`, `NOT_FOUND` hoặc `PERMISSION_DENIED`. Admin cuối vẫn tồn tại. |
| 12 | Tạo hai tài khoản cùng mật khẩu, đọc tệp JSON rồi thử đăng nhập bằng mật khẩu đúng và sai. | Hai tài khoản lưu trường `password` và ID riêng. Đăng nhập bằng mật khẩu đúng thành công, mật khẩu sai trả `INVALID_CREDENTIALS`. |
| 13 | Hai client cùng đăng ký một username. | Chỉ một thành công. Yêu cầu kia trả `USERNAME_TAKEN`. Tệp JSON có đúng một tài khoản. |
| 14 | Hai admin đồng thời hạ quyền của nhau. | Một thay đổi thành công, một yêu cầu trả `PERMISSION_DENIED`. Còn đúng một admin. |
| 45 | Thử toàn bộ 19 action trên Guest, Buyer, Manager và Admin. Gửi payload rỗng để tách kiểm tra quyền khỏi kiểm tra dữ liệu. | Guest gọi lệnh cần đăng nhập nhận `NOT_LOGGED_IN`. Role sai nhận `PERMISSION_DENIED`. Role hợp lệ tới được bước xử lý action. |
| 66 | Nhập sai mật khẩu 4 lần rồi đúng một lần, sau đó sai 5 lần. Thử mật khẩu đúng từ kết nối cũ và mới, thử tài khoản khác và username không có thật. | Đăng nhập đúng xóa bộ đếm. Sau 5 lần sai, mọi lần thử trả `TOO_MANY_ATTEMPTS`. Phiên đang mở và tài khoản khác không bị ảnh hưởng. Username không có thật cho kết quả giống hệt. |

## Phim, tìm kiếm và bộ lọc

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 15 | Thêm phim ở hai biên. Tên 1 và 100 ký tự, thể loại 1 và 30, mô tả 0 và 500, thời lượng 1 và 500 phút. | Cả hai được thêm. Tệp JSON lưu đúng từng trường, kể cả chuỗi Unicode. |
| 16 | Thêm phim thiếu trường, tên hoặc thể loại rỗng, chuỗi vượt giới hạn, thời lượng sai kiểu hoặc ngoài khoảng, chuỗi chứa NUL hoặc ký tự điều khiển. | Trả `INVALID_REQUEST`. Bảng phim vẫn trống. |
| 17 | Tìm một phần tên tiếng Việt với hoa thường khác nhau, chuỗi chứa `%_`, chuỗi không khớp và từ khóa sai kiểu hoặc độ dài. | Khớp theo chuỗi con, không phân biệt hoa thường. Ký tự `%_` được xử lý như ký tự thường. Có danh sách rỗng hoặc lỗi hợp lệ khi tương ứng. |
| 18 | Duyệt với thể loại, địa điểm, ngày, giờ riêng lẻ, kết hợp cả bốn, không có bộ lọc và tổ hợp không có kết quả. Liệt kê theo ID phim. | Các bộ lọc kết hợp theo AND. Dữ liệu trả về đúng suất. |
| 19 | Dùng thể loại hoặc địa điểm lạ, ngày giờ vô hiệu, bộ lọc sai kiểu và ID phim sai hoặc không tồn tại. | Trả `INVALID_FILTER`, `INVALID_REQUEST` hoặc `NOT_FOUND` đúng trường hợp. |
| 20 | Tạo nhiều bản ghi gần giới hạn kích cỡ. Đọc tiếp bằng `after_id` và thử cursor sai ở các endpoint liệt kê. | Các trang không trùng, không sót, theo thứ tự ID. Trang cuối hết cursor. Cursor sai trả `INVALID_REQUEST`. |
| 21 | Manager liệt kê bốn phòng và phân trang. Buyer xem rạp, lọc phòng theo ID rạp, thử ID sai và lọc qua CLI. | Các danh sách đúng địa điểm và kích thước, bộ lọc đúng rạp, ID sai trả lỗi. |
| 61 | Admin thử tên, địa điểm và kích thước phòng không hợp lệ, ID rạp không tồn tại, rồi tạo rạp và phòng hợp lệ. | Dữ liệu sai trả lỗi. Rạp và phòng hợp lệ có ID mới, được lưu vào đúng tệp JSON và xuất hiện trong danh sách. |

## Lịch chiếu

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 22 | Công bố 10 suất ở nhiều phòng. Thử 0, 11 suất và dữ liệu slot sai kiểu, thiếu trường hoặc ID phòng sai. | 10 suất được tạo theo thứ tự gửi. Các batch sai trả `INVALID_REQUEST`. |
| 23 | Gửi ngày không hợp lệ, ngày nhuận 29/02/2032, giờ 23:59, giờ sai định dạng, phim hoặc phòng không có. | Ngày nhuận và 23:59 được chấp nhận. Dữ liệu sai trả `INVALID_REQUEST`. Phim hoặc phòng không có trả `NOT_FOUND`. |
| 24 | Với phim 120 phút, đặt từ 23:00. Thử giờ trùng, giờ chồng qua nửa đêm, suất nối đúng biên và cùng giờ ở phòng khác. | Hai suất chồng nhau trong cùng phòng trả `SHOWING_CONFLICT`. Suất nối biên và suất ở phòng khác tạo được. |
| 25 | Batch có slot hợp lệ trước, theo sau là slot trùng hoặc phòng không tồn tại. | Toàn bộ batch rollback. Sau đó có thể gửi lại batch hợp lệ. |
| 26 | Sửa giờ, sửa phòng, sửa cả hai. Thử bỏ trống thay đổi, gửi giá trị sai, chuyển sang phòng không có hoặc lịch trùng. | Chỉ cập nhật hợp lệ làm đổi dữ liệu. Lỗi giữ nguyên phòng và giờ cũ. |
| 27 | Đặt ghế rồi yêu cầu đổi giờ hoặc phòng của suất. | Cả hai yêu cầu trả `SHOWING_HAS_BOOKINGS`. Suất giữ lịch cũ. |
| 28 | Hai manager cùng tạo hai suất chồng giờ tại một phòng. | Một yêu cầu thành công, một yêu cầu trả `SHOWING_CONFLICT`. Tệp JSON chỉ có một suất. |

## Sơ đồ ghế và đặt vé

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 29 | Mở hai sơ đồ trống 6×10 và 4×8, đặt ghế cuối từng phòng rồi mở lại. | Mỗi sơ đồ có đúng kích thước và chỉ ghế đã đặt của suất tương ứng. |
| 30 | Thử mảng ghế rỗng, quá 10 ghế, trùng nhãn, nhãn sai, ngoài sơ đồ, ID suất sai và suất không tồn tại. | Trả `INVALID_REQUEST` hoặc `NOT_FOUND`. Không phát sinh bản ghi đặt vé hoặc ghế. |
| 31 | Đặt 10 ghế trong suất đầu và đặt lại A1 của suất khác trong cùng phòng. | Hai mã đặt chỗ khác nhau, đúng tài khoản, đúng suất. Ghế chỉ bị khóa trong suất đã đặt. |
| 32 | Đặt A2. Client khác yêu cầu A1, A2, A3, rồi thử lại A1 và A3. Gửi lại yêu cầu đã thành công. | Lần đầu trả `SEAT_UNAVAILABLE`. A1 được rollback, A3 chưa được ghi. Lần thử lại A1 và A3 thành công. Gửi lại hai ghế đó trả `SEAT_UNAVAILABLE` và không tạo thêm lượt đặt. |
| 33 | Hai client đồng thời yêu cầu A1/A2 và A3/A2. Sau đó mỗi client đặt một ghế khác nhau. | Yêu cầu chồng ghế chỉ có một bên thành công. Hai yêu cầu tách ghế cùng thành công. Số booking và ghế khớp. |
| 34 | Xem sơ đồ, đổi lịch, đặt bằng thông tin suất cũ, rồi mở lại sơ đồ. Thử client gửi snapshot sai định dạng. | Snapshot cũ trả `SHOWING_CHANGED` và không tạo booking. Snapshot sai trả `INVALID_REQUEST`. Snapshot mới đặt được. |
| 35 | Buyer đặt ghế từ sơ đồ hiện tại đúng lúc Manager đổi phòng của cùng suất. | Nếu đặt trước thì đổi phòng trả `SHOWING_HAS_BOOKINGS`. Nếu đổi phòng trước thì đặt trả `SHOWING_CHANGED`. Tệp JSON phản ánh đúng giao dịch thắng. |
| 36 | Tắt quyền tạo tệp trong thư mục dữ liệu, thử đặt vé rồi khôi phục quyền và gửi lại. | Trả `INTERNAL_ERROR` và giữ nguyên tệp đặt vé. Lần thử lại thành công. |
| 37 | Thêm dữ liệu, đăng ký, đặt ghế rồi khởi động lại server và đăng nhập lại. | Phiên cũ hết hiệu lực, tài khoản, phim, suất, mã và ghế đã đặt vẫn còn. |
| 44 | Đặt đủ 32 ghế của một suất ở phòng 4×8, thử đặt thêm A1 và mở lại bằng CLI. | GET_SEATS trả đủ 32 ghế đã đặt. BOOK_TICKETS trả `SEAT_UNAVAILABLE`. CLI hiển thị toàn `XX` và báo hết ghế. |
| 49 | Gửi request đặt hai ghế thiếu LF rồi đóng chiều gửi. Xem ghế từ client khác. | Server đóng kết nối còn dang dở. Database không có booking và hai ghế vẫn trống. |
| 50 | Gửi trọn request đặt hai ghế rồi đóng kết nối trước khi đọc phản hồi. Kết nối lại và gửi lại cùng ID. | Lượt đặt gốc vẫn tồn tại. Lần gửi lại nhận `SEAT_UNAVAILABLE` và `bookings.json` giữ đúng một booking cùng hai ghế. |
| 51 | Tám Buyer cùng yêu cầu ghế A1 và mỗi Buyer chọn thêm một ghế riêng. | Một lượt thành công và bảy lượt nhận `SEAT_UNAVAILABLE`. `bookings.json` chỉ có hai ghế thuộc lượt thắng. |
| 52 | Tạo phòng đạt giới hạn schema 26×20 trong cơ sở dữ liệu thử. Kiểm tra nhãn ghế bằng CLI. Đặt hết ghế theo từng lượt 10 ghế rồi lấy sơ đồ qua TCP. | CLI in đủ nhãn từ A1 đến Z20. `GET_SEATS` trả đủ 520 ghế trong một frame hợp lệ. Có 52 booking và đặt lại ghế cuối nhận `SEAT_UNAVAILABLE`. |
| 55 | Một tiến trình khác giữ `data/.tickets.lock` khi Buyer đặt hai ghế, rồi nhả khóa sau 0,5 giây. | Lượt đặt chờ trong lúc khóa bị giữ và chưa ghi gì vào `bookings.json`. Sau khi khóa được nhả, lượt đặt thành công và ghi đúng booking cùng hai ghế. |
| 57 | Đặt ID hiện có gần 2.147.483.647 trong DB thử, rồi tạo thêm tài khoản, phim, suất và booking. Để slot thứ hai của một batch vượt biên. | ID đúng biên dùng được với login, tìm phim, tạo suất và đặt vé. Yêu cầu vượt biên trả `INTERNAL_ERROR` và giữ nguyên dữ liệu, kể cả slot đầu của batch thất bại. |
| 63 | Hai Buyer đặt vé, xem lịch sử riêng, thử hủy lượt của người khác, hủy lượt của mình qua CLI, đặt lại ghế và sửa lịch sau khi hủy hết. | Chỉ chủ lượt đặt có thể hủy; ghế được giải phóng, lịch sử và ID giữ nguyên sau khi hủy và khởi động lại. |
| 64 | Đọc booking cũ chưa có `status`, đồng thời hủy và đặt lại cùng ghế từ hai kết nối. | Lượt cũ được coi là đã xác nhận; mutex bảo đảm hủy và đặt lại nhất quán, mã đặt mới khác mã cũ. |
| 65 | Thêm hoặc dời suất về năm 1999, thêm suất đúng phút hiện tại. Đổi giờ một suất đã có vé về quá khứ trong tệp JSON rồi thử đặt và hủy. | Xếp lịch trả `INVALID_REQUEST`, cả lô bị bỏ. Đặt và hủy trả `SHOWING_STARTED`, dữ liệu giữ nguyên. Lịch sử và sơ đồ ghế vẫn xem được. |

## Client dòng lệnh

| ID | Thao tác hoặc đầu vào | Kết quả mong đợi |
| --- | --- | --- |
| 38 | Chạy xuyên suốt Admin → Manager → Buyer. Nhập tên có khoảng trắng, mô tả có dấu ngoặc kép, lọc địa điểm và đặt ghế bằng chữ thường. | Ba luồng thành công trên client thật. Mô tả lưu đúng. Sơ đồ đổi từ nhãn ghế trống sang `XX`. |
| 39 | Nhập lệnh lạ, dấu ngoặc chưa đóng, ID sai, bộ lọc lặp, sai mật khẩu và lệnh sau logout. | CLI hiện thông báo sử dụng hoặc mã lỗi phù hợp và tiếp tục nhận lệnh. |
| 40 | Khởi động client và server với số lượng tham số, IP hoặc cổng sai. | Tiến trình thoát với mã khác 0 và thông báo có thể đọc được. |
| 41 | Dùng terminal thật để đăng ký, đăng nhập, thử đăng ký trùng, `browse`, `clear`, `logout`, tạo Manager từ Admin rồi đăng nhập Manager. | Đăng ký mới tự đăng nhập Buyer, đăng ký trùng giữ phiên Guest. Prompt ẩn mật khẩu. Màn hình hiển thị đúng các chức năng theo vai trò Guest, Buyer, Admin và Manager. |
| 42 | Mở sơ đồ của hai suất, đổi giờ suất đầu từ client Manager, rồi đặt suất đó trên CLI Buyer. | CLI giữ thông tin riêng cho từng sơ đồ. Đặt theo giờ cũ bị từ chối. Mở lại thấy giờ mới và đặt được. |
| 43 | Kết nối client vào cổng localhost chưa có server lắng nghe. | CLI báo kết nối thất bại và thoát với mã khác 0. |
| 46 | Từ thư mục sạch, chạy `server --init-admin first_admin` trong terminal, nhập mật khẩu, mở server, đăng nhập Admin và tạo Manager. | Mật khẩu không hiện trên terminal. Server tự tạo dữ liệu, Admin đăng nhập và tạo được Manager. |
| 47 | Cho server đóng kết nối trước khi gửi xong phản hồi hoặc gửi phản hồi có ID sai, trạng thái lạ, `data` sai kiểu hay lỗi thiếu thông báo. | Client CLI báo lỗi và thoát với mã khác 0. |
| 53 | Peer thử gửi `OK` với ID hợp lệ nhưng thiếu mã đặt chỗ, sai vai trò, sai mảng của action hoặc sơ đồ ghế có dữ liệu không hợp lệ. | CLI báo phản hồi không hợp lệ, thoát với mã khác 0. Không in xác nhận đặt vé, đăng nhập hoặc danh sách gây hiểu nhầm. |
| 54 | Buyer A xem ghế trên CLI. Manager đổi lịch. A đăng xuất, Buyer B đăng nhập trên cùng socket và đặt trực tiếp. | Buyer B đặt được ghế và sở hữu lượt đặt. CLI chỉ dùng snapshot thuộc tài khoản đang đăng nhập. |
| 56 | Peer thử gửi `BOOK_TICKETS` thành công với mã booking hợp lệ kèm trường danh sách mở rộng. | CLI hiển thị mã booking của action đang thực hiện. |
| 62 | Từ thư mục mới với danh mục rỗng, Admin tạo rạp và phòng qua CLI, Manager xếp lịch vào phòng mới, Buyer lọc theo địa điểm và đặt ghế rồi khởi động lại server. | Cả ba vai trò làm việc với rạp mới, ghế được lưu và xuất hiện là `XX` sau khi khởi động lại. |
