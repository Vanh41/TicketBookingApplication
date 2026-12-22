ipconfig getifaddr en0

# Kịch bản lệnh demo IT4062

Gõ từng dòng trong đúng terminal. Các tiêu đề ghi trường hợp và kết quả cần quan sát.

Dữ liệu hiện tại có phim Avatar #2, The Dark Knight #3, suất Avatar #3 (phòng 2, 4×8, 2030-01-15 19:30). Kịch bản dùng tài khoản demo mới. Nếu chạy lại, đổi tên tài khoản demo, chọn ghế trống và thay ID bằng ID thực tế server trả về.

## 1. Establish a socket connection (2 điểm)

### Terminal Server

```bash
make
./bin/server
```

Ít nhất một server đang chạy trên cổng 123 là đủ.

### Terminal Client A

```bash
./bin/client 127.0.0.1 123
```

### Lệnh sai (terminal shell khác)

```bash
./bin/client
./bin/client 127.0.0.1 abc
./bin/client 127.0.0.1 65536
./bin/client 999.0.0.1 123
./bin/client 127.0.0.1 40124
```

Cổng 40124 cần chưa có server lắng nghe.

## 2. Log received and sent messages (1 điểm)

### Terminal quan sát log

```bash
tail -f data/server.log
```

### Client A (Guest)

```text
help
clear
abcd
browse
```

- help, clear, abcd → xử lý tại client.
- browse → RECV, SEND, NOT_LOGGED_IN.

## 3. Create user accounts (1 điểm)

### Client A — đăng ký sai

```text
register ab 123456
register abc-def 123456
register "abc def" 123456
register abcdefghijklmnopqrstu 123456
register demo_buyer22 123
register demo_buyer22 "123 456"
register demo_buyer22 123456789012345678901234567890123
register
```

### Đăng ký đúng (tự đăng nhập Buyer)

```text
register demo_buyer22 123456
```

### Đăng ký khi đã đăng nhập — PERMISSION_DENIED

```text
register demo_extra22 123456
logout
```

### Trùng username — USERNAME_TAKEN

```text
register demo_buyer22 123456
```

## 4. User login (1 điểm)

### Đăng nhập sai định dạng — INVALID_REQUEST

```text
login ab 123456
login demo_buyer22 123
login demo_buyer22 "123 456"
```

### Tài khoản không có hoặc mật khẩu sai — INVALID_CREDENTIALS

```text
login nonexistent22 123456
login demo_buyer22 654321
```

### Đăng nhập đúng, đăng xuất, đăng nhập lại

```text
login demo_buyer22 123456
login demo_buyer22 123456
logout
browse
login demo_buyer22 123456
```

Lần LOGIN thứ hai bị PERMISSION_DENIED. browse sau logout bị NOT_LOGGED_IN.

## 5. Search for movies by title (2 điểm)

### Tìm đúng, tìm một phần, không phân biệt hoa thường

```text
search "Avatar"
search "avatar"
search "AVATAR"
search "ava"
search "The Dark Knight"
search "dark"
search "The"
```

### Không có kết quả

```text
search "xyzkhongco"
search "%_"
```

### Sai cú pháp hoặc dữ liệu

```text
search ""
search
search "Avatar
search "Avatar" after_id=0
search "Avatar" after_id=abc
```

### Cursor

```text
search "The" after_id=3
search "Avatar" after_id=999999
```

## 6. Browse movie categories by type, cinema location and showtime (2 điểm)

### Xem toàn bộ, lọc thể loại

```text
browse
browse genre="hanh dong"
browse genre="HANH DONG"
browse genre="vien tuong"
browse genre="hoat hinh"
browse genre="kinh di"
```

### Lọc địa điểm

```text
browse location="Hanoi"
browse location="HCM"
browse location="Da Nang"
browse location="Hai Phong"
browse location="Can Tho"
```

### Lọc ngày và giờ

```text
browse date=2030-01-15
browse date=2030-01-16
browse time=18:00
browse time=19:30
browse date=2030-01-15 time=18:00
```

### Kết hợp bộ lọc

```text
browse genre="hanh dong" location="Hanoi"
browse genre="vien tuong" location="HCM" date=2030-01-15 time=19:30
browse genre="kinh di" location="Hanoi"
browse date=2030-01-17
```

Hai lệnh cuối dùng bộ lọc hợp lệ nhưng không có kết quả trong dữ liệu hiện tại.

### Lọc sai — INVALID_FILTER

```text
browse genre="khongton tai"
browse location="Atlantis"
browse date=2030-02-30
browse date=15-01-2030
browse date=2030-13-01
browse time=24:00
browse time=19:60
browse time=9:30
```

### Sai cú pháp tại client

```text
browse type=action
browse genre=
browse genre="hanh dong" genre="kinh di"
browse after_id=-1
```

### Cursor

```text
browse after_id=2
browse after_id=999999
```

## 7. Buyer xem rạp, phòng chiếu, suất chiếu

```text
cinemas
cinemas after_id=2
cinemas after_id=999999
theaters
theaters cinema_id=1
theaters cinema_id=2
theaters cinema_id=999999
theaters cinema_id=0
theaters after_id=2
theaters cinema_id=2 after_id=2
showings 1
showings 2
showings 3
showings 4
showings 5
showings 999999
showings 0
showings abc
showings 1 after_id=1
```

## 8. Book tickets, view seat map, select multiple seats (3 điểm)

Dùng suất Avatar #3. Kịch bản giả định ghế A1–A8, B1–B8 đang trống như dữ liệu lúc kiểm tra.

### Mở sơ đồ

```text
seats 3
seats 999999
seats 0
seats abc
```

### Đặt ghế sai

```text
book 3
book 999999 A1
book 0 A1
book 3 A1 A1
book 3 E1
book 3 A9
book 3 A0
book 3 1A
book 3 A01
book 3 A1 A2 A3 A4 A5 A6 A7 A8 B1 B2 B3
seats 3
```

### Đặt một ghế, nhiều ghế và xem lại

```text
book 3 A1
book 3 A2 A3
book 3 a4
seats 3
bookings
```

### Ghế đã đặt — SEAT_UNAVAILABLE, không đặt một phần

```text
book 3 A1
book 3 B1 A2 B2
seats 3
```

B1 và B2 vẫn trống.

### Đặt tối đa 10 ghế

```text
book 3 B1 B2 B3 B4 B5 B6 B7 B8 C1 C2
seats 3
bookings
```

## 9. Hai Buyer tranh ghế, lịch sử và hủy vé

### Terminal Client B mới

```bash
./bin/client 127.0.0.1 123
```

```text
register demo_buyer23 123456
bookings
seats 3
book 3 A5 A2
seats 3
```

### Tranh ghế — gửi hai lệnh gần như cùng lúc

Client A:

```text
book 3 A5 A6
```

Client B:

```text
book 3 A7 A6
```

Một bên thành công, bên còn lại SEAT_UNAVAILABLE.

### Client B — vé của người khác và vé không tồn tại

```text
bookings
cancel-booking 1
cancel-booking 999999
cancel-booking 0
```

### Client A — hủy vé của mình

```text
bookings
```

Dùng booking ID của lượt đặt A1. Với dữ liệu gốc hiện tại, lượt đó dự kiến #2. Thay số 2 nếu server cấp ID khác.

```text
cancel-booking 2
bookings
seats 3
cancel-booking 2
```

### Client B — đặt lại ghế vừa hủy

```text
book 3 A1
seats 3
bookings
```

## 10. Admin functions — create accounts and manage permissions (2 điểm)

### Client C mới

```bash
./bin/client 127.0.0.1 123
```

```text
login admin
```

Nhập mật khẩu admin hiện tại khi được hỏi Password.

### Tạo tài khoản sai

```text
create-user ab BUYER 123456
create-user demo_manager22 DIRECTOR 123456
create-user demo_manager22 MANAGER 123
create-user demo_buyer22 BUYER 123456
```

### Tạo tài khoản đúng

```text
create-user demo_manager22 MANAGER 123456
create-user demo_role22 BUYER 123456
```

Ghi ID của demo_role22. Dự kiến #10 nếu dữ liệu ban đầu có 6 user và đã làm đúng các bước trên. Thay 10 bằng ID thực tế ở các lệnh dưới.

### Đổi quyền sai, đổi quyền đúng

```text
set-role 0 MANAGER
set-role 999999 MANAGER
set-role 10 DIRECTOR
set-role 1 BUYER
set-role 10 MANAGER
set-role 10 ADMIN
set-role 10 BUYER
```

Lệnh set-role 1 BUYER bị từ chối nếu admin #1 là admin cuối cùng.

### Kiểm tra phân quyền Buyer (Client A)

```text
create-user demo_denied BUYER 123456
set-role 1 BUYER
add-movie "Forbidden" "hanh dong" 100 "test"
add-showing 2 2 "2031-01-01 10:00"
update-showing 3 starts_at="2031-01-01 12:00"
add-cinema "Forbidden" "Hanoi"
```

### Admin thêm rạp và phòng

Client C:

```text
cinemas
theaters
add-cinema "" "Hanoi"
add-cinema "Demo Cinema" ""
add-cinema "Demo Cinema" "Demo City"
```

Rạp mới dự kiến #7. Thay 7 bằng cinema ID thực tế.

```text
add-theater 999999 "Room" 4 8
add-theater 7 "Room" 0 8
add-theater 7 "Room" 27 8
add-theater 7 "Room" 4 21
add-theater 7 "" 4 8
add-theater 7 "Demo Room A" 4 8
add-theater 7 "Demo Room B" 4 8
cinemas
theaters cinema_id=7
```

Hai phòng mới dự kiến #7 và #8.

## 11. Add new movies (2 điểm)

### Client D — Manager

```bash
./bin/client 127.0.0.1 123
```

```text
login demo_manager22 123456
```

### Thêm phim sai

```text
add-movie "" "hanh dong" 120 "Test"
add-movie "Demo Film" "" 120 "Test"
add-movie "Demo Film" "hanh dong" 0 "Test"
add-movie "Demo Film" "hanh dong" 501 "Test"
add-movie "Demo Film" "hanh dong" abc "Test"
add-movie "Demo Film" "hanh dong" 120
```

### Thêm phim đúng

```text
add-movie "Demo Film 22" "hanh dong" 120 "Phim demo dat ve"
search "Demo Film 22"
```

Phim mới dự kiến #6. Thay 6 bằng movie ID thực tế.

## 12. Announce movie showings (2 điểm)

### Suất sai

```text
add-showing 999999 7 "2031-01-01 10:00"
add-showing 6 999999 "2031-01-01 10:00"
add-showing 6 7 "2031-02-30 10:00"
add-showing 6 7 "2031-01-01 25:00"
add-showing 6 7 "01-01-2031 10:00"
add-showing 6
```

### Công bố một suất và nhiều suất

```text
add-showing 6 7 "2031-01-01 10:00"
add-showing 6 7 "2031-01-01 12:00" 8 "2031-01-01 10:00"
showings 6
```

Ba suất mới dự kiến #7, #8, #9 theo thứ tự tạo.

### Trùng lịch và batch rollback

```text
add-showing 6 7 "2031-01-01 10:00"
add-showing 6 7 "2031-01-01 11:00"
add-showing 6 7 "2031-01-01 15:00" 7 "2031-01-01 11:00"
showings 6
add-showing 6 7 "2031-01-01 15:00"
showings 6
```

Batch có giờ 15:00 và 11:00 phải thất bại toàn bộ. Tạo lại riêng 15:00 thành công.

## 13. Modify screening information (2 điểm)

### Client D — sửa sai

```text
update-showing 999999 starts_at="2031-01-01 15:00"
update-showing 7
update-showing 7 theater_id=999999
update-showing 7 starts_at="2031-02-30 10:00"
update-showing 7 starts_at="2031-01-01 12:30"
showings 6
```

### Sửa giờ, sửa phòng, sửa cả hai

```text
update-showing 7 starts_at="2031-01-01 08:00"
update-showing 7 theater_id=8
update-showing 7 theater_id=7 starts_at="2031-01-02 09:00"
showings 6
```

### Buyer kiểm tra dữ liệu mới (Client A)

```text
search "Demo Film 22"
browse location="Demo City" genre="hanh dong" date=2031-01-02 time=09:00
showings 6
seats 7
```

### Sơ đồ cũ — SHOWING_CHANGED

Client D:

```text
update-showing 7 starts_at="2031-01-02 10:00"
```

Client A:

```text
book 7 A1 A2
seats 7
book 7 A1 A2
bookings
```

### Suất có vé — SHOWING_HAS_BOOKINGS

Client D:

```text
update-showing 7 starts_at="2031-01-02 11:00"
update-showing 7 theater_id=8
```

Client A:

```text
bookings
```

Lấy booking ID vừa đặt cho suất 7, thay BOOKING_ID bằng số thực tế.

```text
cancel-booking BOOKING_ID
seats 7
```

Client D:

```text
update-showing 7 starts_at="2031-01-02 11:00"
showings 6
```

## 14. Kiểm tra giới hạn quyền và lưu dữ liệu

### Manager không được đặt vé, tạo tài khoản

Client D:

```text
seats 7
book 7 A1
create-user demo_forbidden BUYER 123456
logout
exit
```

### Admin không được làm nghiệp vụ Buyer/Manager

Client C:

```text
book 7 A1
search "Avatar"
add-movie "Forbidden" "hanh dong" 100 "test"
logout
exit
```

### Client A và B (mỗi terminal)

```text
logout
exit
```

### Terminal Server — Ctrl+C rồi khởi động lại

```bash
./bin/server
```

### Client mới — kiểm tra vé còn sau khi khởi động lại

```bash
./bin/client 127.0.0.1 123
```

```text
login demo_buyer22 123456
bookings
seats 3
search "Demo Film 22"
showings 6
logout
exit
```

### Terminal shell — kiểm tra file lưu và log

```bash
ls -la data
cat data/movies.json
cat data/showings.json
cat data/bookings.json
tail -n 40 data/server.log
```
