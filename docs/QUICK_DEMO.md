# Demo nhanh

Mục tiêu là lướt qua các chức năng bằng một lệnh mẫu cho mỗi nhóm. Chạy server ở máy A bằng `./bin/server`. Mở client ở máy B bằng `./bin/client IP_MAY_A 123`, hoặc dùng `./bin/client 127.0.0.1 123` nếu demo cùng máy.

Các ID trong lệnh mẫu dựa trên dữ liệu hiện tại. Nếu server trả ID khác, dùng ID trong kết quả thực tế.

## Buyer

Đăng ký Buyer mới và tự đăng nhập:

```text
register quick_buyer 123456
```

Đăng nhập tài khoản Buyer đã tạo:

```text
login quick_buyer 123456
```

Tìm phim theo tên:

```text
search "Avatar"
```

Duyệt phim theo thể loại, địa điểm, ngày và giờ chiếu:

```text
browse genre="vien tuong" location="HCM" date=2030-01-15 time=19:30
```

Liệt kê rạp:

```text
cinemas
```

Liệt kê phòng trong rạp #2:

```text
theaters cinema_id=2
```

Xem các suất của Avatar #2:

```text
showings 2
```

Mở sơ đồ suất Avatar #3:

```text
seats 3
```

Đặt nhiều ghế ở suất #3. Chọn ghế đang trống trên sơ đồ:

```text
book 3 A1 A2
```

Xem vé đã đặt:

```text
bookings
```

Hủy vé của mình. Thay ID bằng booking ID vừa được tạo:

```text
cancel-booking 1
```

## Manager

Đăng nhập Manager có sẵn:

```text
login user1 123456
```

Nếu password khác, nhập username rồi chờ client hỏi password:

```text
login user1
```

Thêm phim:

```text
add-movie "Quick Demo Film" "hanh dong" 110 "Phim minh hoa"
```

Công bố một suất cho phim mới ở phòng #2. Thay movie ID bằng ID server trả về:

```text
add-showing MOVIE_ID 2 "2031-01-10 18:00"
```

Sửa giờ suất. Thay showing ID bằng ID server trả về:

```text
update-showing SHOWING_ID starts_at="2031-01-10 19:00"
```

## Admin

Đăng nhập admin, nhập password khi client hỏi:

```text
login admin
```

Tạo tài khoản Manager:

```text
create-user quick_manager MANAGER 123456
```

Đổi role của user. Thay ID bằng ID tài khoản vừa tạo:

```text
set-role USER_ID BUYER
```

Thêm rạp:

```text
add-cinema "Quick Demo Cinema" "Demo City"
```

Thêm phòng vào rạp. Thay CINEMA_ID bằng ID rạp vừa tạo:

```text
add-theater CINEMA_ID "Quick Room" 4 8
```

## Kết nối và log

Khi client kết nối, server in một dòng `CONNECT`. Mỗi lệnh client gửi tới server tạo log `RECV`, server trả lời tạo log `SEND`. Lệnh sai cú pháp ở client như gõ `help` được xử lý ngay tại client nên không tạo cặp RECV/SEND.

Đăng xuất:

```text
logout
```

Thoát client:

```text
exit
```
