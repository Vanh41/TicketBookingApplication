# Kiểm thử chức năng Admin và Manager

Có hai cách kiểm thử, nên làm theo thứ tự:

1. **Chạy script**: 16 kịch bản tự chạy và tự đối chiếu kết quả.
2. **Gõ tay**: làm theo từng bảng lệnh ở phần 3 để nhớ lệnh và quan sát server.

Phần Buyer, framing, timeout và mất kết nối nằm ở [SELF_TEST.md](SELF_TEST.md).

## 1. Chức năng và mục chấm điểm

| Mục trong đề | Điểm | Vai trò | Kịch bản |
| --- | ---: | --- | --- |
| Thêm phim: tên, mô tả, thời lượng | 2 | Manager | M1 |
| Công bố suất chiếu theo phòng và giờ | 2 | Manager | M2, M3, M4 |
| Sửa suất chiếu | 2 | Manager | M5, M6 |
| Tạo tài khoản, phân quyền | 2 | Admin | A1, A2, A3 |

Tạo rạp và phòng (A4, A5) là phần nhóm làm thêm, nhưng cần có trước khi Manager xếp lịch.

## 2. Chạy script

Mở PowerShell tại thư mục dự án, gõ `wsl`, rồi chạy:

```bash
make
python3 scripts/staff_scenarios.py list         # xem danh sách
python3 scripts/staff_scenarios.py A2 --pause   # một kịch bản, bấm Enter qua từng bước
python3 scripts/staff_scenarios.py admin        # tất cả kịch bản Admin
python3 scripts/staff_scenarios.py manager      # tất cả kịch bản Manager
python3 scripts/staff_scenarios.py all          # tất cả, vài giây
```

Mỗi kịch bản có server và dữ liệu tạm riêng, chạy xong tự xóa.

| Mã | Kịch bản | Câu hỏi nên tự trả lời |
| --- | --- | --- |
| A1 | Tạo tài khoản | Khác gì với `register`? |
| A2 | Đổi vai trò | Vì sao người đang đăng nhập đổi quyền ngay? |
| A3 | **Luôn còn ít nhất một Admin** | Chuyện gì xảy ra nếu Admin cuối cùng tự hạ quyền? |
| A4 | Tạo rạp | Giới hạn 30 ký tự tính theo byte hay ký tự? |
| A5 | Tạo phòng | Phòng lớn nhất có bao nhiêu ghế? Client và server kiểm tra gì? |
| A6 | Ranh giới quyền của Admin | Sửa client để gửi thẳng `SET_ROLE` thì có qua được không? |
| A7 | Hai Admin cùng lúc | Hai Admin cùng hạ quyền nhau thì còn mấy Admin? |
| M1 | Thêm phim | Thời lượng cho phép là bao nhiêu? |
| M2 | Thêm suất chiếu | Ngày 29/02 được kiểm tra thế nào? |
| M3 | **Trùng lịch** | Suất trước hết 21:30, suất sau bắt đầu 21:30 có được không? |
| M4 | Thêm nhiều suất | Một suất trong lô bị sai thì các suất còn lại ra sao? |
| M5 | Sửa suất chiếu | Vì sao một suất không bị tính là trùng với chính nó? |
| M6 | **Suất đã có người đặt** | Vì sao không cho đổi giờ khi đã có vé? |
| M7 | Ranh giới quyền của Manager | Admin có thêm phim thay Manager được không? |
| M8 | Manager và Buyer cùng lúc | Đổi giờ đúng lúc có người đặt vé thì ai thắng? |
| X1 | Trọn quy trình | Khởi động lại server thì dữ liệu còn không? |

Nếu ít thời gian, xem trước **A3, M3 và M6**.

## 3. Gõ tay

Mở năm cửa sổ WSL tại thư mục dự án. Cửa sổ **Server** chạy lệnh sau và để yên:

```bash
python3 scripts/scenarios.py sandbox
```

Bốn cửa sổ còn lại là **AD** (admin), **M** (manager), **B** (buyer_a) và **N** (nhân viên mới). Mỗi cửa sổ chạy:

```bash
./bin/client 127.0.0.1 43636
```

Làm từ trên xuống, không bỏ lệnh, vì mã (ID) tăng theo thứ tự. Nếu lỡ sai, dừng server bằng Ctrl+C, chạy lại `sandbox` và mở lại các client. Mật khẩu ở đây chỉ dùng cho dữ liệu mẫu.

### Bài 1. Admin tạo tài khoản

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| N | `create-user thu ADMIN Thu12345` | `NOT_LOGGED_IN` |
| AD | `login admin Admin1234` | `Logged in as ADMIN (user #1).` |
| AD | `create-user quanly2 MANAGER QuanLy1234` | `Created user #5.` |
| AD | `create-user quanly2 BUYER Khac12345` | `USERNAME_TAKEN` |
| AD | `create-user khach BUYER 12345` | `INVALID_REQUEST` |
| AD | `create-user khach BOSS Khach1234` | `INVALID_REQUEST` |
| N | `login quanly2 QuanLy1234` | `Logged in as MANAGER (user #5).` |

`register` luôn tạo Buyer. Chỉ `create-user` chọn được vai trò, và chỉ Admin dùng được.

### Bài 2. Admin đổi vai trò

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| N | `add-movie "Phim Thử" "Hài" 90 ""` | `Created movie #3.` |
| AD | `set-role 5 BUYER` | `User #5 now has the BUYER role.` |
| N | `add-movie "Phim Thử 2" "Hài" 90 ""` | `PERMISSION_DENIED` |
| AD | `set-role 5 MANAGER` | `User #5 now has the MANAGER role.` |
| N | `add-movie "Phim Thử 2" "Hài" 90 ""` | `Created movie #4.` |
| AD | `set-role 999 BUYER` | `NOT_FOUND: User not found.` |
| AD | `set-role 1 BUYER` | `PERMISSION_DENIED: At least one admin account must remain.` |

Cửa sổ N không đăng nhập lại lần nào. Server chỉ nhớ ID người dùng, còn vai trò được đọc lại từ `users.json` ở mỗi request.

### Bài 3. Admin tạo rạp và phòng

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| AD | `add-cinema "Rạp Huế" "Huế"` | `Created cinema #3.` |
| AD | `add-theater 3 "Phòng 1" 5 8` | `Created theater #3.` |
| AD | `add-theater 3 "Phòng 2" 27 20` | `INVALID_REQUEST` |
| AD | `add-theater 999 "Phòng 1" 5 8` | `NOT_FOUND: Cinema not found.` |
| AD | `theaters cinema_id=3` | `5x8 seats` |
| AD | `add-movie "Phim X" "Hài" 90 ""` | `PERMISSION_DENIED` |

### Bài 4. Manager thêm phim và suất chiếu

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| M | `login manager Manager1234` | `Logged in as MANAGER (user #2).` |
| M | `add-movie "Mùa Hè Xanh" "Gia đình" 110 "Chuyện một mùa hè."` | `Created movie #5.` |
| M | `add-movie "Quá dài" "Hài" 501 ""` | `INVALID_REQUEST` |
| M | `add-showing 5 3 "2030-06-01 19:00"` | `Created showings #5.` |
| M | `add-showing 5 3 "2030-02-30 19:00"` | `INVALID_REQUEST` |
| M | `add-showing 5 3 "2020-06-01 19:00"` | `A showing must start in the future.` |
| M | `add-showing 999 3 "2030-06-02 19:00"` | `NOT_FOUND: Movie not found.` |
| M | `showings 5` | `#5 Mùa Hè Xanh` |

### Bài 5. Trùng lịch

Suất #5 chiếu ở phòng 3 từ 19:00, dài 110 phút, nên kết thúc lúc 20:50.

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| M | `add-showing 5 3 "2030-06-01 20:49"` | `SHOWING_CONFLICT` |
| M | `add-showing 5 3 "2030-06-01 20:50"` | `Created showings #6.` |
| M | `add-showing 5 1 "2030-06-01 19:00"` | `Created showings #7.` |
| M | `add-showing 5 3 "2030-06-02 08:00" 3 "2030-06-02 09:00"` | `SHOWING_CONFLICT` |
| M | `browse date=2030-06-02` | `No showings found.` |
| M | `add-showing 5 3 "2030-06-02 08:00" 3 "2030-06-02 10:00"` | `Created showings #8 #9.` |

Hai suất chỉ trùng khi khoảng `[bắt đầu, kết thúc)` giao nhau trong cùng một phòng, nên nối sát giờ thì hợp lệ. Với một lô, chỉ cần một suất sai là không suất nào được lưu.

### Bài 6. Sửa suất chiếu khi có người đặt

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| B | `login buyer_a BuyerA1234` | `Logged in as BUYER (user #3).` |
| B | `seats 5` | `2030-06-01 19:00` |
| M | `update-showing 5 starts_at="2030-06-01 18:30"` | `Showing #5 updated to theater #3 at 2030-06-01 18:30.` |
| B | `book 5 C4` | `SHOWING_CHANGED` |
| B | `seats 5` | `2030-06-01 18:30` |
| B | `book 5 C4` | `Booking #2 confirmed.` |
| M | `update-showing 5 theater_id=1` | `SHOWING_HAS_BOOKINGS` |
| B | `cancel-booking 2` | `Booking #2 cancelled.` |
| M | `update-showing 5 starts_at="2030-06-01 18:00"` | `Showing #5 updated to theater #3 at 2030-06-01 18:00.` |
| M | `book 5 C4` | `PERMISSION_DENIED` |

Xong thì bấm Ctrl+C ở cửa sổ Server.

## 4. Điểm còn hạn chế

Nên biết trước để trả lời khi bị hỏi:

- Server **không chặn trùng tên** rạp, phòng hay phim. Tạo hai lần thì có hai bản ghi khác ID.
- **Chưa có xóa** tài khoản, rạp, phòng, phim, suất chiếu; cũng chưa sửa được phim. Đề không yêu cầu các chức năng này.
- **Chưa có lệnh liệt kê tài khoản**. Admin phải nhớ ID hiện ra lúc tạo thì mới dùng được `set-role`.
- Client dòng lệnh không gửi các số 0 hoặc âm, chỉ in `Usage`. Muốn thử phần kiểm tra của server thì phải gửi thẳng qua socket, như kịch bản A5.
