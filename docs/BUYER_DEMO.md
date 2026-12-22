# Kịch bản demo và ôn bảo vệ chức năng Buyer (IT4062E)

Tài liệu dành cho người trình bày phần Buyer của Online Movie Ticket Booking System. Nội dung đi từ một lượt demo xuyên suốt các mục chấm điểm đến các chức năng mở rộng, ca lỗi, message giao thức, log, dữ liệu và câu hỏi về mã nguồn.

## 1. Phạm vi điểm và tính năng

| Mục trong rubric                                                                                         |          Điểm | Cách chứng minh                                                  |
| --------------------------------------------------------------------------------------------------------- | --------------: | ------------------------------------------------------------------ |
| Establish a socket connection between the client and server                                               |               2 | Khởi động server, kết nối client qua TCP.                     |
| Log received and sent messages on the server                                                              |               1 | Quan sát cặp `RECV` và `SEND` của các request.            |
| Create user accounts                                                                                      |               1 | Đăng ký Buyer bằng `register`.                               |
| User login                                                                                                |               1 | `logout`, sau đó `login` vào tài khoản vừa đăng ký.   |
| Search for movies by title                                                                                |               2 | Tìm Avatar bằng `search`.                                      |
| Browse movie categories by type, cinema location, and showtime                                            |               2 | Lọc thể loại, địa điểm, ngày, giờ và kết hợp bộ lọc. |
| Book tickets for a specific movie, view an empty seat map, and select seats; multiple seats can be chosen |               3 | Xem suất, xem sơ đồ trống, đặt ba ghế, xem lại sơ đồ.  |
| **Tổng phần Buyer và hai mục mạng dùng chung**                                                | **12/20** |                                                                    |

Tám điểm thuộc Sales Manager và Admin. Buyer còn có chức năng xem rạp, phòng chiếu, lịch sử đặt vé, hủy lượt đặt và các thao tác UI. Các chức năng này được giải thích trong phần demo mở rộng.

## 2. Dữ liệu dùng để demo

Script `scripts/buyer_demo_data.py` tạo đúng dữ liệu trong các bảng dưới đây vào một thư mục mới, xem phần 3. Khi demo nhiều lần, sử dụng ID thực tế server trả về và kiểm tra ghế còn trống trước khi đặt.

### Rạp phim

| Cinema ID | Tên rạp            | Địa điểm |
| --------: | -------------------- | ------------ |
|         1 | CGV1                 | Hanoi        |
|         2 | CGV2                 | HCM          |
|         3 | CGV Vincom           | Hanoi        |
|         4 | Lotte Cinema Da Nang | Da Nang      |
|         5 | Galaxy Hai Phong     | Hai Phong    |
|         6 | CGV Can Tho          | Can Tho      |

### Phòng chiếu

| Theater ID | Cinema ID | Tên phòng | Số hàng × số cột |
| ---------: | --------: | ----------- | --------------------- |
|          1 |         1 | Phong1      | 20×20                |
|          2 |         2 | Phong2      | 4×8                  |
|          3 |         3 | Phong VIP   | 5×8                  |
|          4 |         4 | Phong1      | 6×10                 |
|          5 |         5 | Phong1      | 4×6                  |
|          6 |         6 | Phong1      | 5×10                 |

### Phim

| Movie ID | Tên phim       | Thể loại lưu trong JSON | Thời lượng (phút) |
| -------: | --------------- | -------------------------- | --------------------: |
|        1 | P1              | hanh dong                  |                   210 |
|        2 | Avatar          | vien tuong                 |                   162 |
|        3 | The Dark Knight | hanh dong                  |                   152 |
|        4 | Inside Out      | hoat hinh                  |                    95 |
|        5 | The Conjuring   | kinh di                    |                   112 |

### Suất chiếu

| Showing ID | Movie ID | Theater ID | Phim            | Địa điểm | Ngày giờ       |
| ---------: | -------: | ---------: | --------------- | ------------ | ---------------- |
|          1 |        1 |          1 | P1              | Hanoi        | 1999-12-29 20:30 |
|          2 |        1 |          3 | P1              | Hanoi        | 2030-01-15 18:00 |
|          3 |        2 |          2 | Avatar          | HCM          | 2030-01-15 19:30 |
|          4 |        3 |          4 | The Dark Knight | Da Nang      | 2030-01-15 18:00 |
|          5 |        4 |          5 | Inside Out      | Hai Phong    | 2030-01-16 16:00 |
|          6 |        5 |          6 | The Conjuring   | Can Tho      | 2030-01-16 20:30 |

Suất #1 cố ý nằm trong quá khứ để minh họa lỗi `SHOWING_STARTED`. Booking #1 thuộc Buyer `user` (user ID 3), đặt các ghế A1–A4 trong suất #1. Suất #3 hiện có sơ đồ 4×8 và chưa có ghế đã đặt. Kịch bản chính chọn suất #3 để chứng minh được đầy đủ quá trình xem ghế trống, đặt nhiều ghế và kiểm tra lại sơ đồ.

## 3. Khởi động để tập demo trên một máy

Nếu server đang chạy phiên bản cũ, nhấn Ctrl+C trong terminal server. Sau đó thực hiện các lệnh sau từ thư mục gốc dự án.

**Terminal server**

```bash
make
project_root="$PWD"
demo_dir="$(mktemp -d /tmp/it4062-buyer.XXXXXX)"
echo "$demo_dir" > /tmp/it4062-buyer-dir
python3 scripts/buyer_demo_data.py "$demo_dir"
cd "$demo_dir"
"$project_root/bin/server" 43636
```

Kết quả mong đợi có dòng `Buyer demo data is ready in ...` rồi `Ticket server listening on TCP port 43636`. Nếu không truyền cổng, server dùng cổng mặc định 123 và Linux chỉ cho root mở cổng này.

**Terminal client** (từ thư mục gốc dự án)

```bash
./bin/client 127.0.0.1 43636
```

Client báo đã kết nối và hiển thị menu Guest. Từ đây nhập các lệnh bên dưới tại dấu nhắc `tickets>`.

**Terminal quan sát log (nếu cần)**

```bash
tail -f "$(cat /tmp/it4062-buyer-dir)/data/server.log"
```

Các tài khoản Buyer `user`, `user2`, `user3` dùng mật khẩu `Buyer1234`. Manager `user1` dùng `Manager1234`, Admin `admin` dùng `Admin1234`. Có thể nhập mật khẩu trực tiếp trong lệnh hoặc bỏ đối số mật khẩu để client hiện `Password:`. Khi nhập tại prompt, mật khẩu được ẩn trong terminal.

## 4. Test case chính BUYER-01 — Demo đủ các mục chấm điểm

**Tiền điều kiện**

- Server và client đã kết nối.
- Username `buyer_final` chưa tồn tại. Nếu đã chạy demo trước đó, chọn một username mới và sử dụng thống nhất trong các bước đăng ký, đăng nhập.
- Suất #3 còn trống. Nếu đã có lượt đặt, dùng `seats 3` để chọn các ghế khác hoặc hủy lượt đặt cũ qua tài khoản sở hữu.

### Toàn bộ lệnh cần nhập theo thứ tự

```text
register buyer_final Buyer1234
logout
login buyer_final Buyer1234
search "Avatar"
browse genre="hanh dong"
browse location="HCM"
browse time=18:00
browse date=2030-01-15
browse genre="hanh dong" location="Da Nang" date=2030-01-15 time=18:00
showings 2
seats 3
book 3 A1 A2 A3
seats 3
```

### Bước 1 — Đăng ký

```text
register buyer_final Buyer1234
```

**Kết quả mong đợi**

- Server thêm tài khoản với role `BUYER` vào `users.json`.
- Client tương tác gửi tiếp request `LOGIN` và mở màn hình Buyer.
- UI in `Logged in as BUYER (user #...).` và `Account created successfully.`

**Lời trình bày**

> Người dùng đăng ký trên client. Client gửi action REGISTER cùng username và password. Server kiểm tra dữ liệu, bảo đảm username duy nhất rồi lưu tài khoản. Client tự đăng nhập sau khi nhận kết quả thành công.

**Mở code khi được hỏi**

- [ticket_cli.c dòng 345](../src/client/ticket_cli.c#L345) — `fill_data()` xử lý username và password.
- [ticket_auth.c dòng 96](../src/server/ticket_auth.c#L96) — `ticket_register()` gọi `insert_user()` với role `BUYER`. Role được server quyết định.
- [ticket_auth.c dòng 76](../src/server/ticket_auth.c#L76) — kiểm tra username, password và username trùng trước khi tạo JSON object tại dòng 81.
- [ticket_cli.c dòng 807](../src/client/ticket_cli.c#L807) — sau REGISTER thành công trong terminal tương tác, client sử dụng thông tin vừa nhập để gửi LOGIN.

Nếu thầy hỏi tại sao log có hai request sau một lệnh `register`, chỉ dòng 807. REGISTER tạo tài khoản, LOGIN tạo trạng thái đăng nhập của session.

### Bước 2 — Đăng xuất và đăng nhập riêng

```text
logout
login buyer_final Buyer1234
```

**Kết quả mong đợi**

- `logout` đưa UI về Guest.
- `login` mở lại menu Buyer và in ID người dùng.
- Mỗi lệnh tạo một cặp log `RECV`/`SEND`.

**Lời trình bày**

> Server lưu user ID trong TicketSession của từng kết nối TCP. Đăng xuất đặt user ID về 0. Đăng nhập tra username và so sánh mật khẩu với dữ liệu trong users.json, sau đó cập nhật session.

**Mở code khi được hỏi**

- [main.c dòng 33](../src/server/main.c#L33) — mỗi worker tạo `TicketSession session = {0}` riêng.
- [ticket_auth.c dòng 172](../src/server/ticket_auth.c#L172) — lấy thông tin từ request, tìm username và so sánh password tại dòng 193; gán `session->user_id` tại dòng 200.
- [ticket_auth.c dòng 204](../src/server/ticket_auth.c#L204) — logout đặt `session->user_id = 0`.
- [request_handler.c dòng 66](../src/server/request_handler.c#L66) — `authorize()` dùng user ID của session và role hiện tại trong dữ liệu để quyết định quyền.
- [ticket_cli.c dòng 705](../src/client/ticket_cli.c#L705) — cập nhật vai trò hiển thị khi response LOGIN/LOGOUT thành công.

### Bước 3 — Tìm kiếm phim theo tên

```text
search "Avatar"
```

Kết quả dự kiến là `#2 Avatar | vien tuong | 162 min`.

**Lời trình bày**

> Client gửi SEARCH_MOVIES với trường title. Server duyệt movies.json và so khớp tên phim theo chuỗi con, không phân biệt hoa thường. Kết quả trả về gồm movie ID, tên, thể loại và thời lượng.

**Mở code khi được hỏi**

Tại [ticket_catalog.c dòng 54](../src/server/ticket_catalog.c#L54), hàm `ticket_search()` kiểm tra title rồi duyệt mảng `movies`. Điều kiện quan trọng nằm ở dòng 65.

```c
if (ticket_number(movie, "id") <= after ||
    !ticket_case_match(ticket_string(movie, "title"), title, false))
    continue;
```

Tham số `false` dẫn đến nhánh dùng `wcsstr()` trong [ticket_store.c dòng 126](../src/server/ticket_store.c#L126). Vì vậy `search "Ava"` và `search "avatar"` đều tìm được Avatar. Khi không có bản ghi phù hợp, mảng `movies` rỗng và `show_list()` tại [ticket_cli.c dòng 521](../src/client/ticket_cli.c#L521) in `No movies found.`

### Bước 4 — Lọc phim theo thể loại, địa điểm, ngày và giờ

| Lệnh                                                                      | Kết quả dự kiến với dữ liệu hiện có |
| -------------------------------------------------------------------------- | -------------------------------------------- |
| `browse genre="hanh dong"`                                               | Suất #1, #2, #4.                            |
| `browse location="HCM"`                                                  | Suất #3.                                    |
| `browse time=18:00`                                                      | Suất #2, #4.                                |
| `browse date=2030-01-15`                                                 | Suất #2, #3, #4.                            |
| `browse genre="hanh dong" location="Da Nang" date=2030-01-15 time=18:00` | Chỉ suất #4.                               |

**Lời trình bày**

> Server duyệt các suất chiếu, tìm phim theo movie_id, tìm phòng theo theater_id, tìm rạp theo cinema_id và áp dụng các điều kiện lọc. Tất cả điều kiện được kết hợp theo AND. Một suất chỉ được đưa vào kết quả khi thỏa mãn mọi điều kiện người dùng đã nhập.

**Mở code khi được hỏi**

| Giáo viên hỏi                                                 | Vị trí cần mở                                                | Giải thích                                                                                         |
| ---------------------------------------------------------------- | ---------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------- |
| Client đưa tham số `genre="hanh dong"` vào JSON thế nào? | [ticket_cli.c dòng 259](../src/client/ticket_cli.c#L259)         | `put_options()` tách `key=value`, kiểm tra tên trường và thêm giá trị vào JSON data.   |
| Server lấy tên phim và địa điểm từ đâu?                | [ticket_catalog.c dòng 119](../src/server/ticket_catalog.c#L119) | Dùng movie_id, theater_id và cinema_id để tìm các bản ghi liên quan.                         |
| Lọc thể loại ở đâu?                                        | [ticket_catalog.c dòng 127](../src/server/ticket_catalog.c#L127) | Đọc genre từ movie và gọi `ticket_case_match(..., true)`.                                     |
| Lọc địa điểm ở đâu?                                      | [ticket_catalog.c dòng 128](../src/server/ticket_catalog.c#L128) | Đọc location từ cinema và so khớp toàn bộ chuỗi.                                             |
| Lọc ngày ở đâu?                                             | [ticket_catalog.c dòng 129](../src/server/ticket_catalog.c#L129) | Dùng `strncmp()` so sánh 10 ký tự đầu của `starts_at`.                                    |
| Lọc giờ ở đâu?                                              | [ticket_catalog.c dòng 130](../src/server/ticket_catalog.c#L130) | `start + 11` trỏ đến phần HH:MM trong chuỗi thời gian.                                       |
| Kiểm tra ngày không tồn tại ở đâu?                       | [ticket_store.c dòng 78](../src/server/ticket_store.c#L78)       | Kiểm tra tháng, ngày tối đa và năm nhuận.                                                    |
| Kiểm tra giờ sai ở đâu?                                     | [ticket_store.c dòng 94](../src/server/ticket_store.c#L94)       | Giờ từ 0 đến 23, phút từ 0 đến 59.                                                           |
| Tại sao genre lạ trả lỗi?                                    | [ticket_catalog.c dòng 163](../src/server/ticket_catalog.c#L163) | `known_filter()` kiểm tra thể loại và địa điểm có trong danh mục trước khi lọc suất. |

Điều kiện lọc nằm trong `showing_page()`.

```c
if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
    (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
    (filter.date && strncmp(start, filter.date, 10)) ||
    (filter.time && strcmp(start + 11, filter.time)))
    continue;
```

Nếu bất kỳ điều kiện đã nhập nào sai, `continue` bỏ qua suất hiện tại. Chính vì vậy suất được đưa vào kết quả phải thỏa tất cả điều kiện. Dấu `||` trong code dùng để nhận diện trường hợp loại bỏ; logic lựa chọn kết quả tương đương AND.

### Bước 5 — Xem suất chiếu của một phim

```text
showings 2
```

Kết quả là suất #3 của Avatar, tại CGV2, Phong2, HCM, ngày 2030-01-15 lúc 19:30. Movie ID 2 và showing ID 3 là hai ID khác nhau.

**Mở code khi được hỏi** [ticket_catalog.c dòng 169](../src/server/ticket_catalog.c#L169). `ticket_showings()` kiểm tra movie ID tồn tại rồi gọi lại `showing_page()` với điều kiện `.movie_id = movie_id`. Cùng hàm duyệt suất phục vụ cả `browse` và `showings`.

### Bước 6 — Xem sơ đồ ghế trống

```text
seats 3
```

Server trả layout `4x8`, danh sách `booked: []` và thông tin phòng, giờ chiếu. Client dựng 32 ghế từ A1 đến D8.

```text
Screen
 A1  A2  A3  A4  A5  A6  A7  A8
 B1  B2  B3  B4  B5  B6  B7  B8
 C1  C2  C3  C4  C5  C6  C7  C8
 D1  D2  D3  D4  D5  D6  D7  D8
```

**Lời trình bày**

> Số hàng và cột lấy từ theaters.json. Các ghế đã đặt được lấy từ những booking còn hiệu lực của đúng suất chiếu trong bookings.json.

**Mở code khi được hỏi**

- [ticket_booking.c dòng 63](../src/server/ticket_booking.c#L63) — `ticket_get_seats()` tìm suất, sau đó tra theater ID và kích thước phòng ở dòng 67–70.
- [ticket_booking.c dòng 25](../src/server/ticket_booking.c#L25) — `booked_for()` thu thập các mảng ghế của booking có showing ID tương ứng và còn hiệu lực.
- [ticket_booking.c dòng 78](../src/server/ticket_booking.c#L78) — tạo chuỗi layout và object `showing` chứa phòng/giờ.
- [ticket_cli.c dòng 448](../src/client/ticket_cli.c#L448) — `show_seat_map()` dựng mảng ghế trên client, dùng `XX` cho vị trí đã đặt.

### Bước 7 — Đặt nhiều ghế trong một request

```text
book 3 A1 A2 A3
```

- Server kiểm tra suất chiếu, sơ đồ, từng ghế và tình trạng ghế đã được đặt.
- Toàn bộ ba ghế được lưu trong cùng một booking.
- Client in `Booking #2 confirmed.` nếu booking #1 vẫn là lượt đặt duy nhất trước demo. Ghi nhớ booking ID thực tế.

**Mở code khi được hỏi**

Tại [ticket_booking.c dòng 111](../src/server/ticket_booking.c#L111), `ticket_book()` thực hiện theo thứ tự sau.

1. Dòng 113 — kiểm tra showing ID và mảng `seats`.
2. Dòng 128 — kiểm tra số ghế trong giới hạn 1–10.
3. Dòng 133 — kiểm tra định dạng mã ghế và ghế bị lặp.
4. Dòng 144 — tìm suất chiếu, kiểm tra snapshot tại dòng 148.
5. Dòng 152 — từ chối suất đã bắt đầu chiếu.
6. Dòng 159 — kiểm tra từng ghế nằm trong kích thước phòng.
7. Dòng 164 — gọi `check_seats()` để kiểm tra ghế đã được đặt hay chưa.
8. Dòng 175 — tạo JSON booking chỉ sau khi mọi kiểm tra thành công.
9. [ticket_store.c dòng 422](../src/server/ticket_store.c#L422) — `ticket_store_finish()` ghi dữ liệu trước khi handler trả response.

Khi thầy hỏi vì sao một ghế đã có người đặt làm cả lượt thất bại, mở dòng 164–166. Nếu `availability.code` tồn tại, hàm trả lỗi ngay. Dòng tạo booking 175 chưa được thực hiện.

### Bước 8 — Xem lại sơ đồ

```text
seats 3
```

Kết quả là A1, A2 và A3 chuyển thành `XX`, các ghế khác vẫn có mã ghế.

```text
Screen
 XX  XX  XX  A4  A5  A6  A7  A8
 B1  B2  B3  B4  B5  B6  B7  B8
 C1  C2  C3  C4  C5  C6  C7  C8
 D1  D2  D3  D4  D5  D6  D7  D8
```

**Lời trình bày**

> Lượt đặt được lưu thành công vào bookings.json trước khi server gửi OK. Lệnh seats tiếp theo đọc dữ liệu mới, nên sơ đồ phản ánh chính xác trạng thái ghế.

**Mở code khi được hỏi** [ticket_store.c dòng 394](../src/server/ticket_store.c#L394). `ticket_store_open()` khóa dữ liệu và gọi `load_store()` tại dòng 415; lần GET_SEATS sau đó đọc phiên bản bookings.json mới nhất. [ticket_booking.c dòng 73](../src/server/ticket_booking.c#L73) lấy ghế đã đặt từ store vừa mở.

Đến đây đã hoàn thành các chức năng Buyer được tính điểm trong rubric.

## 5. Tất cả chức năng Buyer mở rộng

### Xem rạp và phòng chiếu

| Lệnh                               | Kết quả mong đợi                                          |
| ----------------------------------- | ------------------------------------------------------------- |
| `cinemas`                         | Liệt kê sáu rạp, ID và địa điểm.                     |
| `cinemas after_id=3`              | Rạp #4, #5, #6.                                              |
| `theaters`                        | Liệt kê sáu phòng, rạp, vị trí và kích thước ghế. |
| `theaters cinema_id=2`            | Phòng #2 thuộc CGV2.                                        |
| `theaters after_id=3`             | Phòng #4, #5, #6.                                            |
| `theaters cinema_id=2 after_id=2` | Danh sách rỗng.                                             |

### Lịch sử đặt vé

```text
bookings
```

Lịch sử hiển thị booking ID, tên phim, showing ID, rạp, phòng, địa điểm, giờ chiếu, ghế, thời điểm đặt và trạng thái `CONFIRMED` hoặc `CANCELLED`. Kết quả chỉ chứa booking của user đang đăng nhập.

```text
bookings after_id=1
```

Lấy các booking của tài khoản hiện tại có ID lớn hơn 1. Các danh sách khác cũng hỗ trợ cursor `after_id`.

### Hủy lượt đặt

Thực hiện sau khi đã demo các trường hợp tranh ghế cần booking còn hiệu lực ở phần 6.

```text
bookings
cancel-booking 1
cancel-booking 2
bookings
seats 3
```

- Booking #1 thuộc Buyer `user`, nên tài khoản `buyer_final` nhận `NOT_FOUND` khi thử hủy.
- Booking #2 là ID dự kiến của lượt đặt mới. Nếu server trả ID khác, thay đúng ID đó trong lệnh hủy.
- Hủy toàn bộ ba ghế, giữ bản ghi lịch sử với `status: "CANCELLED"`.
- Lệnh `seats 3` cho thấy ba ghế trở lại trạng thái trống.
- Gửi lại lệnh hủy cùng booking ID vẫn nhận `OK`. Booking khác đang sử dụng các ghế đó tiếp tục giữ nguyên.

### Các thao tác UI

| Lệnh                   | Hành vi                                                 |
| ----------------------- | -------------------------------------------------------- |
| `help`                | Hiển thị cú pháp toàn bộ lệnh theo các vai trò. |
| `clear`               | Làm mới màn hình và menu hiện tại.                |
| `logout`              | Trả về màn hình Guest trên cùng kết nối.         |
| `exit` hoặc `quit` | Kết thúc client và đóng socket.                     |

`help`, `clear`, `exit`, `quit` là các lệnh xử lý tại client, vì vậy chúng không tạo request nghiệp vụ gửi lên server.

## 6. Kịch bản kiểm tra đầu vào sai và ngoại lệ

Các bảng này dùng khi giáo viên muốn thử ngoài kịch bản chính. Phần ghi chú chỉ rõ điều kiện để kết quả có thể lặp lại.

### 6.1. Tài khoản và session

Thử từ menu Guest. Nếu đang đăng nhập, chạy `logout` trước.

| ID      | Lệnh                                                            | Kết quả mong đợi                                               | Vị trí code và nguyên nhân                                                                                                                                                                               |
| ------- | ---------------------------------------------------------------- | ------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| AUTH-01 | `cinemas`                                                      | `NOT_LOGGED_IN` vì chưa đăng nhập.                          | [authorize():68](../src/server/request_handler.c#L68) phát hiện `session->user_id == 0` và action không cho Guest. In `NOT_LOGGED_IN: Log in to use this action.`                                      |
| AUTH-02 | `register ab Buyer1234`                                        | `INVALID_REQUEST`, username quá ngắn.                          | [valid_username():9](../src/server/ticket_auth.c#L9) kiểm tra độ dài 3–20. [insert_user():76](../src/server/ticket_auth.c#L76) trả INVALID_REQUEST trước khi thêm user.                                |
| AUTH-03 | `register bad-name Buyer1234`                                  | `INVALID_REQUEST`, username chứa ký tự ngoài tập cho phép. | [valid_username():13](../src/server/ticket_auth.c#L13) dùng `strspn()` để kiểm tra từng ký tự thuộc tập chữ, số, gạch dưới. Dấu `-` không thuộc tập đó.                                |
| AUTH-04 | `register final_bad 123`                                       | `INVALID_REQUEST`, mật khẩu quá ngắn.                        | [valid_password():16](../src/server/ticket_auth.c#L16) gọi `ticket_valid_text(password, 6, 32)`. Mật khẩu `123` chỉ có ba ký tự nên bị từ chối.                                                 |
| AUTH-05 | `register final_bad "123 456"`                                 | `INVALID_REQUEST`, mật khẩu có khoảng trắng.                | [valid_password():28](../src/server/ticket_auth.c#L28) dùng `iswspace()` và một số mã khoảng trắng Unicode. Chuỗi có dấu cách bị từ chối.                                                      |
| AUTH-06 | `register buyer_final Buyer1234`                               | `USERNAME_TAKEN` nếu đã đăng ký ở BUYER-01.               | [insert_user():78](../src/server/ticket_auth.c#L78) gọi `find_username()`, thấy bản ghi đã tồn tại nên trả `USERNAME_TAKEN: That username already exists.`                                        |
| AUTH-07 | `login buyer_final Wrong123`                                   | `INVALID_CREDENTIALS`.                                           | [ticket_login():193](../src/server/ticket_auth.c#L193) dùng `strcmp()` so sánh mật khẩu nhập với trường `password` đã lưu. In `INVALID_CREDENTIALS: Invalid username or password.`            |
| AUTH-08 | `login nobody_test Buyer1234`                                  | `INVALID_CREDENTIALS`, tài khoản chưa tồn tại.              | [ticket_login():187](../src/server/ticket_auth.c#L187) tra username và nhận NULL. Trả cùng mã lỗi với sai mật khẩu.                                                                                   |
| AUTH-09 | `login buyer_final Buyer1234`                                  | `OK`, chuyển sang Buyer.                                        | [ticket_login():200](../src/server/ticket_auth.c#L200) gán user ID vào session. [exchange():705](../src/client/ticket_cli.c#L705) cập nhật vai trò và dựng menu Buyer từ response.                      |
| AUTH-10 | `login buyer_final Buyer1234` lần nữa khi đang đăng nhập | `PERMISSION_DENIED`, LOGIN dành cho Guest.                      | [actions[]:23](../src/server/request_handler.c#L23) chỉ cấp LOGIN cho Guest. [authorize():80](../src/server/request_handler.c#L80) so sánh quyền thực tế với bitmask của action.                        |
| AUTH-11 | `add-movie "Test" "Action" 120 "Test"` khi là Buyer           | `PERMISSION_DENIED`.                                             | [actions[]:34](../src/server/request_handler.c#L34) quy định ADD_MOVIE dành cho Manager. [authorize():80](../src/server/request_handler.c#L80) trả `PERMISSION_DENIED: Your role cannot use this action.` |
| AUTH-12 | `create-user another_user ADMIN Buyer1234` khi là Buyer       | `PERMISSION_DENIED`.                                             | [actions[]:37](../src/server/request_handler.c#L37) quy định CREATE_USER dành cho Admin. Handler từ chối trước khi gọi hàm nghiệp vụ.                                                               |
| AUTH-13 | Từ một client Guest, `login user3 Wrong123` năm lần rồi `login user3 Buyer1234` | Năm lần đầu `INVALID_CREDENTIALS`. Lần thứ sáu `TOO_MANY_ATTEMPTS` dù mật khẩu đúng. | [login_wait()](../src/server/ticket_auth.c) đếm lần sai theo cặp địa chỉ IP và username. Sau 5 lần sai, server từ chối trong 30 giây kể từ lần sai cuối. Đăng nhập thành công xóa bộ đếm. |

Username dài 3–20 ký tự, gồm chữ cái ASCII, chữ số và dấu gạch dưới. Mật khẩu dài 6–32 ký tự, không chứa khoảng trắng hoặc ký tự điều khiển. Khi tự đăng ký, role được server gán là `BUYER`.

### 6.2. Tìm kiếm, lọc và danh sách

Tiếp tục trong phiên Buyer.

| ID      | Lệnh                                           | Kết quả mong đợi                                                                | Vị trí code và nguyên nhân                                                                                                                                                                                                                         |
| ------- | ----------------------------------------------- | ----------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| FIND-01 | `search "avatar"`                             | Tìm thấy Avatar, so khớp không phân biệt hoa thường.                        | [ticket_search():65](../src/server/ticket_catalog.c#L65) gọi [ticket_case_match():121](../src/server/ticket_store.c#L121) để chuyển các ký tự về chữ thường trước khi so khớp.                                                              |
| FIND-02 | `search "Ava"`                                | Tìm thấy Avatar, so khớp chuỗi con.                                             | [ticket_search():65](../src/server/ticket_catalog.c#L65) truyền `exact=false`. [ticket_case_match():126](../src/server/ticket_store.c#L126) dùng `wcsstr()` tìm chuỗi con.                                                                        |
| FIND-03 | `search "khong ton tai"`                      | `No movies found.` với status `OK`.                                            | [ticket_search():63](../src/server/ticket_catalog.c#L63) bỏ qua các tên không khớp. [ticket_search():76](../src/server/ticket_catalog.c#L76) trả mảng rỗng với OK. [show_list():521](../src/client/ticket_cli.c#L521) in `No movies found.`     |
| FIND-04 | `search ""`                                   | `INVALID_REQUEST`.                                                                | [ticket_search():58](../src/server/ticket_catalog.c#L58) yêu cầu độ dài tiêu đề 1–100. In `INVALID_REQUEST: Expected a title of 1–100 characters and an optional positive after_id.`                                                         |
| FIND-05 | `search "Avatar" after_id=2`                  | Danh sách rỗng vì Avatar có ID 2.                                               | [ticket_search():65](../src/server/ticket_catalog.c#L65) bỏ qua bản ghi có `id <= after`. Avatar có ID 2 nên trang sau rỗng.                                                                                                                     |
| FIND-06 | `browse`                                      | Tất cả sáu suất chiếu.                                                         | [optional_filter():79](../src/server/ticket_catalog.c#L79) cho phép trường tùy chọn bị bỏ qua; [showing_page():127](../src/server/ticket_catalog.c#L127) chỉ kiểm tra điều kiện đã nhập.                                                   |
| FIND-07 | `browse genre="HANH DONG"`                    | Kết quả tương đương `genre="hanh dong"`.                                   | [showing_page():127](../src/server/ticket_catalog.c#L127) dùng `ticket_case_match(..., true)` đối với genre. [ticket_case_match():121](../src/server/ticket_store.c#L121) chuẩn hóa hoa/thường.                                                 |
| FIND-08 | `browse genre="hanh dong" location="HCM"`     | `No showings found.` vì điều kiện hợp lệ nhưng không có suất phù hợp. | [ticket_browse():163](../src/server/ticket_catalog.c#L163) xác nhận genre và location đều tồn tại. [showing_page():127](../src/server/ticket_catalog.c#L127) bỏ qua suất không thỏa mọi điều kiện; mảng kết quả rỗng có status OK.    |
| FIND-09 | `browse genre="abc"`                          | `INVALID_FILTER`, thể loại chưa có trong danh mục.                           | [known_filter():89](../src/server/ticket_catalog.c#L89) duyệt các thể loại trong movies.json. [ticket_browse():163](../src/server/ticket_catalog.c#L163) trả `INVALID_FILTER: Unknown genre or cinema location.`                                   |
| FIND-10 | `browse location="Unknown"`                   | `INVALID_FILTER`, địa điểm chưa có trong danh mục.                         | [ticket_browse():164](../src/server/ticket_catalog.c#L164) tìm location trong cinemas.json, không có bản ghi phù hợp nên trả cùng mã lỗi.                                                                                                     |
| FIND-11 | `browse time=25:00`                           | `INVALID_FILTER`, giờ sai phạm vi.                                              | [ticket_valid_time():100](../src/server/ticket_store.c#L100) yêu cầu giờ nhỏ hơn 24 và phút nhỏ hơn 60. [ticket_browse():159](../src/server/ticket_catalog.c#L159) trả INVALID_FILTER.                                                            |
| FIND-12 | `browse time=9:30`                            | `INVALID_FILTER`, phải đúng định dạng HH:MM.                                | [ticket_valid_time():96](../src/server/ticket_store.c#L96) yêu cầu đúng năm ký tự và dấu hai chấm tại vị trí 2. `9:30` có bốn ký tự.                                                                                                  |
| FIND-13 | `browse date=2030-02-30`                      | `INVALID_FILTER`, ngày không tồn tại.                                         | [ticket_valid_date():80](../src/server/ticket_store.c#L80) kiểm tra tháng, số ngày và năm nhuận. Tháng 2 năm 2030 có 28 ngày nên ngày 30 bị loại.                                                                                         |
| FIND-14 | `browse date=2030-01-16`                      | Suất #5 và #6.                                                                    | [showing_page():129](../src/server/ticket_catalog.c#L129) so sánh 10 ký tự đầu của starts_at với ngày cần lọc.                                                                                                                                 |
| FIND-15 | `browse genre="hành động"`                 | `INVALID_FILTER` với dữ liệu hiện tại do thể loại lưu là `hanh dong`.  | [ticket_case_match():126](../src/server/ticket_store.c#L126) chỉ chuẩn hóa hoa/thường rồi so khớp `wcscmp()`. `hành động` và `hanh dong` khác dấu nên [ticket_browse():163](../src/server/ticket_catalog.c#L163) trả INVALID_FILTER. |
| FIND-16 | `browse genre="hanh dong" genre="vien tuong"` | `Usage: ...` tại client do lặp trường.                                        | [put_options():259](../src/client/ticket_cli.c#L259) kiểm tra `ticket_field(data,key)` để ngăn trùng tham số. [client_main_loop():797](../src/client/ticket_cli.c#L797) in Usage tại client.                                                     |
| FIND-17 | `browse abc=x`                                | `Usage: ...` tại client do tên tham số không hợp lệ.                        | [put_options():259](../src/client/ticket_cli.c#L259) chỉ chấp nhận tên trường trong danh sách được truyền từ `fill_data()`. `abc` bị từ chối trước khi gửi.                                                                        |
| FIND-18 | `showings 999`                                | `NOT_FOUND`, phim không tồn tại.                                               | [ticket_showings():175](../src/server/ticket_catalog.c#L175) gọi `ticket_find()` trong movies. In `NOT_FOUND: Movie not found.`                                                                                                                     |
| FIND-19 | `theaters cinema_id=999`                      | `NOT_FOUND`, rạp không tồn tại.                                               | [ticket_theaters():211](../src/server/ticket_catalog.c#L211) kiểm tra cinema_id có tồn tại. In `NOT_FOUND: Cinema not found.`                                                                                                                      |
| FIND-20 | `cinemas after_id=0`                          | `Usage: ...` tại client, cursor phải dương.                                   | [put_id():247](../src/client/ticket_cli.c#L247) chỉ nhận số nguyên dương, số 0 bị từ chối trước khi đóng gói request.                                                                                                                     |
| FIND-21 | `search`                                      | `Usage: ...` tại client, thiếu title.                                           | [fill_data():354](../src/client/ticket_cli.c#L354) kiểm tra số lượng tham số của search. Thiếu title nên trả Usage.                                                                                                                             |

Tìm kiếm title theo chuỗi con. Bộ lọc genre và location so khớp toàn bộ nội dung; cả hai cơ chế đều không phân biệt chữ hoa/thường và vẫn phân biệt dấu tiếng Việt. Ngày và giờ so khớp chính xác.

### 6.3. Sơ đồ và đặt ghế

Các ca BOOK-01 đến BOOK-08 chạy sau bước 8 của BUYER-01, trước khi hủy booking có A1, A2, A3 trong suất #3.

| ID      | Lệnh                                       | Kết quả mong đợi                                   | Vị trí code và nguyên nhân                                                                                                                                                                                                                   |
| ------- | ------------------------------------------- | ------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| BOOK-01 | `book 3 A1`                               | `SEAT_UNAVAILABLE`, A1 đã được đặt.           | [check_seats():97](../src/server/ticket_booking.c#L97) duyệt ghế đã đặt. In `SEAT_UNAVAILABLE: Seat A1 is already booked.`                                                                                                                 |
| BOOK-02 | `book 3 A4 A2`                            | `SEAT_UNAVAILABLE`, A4 vẫn trống.                  | [ticket_book():164](../src/server/ticket_booking.c#L164) kiểm tra toàn bộ danh sách trước bước [tạo booking:175](../src/server/ticket_booking.c#L175). In lỗi `SEAT_UNAVAILABLE: Seat A2 is already booked.`; A4 chưa được ghi.     |
| BOOK-03 | `seats 3`                                 | Chỉ A1, A2, A3 là `XX`; A4 còn trống.            | [booked_for():25](../src/server/ticket_booking.c#L25) chỉ thu thập ghế từ booking còn hiệu lực. [show_seat_map():448](../src/client/ticket_cli.c#L448) dựng lại sơ đồ nên A4 vẫn hiển thị trống.                                   |
| BOOK-04 | `book 3 B1 B1`                            | `INVALID_REQUEST`, lặp ghế.                        | [ticket_book():137](../src/server/ticket_booking.c#L137) so sánh ghế mới với những ghế trước đó của cùng lượt. In `INVALID_REQUEST: Select each seat only once.`                                                                   |
| BOOK-05 | `book 3 E1`                               | `INVALID_REQUEST`, phòng chỉ có bốn hàng A–D.  | [ticket_book():159](../src/server/ticket_booking.c#L159) kiểm tra `seats[i][0] - 'A' >= rows`. E nằm ngoài bốn hàng. In `INVALID_REQUEST: At least one seat is outside the theater layout.`                                               |
| BOOK-06 | `book 3 A99`                              | `INVALID_REQUEST`, phòng chỉ có tám cột.        | [ticket_book():160](../src/server/ticket_booking.c#L160) kiểm tra số cột 99 lớn hơn 8. In cùng thông báo ghế nằm ngoài sơ đồ.                                                                                                        |
| BOOK-07 | `book 3 A0`                               | `INVALID_REQUEST`, mã ghế sai.                     | [seat_column():7](../src/server/ticket_booking.c#L7) yêu cầu chữ số đầu từ 1 đến 9. [ticket_book():135](../src/server/ticket_booking.c#L135) trả `INVALID_REQUEST: Seat labels must start with a row letter followed by a seat number.` |
| BOOK-08 | `book 3 AA`                               | `INVALID_REQUEST`, mã ghế sai.                     | [seat_column():7](../src/server/ticket_booking.c#L7) kiểm tra ký tự thứ hai phải là số. `AA` sai mã ghế và trả INVALID_REQUEST.                                                                                                       |
| BOOK-09 | `book 999 A1`                             | `NOT_FOUND`, suất không tồn tại.                 | [ticket_book():144](../src/server/ticket_booking.c#L144) tra showing ID 999 và không tìm thấy. In `NOT_FOUND: Showing not found.`                                                                                                            |
| BOOK-10 | `seats 999`                               | `NOT_FOUND`.                                         | [ticket_get_seats():63](../src/server/ticket_booking.c#L63) kiểm tra sự tồn tại của suất. In `NOT_FOUND: Showing not found.`                                                                                                               |
| BOOK-11 | `book 0 A1`                               | `Usage: ...` tại client, ID không hợp lệ.        | [put_id():247](../src/client/ticket_cli.c#L247) từ chối ID bằng 0. Client in Usage, chưa gọi `exchange()`.                                                                                                                                  |
| BOOK-12 | `book 3`                                  | `Usage: ...` tại client, thiếu ghế.               | [put_seats():322](../src/client/ticket_cli.c#L322) yêu cầu ít nhất hai tham số (showing ID và một ghế). Thiếu ghế nên client in Usage.                                                                                                  |
| BOOK-13 | `book 3 A1 A2 A3 A4 A5 A6 A7 A8 B1 B2 B3` | `Usage: ...` tại client, vượt giới hạn 10 ghế. | [put_seats():322](../src/client/ticket_cli.c#L322) giới hạn 10 ghế. Server còn kiểm tra riêng tại [ticket_book():128](../src/server/ticket_booking.c#L128) nếu nhận request JSON trực tiếp.                                              |
| BOOK-14 | `book 2 B5`                               | Đặt một ghế của suất #2 nếu B5 còn trống.     | [ticket_book():175](../src/server/ticket_booking.c#L175) tạo một record chứa ghế B5 nếu kiểm tra hợp lệ. Mã booking được cấp qua `ticket_append()`.                                                                                 |
| BOOK-15 | `book 1 B1` | `SHOWING_STARTED`, suất #1 chiếu năm 1999. | [ticket_book():152](../src/server/ticket_booking.c#L152) gọi `ticket_start_passed()` để so giờ chiếu với giờ máy server. In `SHOWING_STARTED: This showing has already started. Choose a later showing.` |

Ở BOOK-02, A4 đứng trước ghế A2 trong danh sách yêu cầu nhưng vẫn không bị chiếm. Đây là ca quan trọng để chứng minh tính toàn vẹn của lượt đặt nhiều ghế.

### 6.4. Lịch sử và hủy vé

| ID        | Lệnh hoặc thao tác                            | Kết quả mong đợi                                          | Vị trí code và nguyên nhân                                                                                                                                                                                                                          |
| --------- | ------------------------------------------------ | ------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| CANCEL-01 | `bookings` ở tài khoản mới chưa đặt vé | `No bookings found.`                                        | [ticket_bookings():249](../src/server/ticket_catalog.c#L249) bỏ qua booking có user_id khác session. Mảng rỗng dẫn đến [show_list():521](../src/client/ticket_cli.c#L521) in `No bookings found.`                                                |
| CANCEL-02 | `bookings` sau BUYER-01                        | Lượt đặt của tài khoản có trạng thái `CONFIRMED`. | [ticket_bookings():266](../src/server/ticket_catalog.c#L266) kết hợp dữ liệu booking với tên phim, phòng, giờ và ghế. UI hiển thị status `CONFIRMED`.                                                                                       |
| CANCEL-03 | `cancel-booking 1` từ `buyer_final`         | `NOT_FOUND`, lượt đặt thuộc tài khoản khác.         | [ticket_cancel_booking():192](../src/server/ticket_booking.c#L192) đối chiếu `booking.user_id` với `session.user_id`. In `NOT_FOUND: Booking not found.`                                                                                        |
| CANCEL-04 | `cancel-booking 999`                           | `NOT_FOUND`, lượt đặt không tồn tại.                 | [ticket_cancel_booking():192](../src/server/ticket_booking.c#L192) tra booking #999 và nhận NULL, trả cùng mã lỗi.                                                                                                                                  |
| CANCEL-05 | `cancel-booking 0`                             | `Usage: ...` tại client.                                   | [put_id():247](../src/client/ticket_cli.c#L247) từ chối booking ID bằng 0; client in Usage.                                                                                                                                                            |
| CANCEL-06 | Hủy booking của mình bằng ID thực tế       | `Booking #... cancelled.`                                   | [ticket_cancel_booking():205](../src/server/ticket_booking.c#L205) lưu snapshot lịch, đặt status `CANCELLED`, đánh dấu collection bookings cần ghi. [ticket_store_finish():422](../src/server/ticket_store.c#L422) ghi file trước response OK. |
| CANCEL-07 | `bookings` sau khi hủy                        | Trạng thái `CANCELLED`.                                   | [ticket_bookings():255](../src/server/ticket_catalog.c#L255) đọc trạng thái hủy, lấy thông tin phòng/giờ đã lưu và trả status CANCELLED.                                                                                                    |
| CANCEL-08 | `seats 3` sau khi hủy lượt ở suất #3      | Các ghế của lượt hủy được giải phóng.              | [booked_for():31](../src/server/ticket_booking.c#L31) bỏ qua booking đã hủy, nên các ghế đó còn trống nếu chưa được đặt lại.                                                                                                           |
| CANCEL-09 | Gửi lại lệnh hủy cùng booking ID            | Thành công, thao tác idempotent.                           | [ticket_cancel_booking():195](../src/server/ticket_booking.c#L195) gặp booking đã hủy thì trả OK và booking ID ngay, không thay đổi trạng thái lần nữa.                                                                                     |
| CANCEL-10 | Buyer khác đặt lại ghế vừa được hủy    | Thành công nếu ghế còn trống, tạo booking ID mới.     | [booked_for():31](../src/server/ticket_booking.c#L31) không tính lượt đã hủy vào danh sách ghế đã đặt. [ticket_append():219](../src/server/ticket_store.c#L219) cấp ID mới cho lượt đặt lại.                                          |
| CANCEL-11 | Đăng nhập `user` rồi `cancel-booking 1` | `SHOWING_STARTED`, suất #1 đã chiếu. | [ticket_cancel_booking()](../src/server/ticket_booking.c) kiểm tra chủ lượt đặt trước, sau đó từ chối hủy khi suất đã bắt đầu. Lượt đặt vẫn là `CONFIRMED`. |

### 6.5. Lệnh CLI sai và log

```text
abcd
search "Avatar
book 3
```

- `abcd` trả `Unknown command. Type help for usage.`
- Dấu ngoặc kép chưa đóng trả `Invalid quoting or too many arguments. Type help for usage.`
- `book 3` trả cú pháp `Usage: book SHOWING_ID SEAT [SEAT ...]`.

Client phát hiện các lỗi này trước khi gửi request. Chúng xuất hiện trên màn hình client. Với một request JSON có action lạ được gửi trực tiếp qua socket, server sẽ trả `UNKNOWN_ACTION` và ghi được cặp nhận/gửi.

**Mở code khi thầy yêu cầu giải thích**

- [ticket_cli.c dòng 209](../src/client/ticket_cli.c#L209) — `split_words()` tách chuỗi nhập thành `words[]`, xử lý dấu ngoặc kép và trả lỗi khi ngoặc chưa đóng.
- [ticket_cli.c dòng 46](../src/client/ticket_cli.c#L46) — bảng `commands[]` chứa tên lệnh, action giao thức, cú pháp, quyền hiển thị.
- [ticket_cli.c dòng 198](../src/client/ticket_cli.c#L198) — `find_command()` dùng `strcasecmp()` để tìm lệnh theo tên.
- [ticket_cli.c dòng 788](../src/client/ticket_cli.c#L788) — nếu không tìm thấy lệnh thì `puts("Unknown command. Type help for usage.")`, sau đó `continue` quay lại vòng nhập lệnh.
- [ticket_cli.c dòng 795](../src/client/ticket_cli.c#L795) — `fill_data()` thất bại thì client hiển thị `Usage`, giải phóng object data và tiếp tục nhập lệnh.
- [ticket_cli.c dòng 805](../src/client/ticket_cli.c#L805) — chỉ gọi `exchange()` sau khi tìm thấy lệnh và tham số hợp lệ ở phía client.

> Khi em nhập `book 3 A1 A2`, words[0] là book, words[1] là 3, words[2] và words[3] là danh sách ghế. Client ánh xạ book thành BOOK_TICKETS. Nếu words[0] là lệnh không có trong bảng, chương trình báo lỗi ngay và vòng lặp chưa đến đoạn gửi socket.

### 6.6. Ngoại lệ ở tầng giao thức và kết nối TCP

Các ca sau giúp trả lời khi thầy hỏi server có xử lý được request sai trực tiếp hay sự cố mạng hay không. Chúng được kiểm tra bằng các ca tích hợp trong `tests/ticket_booking_test.py`.

| Ca                                                                               | Kết quả                                                                         | Đoạn code cần mở và lý do                                                                                                                                                                                                                                                       |
| -------------------------------------------------------------------------------- | --------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| JSON hỏng, trường `id` thiếu hoặc sai kiểu, `data` không phải object | `INVALID_REQUEST`; `id: null` nếu không có ID hợp lệ.                    | [ticket_protocol.c dòng 254](../src/common/ticket_protocol.c#L254) kiểm tra JSON object UTF-8; [request_handler.c dòng 158](../src/server/request_handler.c#L158) kiểm tra envelope.                                                                                                  |
| JSON hợp lệ nhưng action lạ                                                  | `UNKNOWN_ACTION: Unknown action.`                                               | [request_handler.c dòng 44](../src/server/request_handler.c#L44) tra bảng action, dòng 160–161 trả lỗi khi không tìm thấy.                                                                                                                                                    |
| Dòng JSON dài hơn 4096 byte gồm LF                                           | `MESSAGE_TOO_LARGE`.                                                            | [ticket_protocol.c dòng 119](../src/common/ticket_protocol.c#L119) phát hiện vượt bộ đệm, tiếp tục đọc đến LF; [main.c dòng 61](../src/server/main.c#L61) chọn `ticket_reject_large_request()` tại [request_handler.c dòng 179](../src/server/request_handler.c#L179). |
| JSON bị TCP chia ra nhiều lần recv                                            | Server đợi đủ dòng rồi xử lý đúng một request.                         | [ticket_protocol.c dòng 82](../src/common/ticket_protocol.c#L82) nạp byte vào `pending`, dòng 112 tìm LF, giữ offset và length để tiếp tục đọc.                                                                                                                          |
| Hai JSON cùng đến trong một lần recv                                        | Hai response có đúng ID và thứ tự.                                          | `ticket_read_line()` giữ phần byte dư sau LF. Vòng `client_worker()` tại [main.c dòng 49](../src/server/main.c#L49) đọc message tiếp theo.                                                                                                                                |
| Client gửi một phần message rồi đóng kết nối                             | Worker kết thúc, log DISCONNECT.                                                | [ticket_protocol.c dòng 104](../src/common/ticket_protocol.c#L104) nhận `recv() == 0`; [main.c dòng 68](../src/server/main.c#L68) ghi log và đóng socket.                                                                                                                         |
| Server không đọc được hoặc không ghi được dữ liệu                   | `INTERNAL_ERROR`.                                                               | [ticket_store.c dòng 415](../src/server/ticket_store.c#L415) kiểm tra `load_store()`; dòng 432–434 đổi kết quả sang lỗi nếu ghi thất bại.                                                                                                                                |
| Client gửi yêu cầu đặt ghế rồi mất kết nối trước response            | Lượt đặt có thể đã lưu; khi kết nối lại dùng `bookings` kiểm tra. | [request_handler.c dòng 171](../src/server/request_handler.c#L171) hoàn tất lưu trữ trước `send_result()` dòng 176.                                                                                                                                                          |
| Client nhận response sai ID, status hoặc schema                                | `Invalid reply from the server.` và kết thúc CLI với mã lỗi.              | [ticket_cli.c dòng 691](../src/client/ticket_cli.c#L691) kiểm tra response; [ticket_cli.c dòng 817](../src/client/ticket_cli.c#L817) dừng vòng lặp nếu exchange thất bại.                                                                                                      |
| Kết nối đến port chưa có server                                            | `Connection failed`, tiến trình client thoát lỗi.                           | [client/main.c dòng 60](../src/client/main.c#L60) kiểm tra kết quả `connect()`.                                                                                                                                                                                                  |

Nếu cần thử trực tiếp một message lỗi mà CLI thông thường không tạo được, mở terminal riêng trong khi server đang chạy và nhập `nc 127.0.0.1 43636`. Gửi từng dòng rồi nhấn Enter.

```json
{"id":1,"action":"UNKNOWN_TEST","data":{}}
{"id":2,"action":"LIST_CINEMAS","data":{}}
{"id":3,"action":"LOGIN","data":"wrong-type"}
```

Các response lần lượt có code `UNKNOWN_ACTION`, `NOT_LOGGED_IN` và `INVALID_REQUEST`. Sau khi kiểm tra, nhấn Ctrl+C để đóng kết nối thử.

### 6.7. Câu trả lời khi thầy hỏi về mã lỗi

> Em chia kiểm tra thành hai bước. Client kiểm tra cú pháp câu lệnh trước khi gửi. Server kiểm tra JSON, quyền, dữ liệu đầu vào và tính hợp lệ nghiệp vụ. Lỗi được tạo bởi `ticket_error()` hoặc `ticket_invalid()`, sau đó `send_result()` đóng gói mã lỗi và nội dung lỗi vào response JSON. CLI nhận response và hiển thị mã lỗi kèm thông điệp.

Mở [ticket_store.c dòng 23](../src/server/ticket_store.c#L23) (hàm tạo error), [request_handler.c dòng 85](../src/server/request_handler.c#L85) (tạo JSON response có status ERROR) và [ticket_cli.c dòng 730](../src/client/ticket_cli.c#L730) (in `CODE: Message`). Đây là điểm nối giữa lỗi nghiệp vụ trong từng module và thông báo người dùng nhìn thấy.

## 7. Test đồng thời giữa nhiều Buyer

### RACE-01 — Hai người tranh cùng ghế

Mở hai client. Client A đăng nhập `buyer_final`. Client B đăng ký `buyer_final2` hoặc đăng nhập Buyer khác.

```text
register buyer_final2 Buyer1234
```

Cả hai client chạy `seats 4` để xem trước sơ đồ. Chọn các ghế B1, B2, B3 còn trống.

| Client A         | Client B         |
| ---------------- | ---------------- |
| `book 4 B1 B2` | `book 4 B2 B3` |

Gửi hai lệnh gần như đồng thời.

**Kết quả mong đợi**

- Một client nhận `Booking #... confirmed.`; client còn lại nhận `SEAT_UNAVAILABLE`.
- `seats 4` chỉ hiện hai ghế của lượt thắng là `XX`.
- Nếu client A thắng, B3 vẫn trống. Nếu client B thắng, B1 vẫn trống.
- Hai client đăng nhập và đặt ghế độc lập trên hai socket; có các `fd` khác nhau trong log.

**Lời trình bày**

> Server dùng một worker thread cho mỗi kết nối, đồng thời giữ mutex trong toàn bộ vùng đọc–kiểm tra–ghi dữ liệu. Yêu cầu thắng lưu ghế trước khi giải phóng khóa. Yêu cầu còn lại đọc phiên bản mới nhất của bookings.json, kiểm tra lại ghế và nhận được trạng thái đã đặt. Không có hai booking còn hiệu lực cùng chiếm một ghế của một suất.

**Mở code khi được hỏi tại sao mutex giải quyết việc tranh ghế**

Mở [ticket_store.c dòng 397](../src/server/ticket_store.c#L397) và chỉ `pthread_mutex_lock(&store_mutex)`. Sau đó mở [request_handler.c dòng 163](../src/server/request_handler.c#L163), lần theo `ticket_store_open()` → `authorize()` → `action->handle()` → `ticket_store_finish()`. Cuối cùng mở [ticket_store.c dòng 422](../src/server/ticket_store.c#L422), chỉ bước ghi và `close_store()`.

```c
pthread_mutex_lock(&store_mutex);
```

Một worker giữ mutex trong toàn bộ giao dịch. Worker khác phải chờ và chỉ đọc dữ liệu sau khi lượt trước hoàn tất. Nếu thầy hỏi có khóa riêng khi ghi log không, mở [utils.c dòng 8](../src/common/utils.c#L8), đây là mutex khác dùng để bảo vệ các dòng log.

### RACE-02 — Hai người đặt hai ghế khác nhau

Trên cùng suất #4, chọn hai ghế còn trống.

| Client A      | Client B      |
| ------------- | ------------- |
| `book 4 C1` | `book 4 C2` |

Cả hai được xác nhận. Mutex tuần tự hóa các giao dịch, mỗi người vẫn đặt được ghế khác nhau.

### RACE-03 — Manager đổi lịch sau khi Buyer mở sơ đồ

Sử dụng suất #5 (Inside Out) khi chưa có booking `CONFIRMED`.

1. Buyer chạy `seats 5`, ghi nhận giờ 2030-01-16 16:00.
2. Manager mở client riêng, đăng nhập `user1` (mật khẩu `Manager1234`) và chạy `update-showing 5 starts_at="2030-01-16 17:00"`.
3. Buyer chạy `book 5 A1`, nhận `SHOWING_CHANGED`.
4. Buyer chạy `seats 5` lần nữa, nhìn thấy giờ mới.
5. Buyer chạy `book 5 A1`, nhận mã đặt chỗ nếu ghế trống.

CLI giữ `theater_id` và `starts_at` từ `GET_SEATS`. Khi đặt ghế, CLI gửi kèm `expected_showing`. Server so sánh với lịch hiện tại để phát hiện sơ đồ cũ.

**Mở code khi được hỏi**

- [ticket_booking.c dòng 80](../src/server/ticket_booking.c#L80) — server đưa snapshot phòng và giờ vào response GET_SEATS.
- [ticket_cli.c dòng 716](../src/client/ticket_cli.c#L716) — client ghi nhớ snapshot theo showing ID.
- [ticket_cli.c dòng 651](../src/client/ticket_cli.c#L651) — khi `book`, client lấy snapshot đã lưu và gửi `expected_showing`.
- [ticket_booking.c dòng 148](../src/server/ticket_booking.c#L148) — server phát hiện phòng hoặc giờ khác, trả `SHOWING_CHANGED`.
- [ticket_catalog.c dòng 439](../src/server/ticket_catalog.c#L439) — Manager sửa suất mà còn booking đã xác nhận sẽ bị từ chối với `SHOWING_HAS_BOOKINGS`.

Nếu đặt vé trước khi Manager sửa lịch, Manager nhận `SHOWING_HAS_BOOKINGS`. Khi tất cả booking của suất đã bị hủy, Manager có thể sửa phòng hoặc giờ nếu lịch mới hợp lệ.

## 8. Giao thức Buyer và Guest

Client–server sử dụng TCP và JSON Lines UTF-8. Mỗi message chứa một JSON object trên một dòng, kết thúc bằng LF (`\n`), tối đa 4096 byte tính cả LF.

### 8.1. Cấu trúc message

Request chung

```json
{"id":1,"action":"SEARCH_MOVIES","data":{"title":"Avatar"}}
```

Response thành công

```json
{"id":1,"status":"OK","data":{"movies":[{"id":2,"title":"Avatar","genre":"vien tuong","duration":162}]}}
```

Response lỗi

```json
{"id":1,"status":"ERROR","error":{"code":"INVALID_REQUEST","message":"Expected a title of 1–100 characters and an optional positive after_id."}}
```

`id` là request ID do client cấp từ 1 đến `INT_MAX`, được lặp lại trong response để đối chiếu. `action` phân biệt hoa thường. `data` luôn là object JSON. Nếu không trích được ID hợp lệ hoặc dòng vượt kích thước quy định, response lỗi dùng `id: null`.

### 8.2. Toàn bộ các action liên quan đến Buyer

| Action             | Lệnh CLI                                                                             | Quyền            | Dữ liệu request                                          | Dữ liệu thành công                         |
| ------------------ | ------------------------------------------------------------------------------------- | ----------------- | ---------------------------------------------------------- | ---------------------------------------------- |
| `REGISTER`       | `register USER [PASSWORD]`                                                          | Guest             | `username`, `password`                                 | `user_id`                                    |
| `LOGIN`          | `login USER [PASSWORD]`                                                             | Guest             | `username`, `password`                                 | `user_id`, `role`                          |
| `LOGOUT`         | `logout`                                                                            | Đã đăng nhập | `{}`                                                     | `{}`                                         |
| `LIST_CINEMAS`   | `cinemas [after_id=ID]`                                                             | Đã đăng nhập | `after_id` tùy chọn                                    | `cinemas`, `next_after_id` nếu còn trang |
| `LIST_THEATERS`  | `theaters [cinema_id=ID] [after_id=ID]`                                             | Đã đăng nhập | `cinema_id`, `after_id` tùy chọn                     | `theaters`, cursor nếu còn trang           |
| `SEARCH_MOVIES`  | `search "TITLE" [after_id=ID]`                                                      | Buyer, Manager    | `title`, `after_id` tùy chọn                         | `movies`, cursor nếu còn trang             |
| `BROWSE_MOVIES`  | `browse [genre=GENRE] [location=CITY] [date=YYYY-MM-DD] [time=HH:MM] [after_id=ID]` | Buyer, Manager    | Các bộ lọc và cursor đều tùy chọn                  | `showings`, cursor nếu còn trang           |
| `GET_SHOWINGS`   | `showings MOVIE_ID [after_id=ID]`                                                   | Buyer, Manager    | `movie_id`, `after_id` tùy chọn                      | `showings`, cursor nếu còn trang           |
| `GET_SEATS`      | `seats SHOWING_ID`                                                                  | Buyer             | `showing_id`                                             | `layout`, `booked`, `showing`            |
| `BOOK_TICKETS`   | `book SHOWING_ID SEAT [SEAT ...]`                                                   | Buyer             | `showing_id`, `seats`, `expected_showing` tùy chọn | `booking_id`                                 |
| `LIST_BOOKINGS`  | `bookings [after_id=ID]`                                                            | Buyer             | `after_id` tùy chọn                                    | `bookings`, cursor nếu còn trang           |
| `CANCEL_BOOKING` | `cancel-booking BOOKING_ID`                                                         | Buyer             | `booking_id`                                             | `booking_id`                                 |

### 8.3. Ví dụ request và response cho từng action

Các message sau minh họa cấu trúc dữ liệu. Request ID và user/booking ID thực tế được cấp trong từng phiên. Những mảng danh sách rút gọn trong ví dụ đại diện cho kết quả của bộ lọc hoặc trang tương ứng.

**REGISTER**

```json
{"id":1,"action":"REGISTER","data":{"username":"buyer_final","password":"Buyer1234"}}
{"id":1,"status":"OK","data":{"user_id":6}}
```

**LOGIN**

```json
{"id":2,"action":"LOGIN","data":{"username":"buyer_final","password":"Buyer1234"}}
{"id":2,"status":"OK","data":{"user_id":6,"role":"BUYER"}}
```

**LOGOUT**

```json
{"id":3,"action":"LOGOUT","data":{}}
{"id":3,"status":"OK","data":{}}
```

Các message sau đăng nhập lại trên cùng socket hoặc một phiên Buyer đã đăng nhập.

**LIST_CINEMAS**, lấy rạp có ID lớn hơn 5

```json
{"id":4,"action":"LIST_CINEMAS","data":{"after_id":5}}
{"id":4,"status":"OK","data":{"cinemas":[{"id":6,"name":"CGV Can Tho","location":"Can Tho"}]}}
```

**LIST_THEATERS**, xem phòng của CGV2

```json
{"id":5,"action":"LIST_THEATERS","data":{"cinema_id":2}}
{"id":5,"status":"OK","data":{"theaters":[{"id":2,"cinema":"CGV2","location":"HCM","theater":"Phong2","rows":4,"columns":8}]}}
```

**SEARCH_MOVIES**

```json
{"id":6,"action":"SEARCH_MOVIES","data":{"title":"Avatar"}}
{"id":6,"status":"OK","data":{"movies":[{"id":2,"title":"Avatar","genre":"vien tuong","duration":162}]}}
```

**BROWSE_MOVIES**, kết hợp các bộ lọc

```json
{"id":7,"action":"BROWSE_MOVIES","data":{"genre":"vien tuong","location":"HCM","date":"2030-01-15","time":"19:30"}}
{"id":7,"status":"OK","data":{"showings":[{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"}]}}
```

**GET_SHOWINGS**

```json
{"id":8,"action":"GET_SHOWINGS","data":{"movie_id":2}}
{"id":8,"status":"OK","data":{"showings":[{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"}]}}
```

**GET_SEATS**, trước khi đặt ghế

```json
{"id":9,"action":"GET_SEATS","data":{"showing_id":3}}
{"id":9,"status":"OK","data":{"layout":"4x8","booked":[],"showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**BOOK_TICKETS**

```json
{"id":10,"action":"BOOK_TICKETS","data":{"showing_id":3,"seats":["A1","A2","A3"],"expected_showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
{"id":10,"status":"OK","data":{"booking_id":2}}
```

**LIST_BOOKINGS**

```json
{"id":11,"action":"LIST_BOOKINGS","data":{}}
{"id":11,"status":"OK","data":{"bookings":[{"id":2,"showing_id":3,"title":"Avatar","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30","created_at":"2026-12-21 02:00:00","seats":["A1","A2","A3"],"status":"CONFIRMED"}]}}
```

**CANCEL_BOOKING**

```json
{"id":12,"action":"CANCEL_BOOKING","data":{"booking_id":2}}
{"id":12,"status":"OK","data":{"booking_id":2}}
```

Lần gọi LIST_BOOKINGS sau đó trả cùng booking với `status: "CANCELLED"`. Lần gọi GET_SEATS tiếp theo không còn các ghế của booking đã hủy trong mảng `booked` nếu chưa có người khác đặt lại.

### 8.4. Mã lỗi giao thức và các trường hợp Buyer

| Mã lỗi                | Trường hợp                                                                                                                                                              |
| ----------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `INVALID_REQUEST`     | Envelope JSON sai hoặc tham số thiếu, sai kiểu, ID không dương, username/password không hợp lệ, title rỗng, ghế trùng, mã ghế sai hoặc ghế ngoài phòng. |
| `MESSAGE_TOO_LARGE`   | Request vượt 4096 byte tính cả LF.                                                                                                                                     |
| `UNKNOWN_ACTION`      | Action không nằm trong bảng `actions[]` của server.                                                                                                                  |
| `NOT_LOGGED_IN`       | Guest gọi chức năng yêu cầu đăng nhập.                                                                                                                             |
| `PERMISSION_DENIED`   | Buyer gửi action thuộc quyền Manager/Admin, hoặc người đã đăng nhập gửi REGISTER/LOGIN.                                                                        |
| `INVALID_CREDENTIALS` | Username hoặc mật khẩu không khớp.                                                                                                                                    |
| `USERNAME_TAKEN`      | Username đã tồn tại.                                                                                                                                                   |
| `INVALID_FILTER`      | Bộ lọc ngày giờ sai định dạng, thể loại hoặc địa điểm không có trong danh mục, giá trị bộ lọc sai kiểu.                                              |
| `NOT_FOUND`           | Movie, cinema, showing hoặc booking được yêu cầu không tồn tại; booking thuộc người khác.                                                                     |
| `SHOWING_CHANGED`     | Giờ hoặc phòng hiện tại khác thông tin `expected_showing` của Buyer.                                                                                             |
| `SEAT_UNAVAILABLE`    | Ít nhất một ghế đã được đặt bởi booking còn hiệu lực. Toàn bộ lượt mới bị từ chối.                                                                  |
| `SHOWING_STARTED`     | Đặt hoặc hủy vé của suất đã bắt đầu theo giờ máy server. |
| `TOO_MANY_ATTEMPTS`   | Đăng nhập sai 5 lần liên tiếp cho cùng username từ cùng địa chỉ. Chờ 30 giây. |
| `SERVER_BUSY`         | Server đang phục vụ đủ 100 kết nối. Phản hồi có `id: null`, sau đó kết nối bị đóng. |
| `INTERNAL_ERROR`      | Lỗi đọc/ghi dữ liệu, dữ liệu liên quan không hợp lệ hoặc server không hoàn tất nghiệp vụ.                                                                 |

`SHOWING_CONFLICT` và `SHOWING_HAS_BOOKINGS` thuộc thao tác xếp lịch của Manager, được đề cập trong RACE-03 vì có liên quan trực tiếp đến Buyer.

Ví dụ lỗi đặt ghế

```json
{"id":13,"status":"ERROR","error":{"code":"SEAT_UNAVAILABLE","message":"Seat A1 is already booked."}}
```

Ví dụ ô trống trong kết quả tìm kiếm vẫn là thành công

```json
{"id":14,"status":"OK","data":{"movies":[]}}
```

### 8.5. Phân trang và giới hạn

- Các action danh sách hỗ trợ `after_id` để lấy bản ghi có ID lớn hơn cursor.
- Server trả tối đa 30 bản ghi trên một trang và giới hạn kích thước danh sách để response nằm trong giới hạn giao thức.
- Khi có `next_after_id`, CLI hướng dẫn nhập lại lệnh cùng bộ lọc với cursor đó. Trang cuối bỏ trường cursor.
- Mỗi lượt đặt có 1–10 ghế riêng biệt. Phòng chứa 1–26 hàng và 1–20 cột.
- Tìm tên phim dài 1–100 ký tự, thể loại và địa điểm dài 1–30 ký tự.

## 9. Giải thích log phục vụ bảo vệ

Ví dụ cặp log thực tế ghi ngày 20/12/2026, khi Buyer `user2` chọn ghế A5 và A3 của suất #1. Phiên bản hiện tại trả `SHOWING_STARTED` cho suất #1 vì suất này đã chiếu. Muốn tạo lại lỗi `SEAT_UNAVAILABLE`, dùng BOOK-01 hoặc BOOK-02.

```text
[2026-12-20 22:46:07] RECV fd=6 id=7 action=BOOK_TICKETS user_id=4 data={"showing_id":1,"seats":["A5","A3"],"expected_showing":{"theater_id":1,"starts_at":"1999-12-29 20:30"}}
[2026-12-20 22:46:07] SEND fd=6 id=7 action=BOOK_TICKETS status=ERROR code=SEAT_UNAVAILABLE response={"id":7,"status":"ERROR","error":{"code":"SEAT_UNAVAILABLE","message":"Seat A3 is already booked."}}
```

| Trường                  | Giải thích                                                                                               |
| ------------------------- | ---------------------------------------------------------------------------------------------------------- |
| Timestamp                 | Thời điểm server ghi log theo giờ máy server.                                                         |
| `RECV`                  | Server đã nhận và đưa request vào handler.                                                          |
| `SEND`                  | Server đã gửi response thành công qua socket. Nếu gửi lỗi, có `SEND_FAILED`.                    |
| `fd=6`                  | File descriptor của socket đã được accept. Có thể được tái sử dụng sau khi kết nối đóng. |
| `id=7`                  | Request ID tương ứng của kết nối.                                                                    |
| `action`                | Tên chức năng giao thức.                                                                               |
| `user_id=4`             | Tài khoản đang được gắn vào session tại thời điểm nhận request.                               |
| `data`                  | Payload request, các trường password được che.                                                       |
| `status=ERROR`          | Kết quả nghiệp vụ thất bại.                                                                          |
| `code=SEAT_UNAVAILABLE` | Mã lỗi để nhận diện nguyên nhân.                                                                   |
| `response`              | Nội dung JSON response gửi về.                                                                          |

**Tại sao RECV của LOGIN có user_id=0?** `log_request()` chạy trước handler LOGIN. Phiên ở thời điểm đó là Guest, đăng nhập thành công mới cập nhật user ID. Các request sau đó dùng ID đã đăng nhập.

**Tại sao id=7 và user_id=4 khác nhau?** Request ID xác định một thông điệp trong kết nối; user ID xác định người dùng.

**Tại sao `password` trong log là `<redacted>`?** `redact_passwords()` tạo bản sao dữ liệu để ghi log và thay giá trị trường password. Request thực tế vẫn được dùng cho xác thực.

**Tại sao A5 còn trống dù nó đứng đầu danh sách?** Server kiểm tra từng ghế dưới mutex và chỉ tạo booking sau khi toàn bộ danh sách hợp lệ. A3 có người đặt, nên yêu cầu hiện tại bị từ chối trước khi ghi bất kỳ ghế nào.

### Từng dòng log được tạo tại đâu trong code?

| Event                                       | Vị trí chính xác                                                                       | Giải thích để nói khi bảo vệ                                                                                            |
| ------------------------------------------- | ------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------ |
| `Ticket server listening on TCP port 43636` | [server/main.c dòng 128](../src/server/main.c#L128)                                          | Server đã bind/listen thành công ở cổng truyền trên dòng lệnh. Cổng mặc định nằm trong [common.h dòng 4](../include/common.h#L4).                 |
| `CONNECT fd=4 peer=...`                   | [server/main.c dòng 134](../src/server/main.c#L134), [dòng 177](../src/server/main.c#L177) | `accept()` trả file descriptor của socket mới. Server ghi số descriptor và địa chỉ IPv4 của client.                 |
| `RECV fd=4 id=... action=... user_id=...` | [request_handler.c dòng 136](../src/server/request_handler.c#L136)                         | Sau khi đọc đủ message, handler lấy request ID, action, user ID của session và data để tạo log.                      |
| `SEND fd=4 id=... status=OK code=-`       | [request_handler.c dòng 85](../src/server/request_handler.c#L85)                           | `send_result()` tạo response JSON. Khi `result.code` rỗng, status là OK và log hiển thị dấu `-` ở trường code. |
| `SEND ... status=ERROR code=...`          | [request_handler.c dòng 91](../src/server/request_handler.c#L91)                           | Có mã lỗi thì response chứa object `error` gồm code và message.                                                       |
| `SEND_FAILED`                             | [request_handler.c dòng 100](../src/server/request_handler.c#L100)                         | `ticket_send_json()` báo gửi thất bại. Đây là lỗi gửi ở tầng mạng.                                               |
| `DISCONNECT fd=4`                         | [server/main.c dòng 68](../src/server/main.c#L68)                                          | Worker kết thúc, ghi log, đóng fd và giảm số client đang hoạt động.                                                 |
| Timestamp `[2026-12-20 ...]`              | [common/utils.c dòng 18](../src/common/utils.c#L18)                                        | Hàm `log_activity()` lấy thời gian, dùng `localtime_r()` và `strftime()` rồi in vào file và console.             |

Nếu được hỏi cụ thể `fd=4` ở đâu ra, mở đoạn sau trong `serve()`.

```c
int fd = accept(listener, (struct sockaddr *)&peer, &peer_length);
```

> File descriptor là số nguyên hệ điều hành cấp cho socket đã kết nối. Trong log này, 4 xác định socket mà server dùng để gọi send và recv. Server dùng cùng fd trong RECV và SEND vì chúng thuộc cùng kết nối. Sau khi socket đóng, số fd có thể được hệ điều hành cấp lại. Ba descriptor 0, 1, 2 thường được dành cho stdin, stdout, stderr; giá trị cụ thể của listener và socket mới phụ thuộc hệ điều hành và các file đang mở.

## 10. Dữ liệu lấy từ đâu và code xử lý thế nào?

### Quan hệ dữ liệu

```mermaid
erDiagram
    USERS ||--o{ BOOKINGS : places
    SHOWINGS ||--o{ BOOKINGS : receives
    MOVIES ||--o{ SHOWINGS : screens
    CINEMAS ||--o{ THEATERS : contains
    THEATERS ||--o{ SHOWINGS : hosts
```

| Tệp                   | Trường quan trọng                                                       | Mục đích                                |
| ---------------------- | -------------------------------------------------------------------------- | ------------------------------------------ |
| `data/users.json`    | `id`, `username`, `password`, `role`                               | Đăng ký, đăng nhập, phân quyền.    |
| `data/cinemas.json`  | `id`, `name`, `location`                                             | Xem rạp, lọc địa điểm.               |
| `data/theaters.json` | `id`, `cinema_id`, `name`, `rows`, `columns`                     | Xem phòng, dựng sơ đồ ghế.           |
| `data/movies.json`   | `id`, `title`, `genre`, `description`, `duration`                | Tìm phim, lọc thể loại.                |
| `data/showings.json` | `id`, `movie_id`, `theater_id`, `starts_at`                        | Tra suất chiếu, lọc ngày giờ.         |
| `data/bookings.json` | `id`, `user_id`, `showing_id`, `seats`, `created_at`, `status` | Đặt ghế, xem lịch sử, hủy đặt vé. |

`created_at` của booking được tạo theo UTC. Log server dùng giờ địa phương của máy server. Booking cũ chưa có trường `status` được coi là `CONFIRMED`; khi hủy, server lưu thêm phòng và giờ ban đầu để giữ lịch sử khi Manager sửa suất sau đó.

### Luồng xử lý một lệnh

```mermaid
sequenceDiagram
    participant U as Buyer CLI
    participant S as Server worker
    participant H as Request handler
    participant D as JSON store
    U->>U: split_words, find_command, fill_data
    U->>S: JSON request + LF
    S->>H: ticket_handle_request
    H->>H: log RECV
    H->>D: lock, load data
    H->>H: authorize, handle action
    H->>D: save if changed, unlock
    H->>U: JSON OK or ERROR + LF
    H->>H: log SEND
    U->>U: refresh UI and render result
```

Server đọc các nhóm dữ liệu JSON khi mở store ở mỗi request nghiệp vụ. Tìm kiếm và lọc đọc dữ liệu hiện tại. Khi thay đổi, chương trình ghi collection bị thay đổi ra file tạm, flush dữ liệu và dùng `rename()` thay file chính.

### Bản đồ hàm quan trọng

| Hàm                                                                                                                | File                                                                                                           | Vai trò                                                                 |
| ------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| `main`, `serve`, `client_worker`                                                                              | [src/server/main.c](../src/server/main.c)                                                                       | Socket, accept và thread phục vụ client.                              |
| `main`, `client_main_loop`                                                                                      | [src/client/main.c](../src/client/main.c), [src/client/ticket_cli.c](../src/client/ticket_cli.c)                 | Kết nối và UI.                                                        |
| `split_words`, `find_command`, `fill_data`, `exchange`                                                      | [src/client/ticket_cli.c](../src/client/ticket_cli.c)                                                           | Tách lệnh, kiểm tra tham số, đóng gói request và nhận response. |
| `send_all`, `ticket_read_line`, `ticket_send_json`                                                            | [src/common/network.c](../src/common/network.c), [src/common/ticket_protocol.c](../src/common/ticket_protocol.c) | Gửi đủ byte và phân tách message theo LF.                          |
| `ticket_handle_request`, `authorize`, `log_request`, `send_result`                                          | [src/server/request_handler.c](../src/server/request_handler.c)                                                 | Xử lý envelope, phân quyền, điều phối và log.                    |
| `log_activity`                                                                                                    | [src/common/utils.c](../src/common/utils.c)                                                                     | Ghi timestamp vào file và console, sử dụng log mutex.                |
| `ticket_register`, `ticket_login`, `ticket_logout`                                                            | [src/server/ticket_auth.c](../src/server/ticket_auth.c)                                                         | Tài khoản và phiên đăng nhập.                                     |
| `ticket_search`, `ticket_browse`, `showing_page`                                                              | [src/server/ticket_catalog.c](../src/server/ticket_catalog.c)                                                   | Tìm phim, ghép dữ liệu, lọc thể loại/địa điểm/ngày/giờ.     |
| `ticket_cinemas`, `ticket_theaters`, `ticket_showings`, `ticket_bookings`                                   | [src/server/ticket_catalog.c](../src/server/ticket_catalog.c)                                                   | Các danh sách và phân trang.                                         |
| `ticket_get_seats`, `booked_for`, `check_seats`, `ticket_book`, `ticket_cancel_booking`                   | [src/server/ticket_booking.c](../src/server/ticket_booking.c)                                                   | Sơ đồ ghế, xác thực lượt đặt và hủy vé.                     |
| `ticket_valid_date`, `ticket_valid_time`, `ticket_case_match`, `ticket_store_open`, `ticket_store_finish` | [src/server/ticket_store.c](../src/server/ticket_store.c)                                                       | Kiểm tra ngày giờ, so khớp chuỗi, khóa và lưu dữ liệu.         |

## 11. Câu hỏi giáo viên có thể hỏi và câu trả lời

### Hỏi — Tại sao em chọn TCP?

TCP cung cấp luồng byte theo thứ tự tin cậy giữa client và server. Ứng dụng đặt vé cần request và response đi qua cùng kết nối, giữ session đăng nhập và nhận kết quả xác nhận của server.

### Hỏi — Một lần recv có nhận đúng một message không?

TCP là luồng byte. Một lần `recv()` có thể trả phần của một message hoặc nhiều message. Hàm `ticket_read_line()` lưu các byte vào bộ đệm, tìm LF, giữ phần dư cho lần đọc tiếp theo. `send_all()` tiếp tục gửi nếu `send()` chỉ gửi được một phần.

### Hỏi — Server biết lệnh gõ sai bằng cách nào?

`split_words()` tách dòng nhập thành mảng `words[]`. `words[0]` chứa tên lệnh, `find_command()` tra bảng `commands[]`. Nếu tên lệnh không tồn tại, client in `Unknown command` và đọc lệnh tiếp theo. Sau khi nhận một JSON request, server cũng tra riêng action trong `actions[]`.

### Hỏi — Tại sao biết user này là Buyer mà không phải Manager?

Server giữ `session.user_id`, tra role hiện tại trong users.json trên mỗi yêu cầu và đối chiếu với tập quyền của action. Client hiển thị menu theo vai trò đăng nhập. Quyết định cho phép thực hiện nghiệp vụ nằm ở server.

### Hỏi — Em lọc ngày và giờ như thế nào?

`starts_at` lưu `YYYY-MM-DD HH:MM`. `ticket_valid_date()` kiểm tra định dạng, số ngày trong tháng và năm nhuận. `ticket_valid_time()` kiểm tra định dạng 24 giờ và phạm vi phút. `showing_page()` sử dụng `strncmp(start, filter.date, 10)` để so ngày và `strcmp(start + 11, filter.time)` để so giờ. Các điều kiện được kết hợp theo AND.

### Hỏi — Tại sao tìm phim và lọc thể loại lại khác nhau?

`ticket_case_match(..., false)` tìm chuỗi con trong title. Với genre và location, `ticket_case_match(..., true)` kiểm tra toàn bộ chuỗi. Hàm xử lý chữ hoa/thường bằng ký tự rộng của C.

### Hỏi — Nhập thể loại có thật nhưng không có suất phù hợp thì sao?

Response là `OK` cùng `showings: []`. Thể loại hoặc địa điểm chưa có trong danh mục trả `INVALID_FILTER`. Đây là hai trạng thái xử lý khác nhau, demo bằng `browse genre="hanh dong" location="HCM"` và `browse genre="abc"`.

### Hỏi — Tại sao cần showing ID khi đặt vé?

Một phim có thể có nhiều suất tại nhiều phòng và giờ khác nhau. Ghế A1 có thể thuộc bất kỳ suất nào. Booking cần showing ID để xác định chính xác suất mà người dùng chọn.

### Hỏi — Một người đặt năm ghế, một ghế đã được đặt thì sao?

Server kiểm tra cả danh sách trước khi tạo bản ghi. Nếu có ghế không khả dụng, response là `SEAT_UNAVAILABLE`, toàn bộ lượt mới bị từ chối. Những ghế còn trống trong yêu cầu vẫn trống.

### Hỏi — Nếu hai client cùng đặt A1 thì sao?

Mỗi client có worker thread riêng. `ticket_store_open()` khóa mutex trước khi đọc dữ liệu, vùng khóa bao trùm kiểm tra và cập nhật. Client xử lý sau đọc được booking đã lưu nếu lượt đặt trước thành công. Ca RACE-01 minh họa kết quả.

### Hỏi — Nếu server cập nhật booking thất bại thì sao?

Server ghi file tạm trước khi dùng `rename()` thay file JSON chính. Nếu việc ghi thất bại, `ticket_store_finish()` trả `INTERNAL_ERROR` và file chính vẫn chứa dữ liệu trước giao dịch. Bộ test 36 kiểm tra ca lỗi ghi tệp và thử lại.

### Hỏi — Nếu server lưu thành công nhưng client mất kết nối trước response thì sao?

Lượt đặt có thể đã được lưu. Buyer mở kết nối mới, đăng nhập và dùng `bookings` để kiểm tra trạng thái. Gửi lại yêu cầu đặt đúng các ghế đã lưu có thể nhận `SEAT_UNAVAILABLE`. Request ID hiện dùng để ghép request với response.

### Hỏi — Hủy vé có xóa booking khỏi file không?

Booking được chuyển thành `CANCELLED`, giữ ID và lịch sử. `booked_for()` bỏ qua booking đã hủy khi dựng sơ đồ và kiểm tra tình trạng ghế. Việc hủy và đặt lại ghế cũng dùng cùng mutex.

### Hỏi — User có xem hoặc hủy vé của người khác được không?

`ticket_bookings()` chỉ lọc những booking có `user_id` trùng session. `ticket_cancel_booking()` kiểm tra chủ sở hữu trước khi thay đổi trạng thái, trả `NOT_FOUND` nếu ID không tồn tại hoặc thuộc tài khoản khác.

### Hỏi — Khi server khởi động lại, dữ liệu có lưu không?

Các bản ghi được giữ trong sáu file JSON ở thư mục data của server. Sau khi khởi động lại, server đọc các file đó. Mỗi kết nối mới bắt đầu ở Guest, nên Buyer cần đăng nhập lại để xem lịch sử đã lưu.

### Hỏi — Những giới hạn của phiên bản hiện tại là gì?

- Server phục vụ tối đa 100 kết nối đang hoạt động, mỗi kết nối dùng một thread. Kết nối tiếp theo nhận `SERVER_BUSY` rồi bị đóng.
- Một message tối đa 4096 byte gồm LF, các danh sách dài sử dụng phân trang.
- Mật khẩu demo lưu trực tiếp trong users.json; log che trường password. Giao thức sử dụng TCP và JSON Lines.
- Suất đã chiếu vẫn hiện trong `browse` và `showings` để tra cứu. Server từ chối đặt, hủy hoặc xếp suất trong quá khứ. Giờ chiếu được so với giờ máy server, chưa xử lý nhiều múi giờ.
- Sơ đồ sử dụng snapshot phòng và giờ chiếu để phát hiện lịch đổi; thao tác đặt nhiều ghế và hủy sử dụng vùng khóa chung.
- Worker đọc socket kiểu blocking nhưng chờ bằng `poll()` có thời hạn. Phiên rảnh bị đóng sau 30 phút, frame gửi dở sau 30 giây, và client không chịu đọc phản hồi bị ngắt sau 30 giây.
- Một Buyer có thể đặt nhiều lượt liên tiếp, mỗi lượt tối đa 10 ghế. Chưa có giới hạn tổng số ghế cho một tài khoản.
- Hệ thống xác nhận đặt vé bằng booking ID trong phạm vi demo. Chức năng thanh toán trực tuyến nằm ngoài nghiệp vụ hiện thực.

## 12. Đối chiếu test tự động

```bash
make test
```

Bộ test tích hợp hiện có 69 ca qua TCP localhost, gồm cả chuẩn bị dữ liệu riêng, xác thực, phân quyền, giao thức, đặt vé đồng thời và CLI thật.

| Nhóm test liên quan             | Nội dung                                                                                                                       |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| `NetworkTests` (01–06, 58–60, 67–69) | Kết nối, TCP framing, JSON sai, ID, kích thước message và log.                                                            |
| `AuthTests` (07–14, 45, 66) | Tài khoản, đăng nhập, session, phân quyền và đăng ký trùng đồng thời.                                            |
| `CatalogTests` (17–21)         | Tìm kiếm, bộ lọc, phân trang và xem rạp/phòng.                                                                          |
| `BookingTests` (29–37, 49–52, 63–65) | Sơ đồ, ghế sai, đặt nhiều ghế, rollback, race condition, lịch đổi, lỗi ghi file, lưu trữ, lịch sử và hủy vé. |
| `CliTests` (38–44, 47, 62)     | Demo qua CLI, nhập sai, UI, kết nối và phản hồi, ghế đã hết, rạp mới.                                               |

Chạy riêng nhóm đặt vé

```bash
make
python3 tests/ticket_booking_test.py BookingTests
```

Chạy riêng các ca quan trọng khi cần kiểm chứng xử lý đồng thời và hủy vé

```bash
python3 tests/ticket_booking_test.py \
  BookingTests.test_33_concurrent_overlapping_and_disjoint_bookings \
  BookingTests.test_35_concurrent_update_and_booking_use_same_showing_state \
  BookingTests.test_63_booking_history_and_cancellation \
  BookingTests.test_64_legacy_booking_concurrent_cancel_and_rebook
```

Toàn bộ spec giao thức của ứng dụng, bao gồm cả Manager và Admin, nằm trong [PROTOCOL.md](PROTOCOL.md). Bảng test đầy đủ và các mục chấm điểm nằm trong [TEST_CASES.md](../tests/TEST_CASES.md). Các bảo đảm đồng thời và tình huống biên được giải thích trong [RELIABILITY.md](RELIABILITY.md).
