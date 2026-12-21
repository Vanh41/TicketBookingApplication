# Xử lý đồng thời, tình huống biên và kiểm thử

Server xử lý nhiều kết nối TCP cùng lúc. Mỗi worker giữ phiên riêng. Khi đã nhận đủ một yêu cầu hợp lệ, worker giữ mutex để đọc, kiểm tra và ghi dữ liệu JSON. Tệp khóa riêng đồng bộ các tiến trình cùng dùng thư mục dữ liệu. [Vòng đời worker](../src/server/main.c) · [Khóa dữ liệu](../src/server/ticket_store.c)

## Những tình huống đã có kiểm thử

| Tình huống | Đoạn code quyết định kết quả | Ca kiểm thử |
| --- | --- | --- |
| Hai Buyer chọn cùng ghế của một suất | `ticket_book()` kiểm tra toàn bộ ghế dưới mutex. Lượt thứ hai đọc lượt vừa lưu và trả `SEAT_UNAVAILABLE`. Với tám Buyer cùng tranh A1, chỉ một lượt thắng và chỉ ghế của lượt đó được ghi. | [32–33](../tests/ticket_booking_test.py#L998) · [51](../tests/ticket_booking_test.py#L1142) |
| Hai Buyer chọn ghế khác nhau | Hai lượt được kiểm tra và lưu lần lượt. Cả hai thành công nếu mọi ghế đều trống và hợp lệ. | [31](../tests/ticket_booking_test.py#L984) · [33](../tests/ticket_booking_test.py#L1012) |
| Một Buyer hủy, Buyer khác đặt lại cùng ghế | Hai yêu cầu dùng cùng mutex. Nếu hủy thành công trước, ghế được mở lại; nếu đặt trước, client nhận `SEAT_UNAVAILABLE`. Lượt đã hủy giữ ID và không chiếm ghế. | [63](../tests/ticket_booking_test.py#L886) · [64](../tests/ticket_booking_test.py#L925) |
| Hai Manager thêm suất chồng giờ | Server chạy `check_slot()` trên dữ liệu mới nhất trong vùng khóa. Nếu một slot trong nhóm lỗi, server bỏ toàn bộ thay đổi của nhóm. | [24–25](../tests/ticket_booking_test.py#L823) · [28](../tests/ticket_booking_test.py#L872) |
| Buyer đặt lúc Manager đổi lịch | Nếu đặt trước, Manager nhận `SHOWING_HAS_BOOKINGS`. Nếu đổi trước, Buyer gửi sơ đồ cũ nhận `SHOWING_CHANGED`. | [34–35](../tests/ticket_booking_test.py#L1032) · [42](../tests/ticket_booking_test.py#L1463) |
| Hai client đăng ký cùng username | `insert_user()` tra username và lưu tài khoản dưới cùng mutex. Yêu cầu sau nhận `USERNAME_TAKEN`. | [13](../tests/ticket_booking_test.py#L578) |
| Hai Admin đồng thời hạ quyền nhau | Kiểm tra quyền, đếm Admin và cập nhật diễn ra trong cùng vùng khóa. Admin cuối vẫn giữ quyền. | [14](../tests/ticket_booking_test.py#L587) |
| Lỗi ghi tệp dữ liệu | Nếu ghi tệp tạm thất bại, server trả `INTERNAL_ERROR` và tệp chính vẫn chứa dữ liệu trước yêu cầu. | [36](../tests/ticket_booking_test.py#L1068) |
| Một client gửi dở trong lúc client khác gửi đủ | Mỗi socket có một worker. `ticket_read_line()` chờ LF của socket đang đọc trong khi worker khác vẫn xử lý được yêu cầu của mình. Nó cũng giữ byte dư để xử lý các dòng tiếp theo đã nhận. Nếu client đóng kết nối khi dòng chưa có LF, server bỏ phần dở và không tạo booking. | [02](../tests/ticket_booking_test.py#L261) · [49](../tests/ticket_booking_test.py#L1103) |
| Client gửi dở rồi im lặng, hoặc mở kết nối mà không gửi gì | Trước mỗi lần `recv()`, `ticket_read_line()` gọi `poll()` với thời hạn còn lại. Frame đã bắt đầu phải có LF trong 30 giây tính từ byte đầu, kể cả khi client nhỏ giọt từng byte. Phiên không gửi request mới trong 30 phút cũng bị đóng. Server chỉ ghi `TIMEOUT` vào log rồi đóng kết nối, vì giao thức không có thông điệp do server tự gửi. Đặt `TICKET_FRAME_TIMEOUT` và `TICKET_IDLE_TIMEOUT` (giây, 0 là tắt) để đổi hai thời hạn. | [60](../tests/ticket_booking_test.py#L441) · [Chờ đọc](../src/common/ticket_protocol.c#L48) · [Xử lý timeout](../src/server/main.c) |
| Server hết file descriptor | Mỗi client giữ một socket, và mỗi request mở thêm tệp khóa cùng các tệp JSON trong lúc đọc dữ liệu. Khi tiến trình hết descriptor, `accept()` trả `EMFILE`. Vòng lặp chỉ dừng khi socket lắng nghe hỏng (`EBADF`, `EINVAL`, `ENOTSOCK`, `EFAULT`). Các lỗi còn lại, gồm cả lỗi của riêng một client như `ECONNABORTED`, được ghi ra stderr và log. Khi thiếu tài nguyên, server chờ 100 ms rồi thử lại, kết nối đang chờ vẫn nằm trong hàng đợi. | [59](../tests/ticket_booking_test.py#L413) · [Vòng lặp accept](../src/server/main.c) |

### Vì sao ghế của lượt thua vẫn trống

Giả sử `A2` đã được đặt. Buyer thứ hai yêu cầu `A1 A2 A3`. `check_seats()` kiểm tra lần lượt dưới cùng mutex và trả `SEAT_UNAVAILABLE` ở `A2`. Server chỉ nối lượt đặt vào dữ liệu khi cả danh sách hợp lệ, nên `A1` và `A3` vẫn trống. Nếu ghi tệp tạm thất bại sau bước kiểm tra, tệp chính vẫn chứa phiên bản trước lượt đặt. [Kiểm tra ghế](../src/server/ticket_booking.c) · [Ghi dữ liệu](../src/server/ticket_store.c)

## Các trường hợp còn mở

Các hành vi bên dưới được xác định từ phạm vi kiểm tra trong mã nguồn. Các ca được dẫn kèm mô tả tình huống gần nhất mà bộ test hiện tại kiểm tra.

| Trường hợp | Hành vi hiện tại và hệ quả |
| --- | --- |
| Hai Manager sửa cùng trường của một suất | `ticket_update_showing()` đọc lịch hiện tại dưới mutex và giữ giá trị hiện tại cho trường bị bỏ qua. Hai yêu cầu thay cùng một trường đều có thể thành công nếu từng lịch hợp lệ. Giá trị ghi sau cùng được lưu vì `UPDATE_SHOWING` chưa có phiên bản lịch để phát hiện chỉnh sửa dựa trên dữ liệu cũ. [Đọc và cập nhật suất](../src/server/ticket_catalog.c) |
| Server đã lưu nhưng client mất phản hồi | `ticket_store_finish()` lưu xong trước khi `send_result()` gửi kết quả. Nếu mất kết nối ở khoảng này, người dùng có thể thấy lỗi kết nối dù ghế đã được đặt. `id` chỉ ghép request với response. Gửi lại cùng lựa chọn có thể nhận `SEAT_UNAVAILABLE`. Buyer có thể đăng nhập lại và dùng `bookings` để tra mã và trạng thái lượt đặt. Ca 50 tái hiện đúng tình huống này: client gửi đủ request đặt ghế rồi đóng kết nối trước khi đọc phản hồi. Booking vẫn được lưu, và gửi lại cùng lựa chọn nhận `SEAT_UNAVAILABLE`. Ca 47 kiểm tra phản ứng của CLI với phản hồi thiếu hoặc sai. [Lưu dữ liệu](../src/server/ticket_store.c) · [Gửi kết quả](../src/server/request_handler.c) · [Ca 32](../tests/ticket_booking_test.py#L998) · [Ca 47](../tests/ticket_booking_test.py#L1525) |
| Đặt ghế khi chưa mở sơ đồ, hoặc lịch đổi rồi quay lại như cũ | `expected_showing` là tùy chọn. CLI chỉ gửi khi đã nhận sơ đồ cho suất đó. Server đối chiếu phòng và giờ hiện tại với cặp giá trị được gửi. Lịch từng đổi rồi quay lại đúng cặp đó sẽ vẫn khớp. Kiểm tra ghế đã đặt và kích thước phòng vẫn được áp dụng cho mỗi lượt. [Dữ liệu CLI gửi](../src/client/ticket_cli.c#L654) · [Đối chiếu phòng và giờ](../src/server/ticket_booking.c) |
| Nhiều client giữ kết nối cùng lúc | Mỗi kết nối giữ một worker cho đến khi đóng hoặc hết thời hạn đọc. Một client CLI mở sẵn có thể giữ worker tới 30 phút. Khi đạt 100 kết nối đang phục vụ, server đóng ngay kết nối mới nhận mà không gửi thông báo lỗi, và CLI chỉ thấy kết nối bị đóng ở lệnh đầu tiên. Ca 60 kiểm tra thời hạn đọc, chưa có ca kiểm tra đủ 100 kết nối. [Đọc TCP](../src/common/ticket_protocol.c#L59) · [Giới hạn kết nối](../src/server/main.c) |
| Tiến trình khác giữ tệp khóa dữ liệu | Mỗi request gọi `flock(LOCK_EX)` trên `data/.tickets.lock` và chờ không giới hạn thời gian. Trong lúc chờ, request không đọc hay ghi tệp nào. Khi khóa được nhả, request đọc dữ liệu mới nhất và lưu đủ cả lượt. Ca 55 giữ khóa từ một tiến trình khác rồi nhả ra. Nếu tiến trình giữ khóa treo, mọi request của server cũng chờ theo. [Khóa dữ liệu](../src/server/ticket_store.c) · [Ca 55](../tests/ticket_booking_test.py#L1183) |
| Suất thay đổi giữa hai trang kết quả | Mỗi trang chạy một truy vấn mới với điều kiện `id > after_id`. Khi có suất mới hoặc suất đổi phòng hay giờ giữa hai lượt, danh sách có thể khác một lần đọc toàn bộ tại một thời điểm. Một suất có ID đã đi qua nhưng vừa trở nên khớp bộ lọc sẽ chỉ xuất hiện nếu duyệt lại từ đầu. Ca 20 kiểm tra phân trang trên tập dữ liệu ổn định. [Truy vấn theo cursor](../src/server/ticket_catalog.c) · [Ca 20](../tests/ticket_booking_test.py#L720) |
| Đặt ghế sau giờ chiếu | Các hàm ngày giờ kiểm tra định dạng và tính hợp lệ của lịch. `ticket_book()` đọc giờ để đối chiếu `expected_showing`, chưa so giờ chiếu với thời điểm hiện tại hay một hạn chót bán vé. [Kiểm tra ngày giờ](../src/server/ticket_store.c) · [Kiểm tra trước khi đặt](../src/server/ticket_booking.c) |

## Chạy kiểm thử và đối chiếu dữ liệu

Từ thư mục gốc, chạy `make test` để build và chạy 64 ca tích hợp. Mỗi ca khởi động server trên cổng thử qua localhost trong thư mục tạm, với các tệp JSON và log riêng. Ca CLI chạy binary thật, một số ca mở pseudo-terminal để kiểm tra nhập mật khẩu. Bộ test đặt `TICKET_TRACE=0` để tắt phần in frame ra terminal, riêng ca 58 bật lại để kiểm tra phần in này. `race()` dùng barrier để đưa các yêu cầu vào cùng thời điểm gửi. Các ca đồng thời kiểm tra cả phản hồi và bản ghi sau khi các yêu cầu hoàn tất. [Bộ khởi chạy test](../tests/ticket_booking_test.py#L64) · [Hàm đồng bộ](../tests/ticket_booking_test.py#L231) · [Bảng test và rubric](../tests/TEST_CASES.md)

Để chạy riêng ba ca về xếp lịch và đặt ghế với binary mặc định, dùng các lệnh sau.

```bash
make
python3 tests/ticket_booking_test.py \
  ScheduleTests.test_28_concurrent_scheduling_detects_overlap \
  BookingTests.test_33_concurrent_overlapping_and_disjoint_bookings \
  BookingTests.test_35_concurrent_update_and_booking_use_same_showing_state
```

Nếu chạy demo thủ công, dùng [thư mục dữ liệu riêng](../tests/TEST_CASES.md#1-build-và-tạo-dữ-liệu-thử-riêng). Sau đó mở log và ghép `RECV` với `SEND` bằng `fd` và `id` trong cùng khoảng `CONNECT` đến `DISCONNECT`. Server có thể tái sử dụng số `fd` sau khi đóng kết nối. Dòng `SEND` cho biết lời gọi gửi thành công phía server. Việc client đọc và hiển thị phản hồi diễn ra sau đó trên kết nối. [Ghi log yêu cầu và phản hồi](../src/server/request_handler.c) · [Ghi log kết nối](../src/server/main.c)

```bash
tail -f "$demo_dir/data/server.log"
```

Mở `$demo_dir/data/bookings.json` ở terminal khác hoặc trong editor để xem `showing_id` và `seats` của từng lượt. Dữ liệu và log nằm dưới thư mục làm việc của **server**. Dừng server trước khi sửa trực tiếp tệp JSON để tránh ghi đồng thời từ editor và server.

## Xác định lỗi khi chạy

| Dấu hiệu | Kiểm tra |
| --- | --- |
| Client báo lỗi kết nối | Kiểm tra server đã in thông báo lắng nghe và hai đầu dùng cùng cổng. CLI nhận địa chỉ IPv4, ví dụ `127.0.0.1`. |
| Server báo cổng đang được sử dụng | Chọn cổng khác cho cả hai chương trình, ví dụ `./bin/server 40123` và `./bin/client 127.0.0.1 40123`. |
| Đăng nhập lại thất bại sau khi chuyển thư mục | Đối chiếu thư mục làm việc chứa `data/users.json` và xác nhận đã khởi tạo đúng Admin với `--init-admin`. |
| Đặt ghế báo `SHOWING_CHANGED` hoặc `SEAT_UNAVAILABLE` | Mở lại `seats SHOWING_ID` để xem lịch và ghế hiện tại rồi chọn lại. |
| Mất phản hồi ngay sau khi gửi lệnh đặt | Mở kết nối mới, đăng nhập và dùng `bookings` để xem lượt đặt. Có thể đối chiếu sơ đồ ghế và log trong môi trường demo. |
| CLI báo `Connection closed` sau khi để yên lâu | Tìm `TIMEOUT fd=N idle session` trong log. Server đóng phiên không có request mới sau 30 phút. Chạy lại client và đăng nhập lại, hoặc khởi động server với `TICKET_IDLE_TIMEOUT` lớn hơn khi demo. |
| Test dừng với `PermissionError` tại `socket.bind()` | Kiểm tra môi trường có cho tiến trình test mở cổng TCP localhost. |

Server lắng nghe trên mọi giao diện IPv4 và giao thức truyền JSON trực tiếp qua TCP. Dùng mật khẩu demo và môi trường cục bộ hoặc mạng lớp học được kiểm soát. [Thiết lập socket server](../src/server/main.c) · [Định dạng trên dây](PROTOCOL.md#định-dạng-thông-điệp)
