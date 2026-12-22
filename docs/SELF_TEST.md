# Tự kiểm thử hệ thống

Tài liệu này giúp bạn tự chạy, quan sát và kiểm chứng từng cơ chế. Có hai cách, nên làm theo thứ tự:

1. **Chạy kịch bản có sẵn**: một lệnh cho mỗi kịch bản. Script in lệnh được gõ, frame gửi và nhận, kết quả, rồi tự đối chiếu.
2. **Tự gõ tay** trên server có dữ liệu mẫu, để tự mình tạo ra tình huống.

Kịch bản thuyết trình trước lớp nằm ở tài liệu khác: [DEMO.md](DEMO.md).
Kịch bản riêng cho Admin và Manager: [STAFF_TEST.md](STAFF_TEST.md).

## 1. Chuẩn bị

Mở PowerShell tại thư mục dự án, vào WSL rồi build. Mọi lệnh từ đây trở đi gõ trong WSL, tại thư mục dự án.

```powershell
wsl
```

```bash
make
```

## 2. Chạy kịch bản có sẵn

```bash
python3 scripts/scenarios.py list        # xem danh sách
python3 scripts/scenarios.py 6 --pause   # chạy kịch bản 6, bấm Enter để qua từng bước
python3 scripts/scenarios.py 6 7 8       # chạy liền vài kịch bản
python3 scripts/scenarios.py all         # chạy tất cả, khoảng 10 giây
```

Lần đầu nên dùng `--pause`: đoán kết quả trước, rồi mới bấm Enter. Mỗi kịch bản có server, cổng và dữ liệu tạm riêng, chạy xong tự xóa, nên không đụng tới dữ liệu thật.

Cách đọc màn hình:

| Trên màn hình | Ý nghĩa |
| --- | --- |
| `buyer_a> book 2 A1` | Lệnh gõ vào `bin/client` thật, dưới tài khoản buyer_a. |
| `SEND ...` / `RECV ...` | Frame JSON client gửi đi và nhận về. |
| `●` | Giải thích, hoặc một bước không dùng client (socket thô, giết server...). |
| `✓` / `✗ KHÔNG ĐẠT` | Kết quả đối chiếu với mong đợi. |

Các kịch bản và điều cần hiểu sau khi xem:

| Số | Kịch bản | Tự trả lời được câu hỏi |
| --- | --- | --- |
| 1 | Đăng ký, đăng nhập | Người tự đăng ký có role gì? Vì sao sai tên và sai mật khẩu nhận cùng một thông báo? |
| 2 | Phân quyền | Vì sao đổi role có hiệu lực ngay, không cần đăng nhập lại? |
| 3 | Rạp, phòng chiếu | Phòng lớn nhất được bao nhiêu ghế? |
| 4 | Xếp lịch | Suất trước hết 21:30 thì suất sau bắt đầu 21:30 được không? Một suất trong lô sai thì sao? |
| 5 | Tìm và lọc | Nhiều bộ lọc kết hợp với nhau thế nào? |
| 6 | Đặt nhiều ghế | Xin B1 và A2 mà A2 đã bán thì B1 có bị giữ không? |
| 7 | **Tranh ghế cùng lúc** | 8 kết nối cùng xin một ghế thì mấy người được? |
| 8 | Sơ đồ ghế cũ | `expected_showing` để làm gì? |
| 9 | Hủy vé | Hủy vé của người khác thì thấy gì? Bản ghi có bị xóa không? |
| 10 | **Ghép frame** | TCP cắt đôi hoặc dính frame thì server xử lý ra sao? |
| 11 | Timeout | Một client gửi dở rồi treo có làm người khác phải chờ không? |
| 12 | Mất kết nối | Đứt mạng trước khi nhận phản hồi thì vé đã được đặt chưa? |
| 13 | **Server chết đột ngột** | `kill -9` có làm mất vé đã báo thành công không? Không ghi được đĩa thì sao? |
| 14 | Dò mật khẩu | Sai 5 lần rồi nhập đúng có vào được không? |
| 15 | Đủ 100 kết nối | Người thứ 101 nhận được gì? |
| 16 | Log, điểm yếu | Mật khẩu bị che ở đâu và đang lộ ở đâu? |

## 3. Tự gõ tay

Mở bốn cửa sổ WSL tại thư mục dự án.

**Cửa sổ Server** (để yên, quan sát `CONNECT`, `RECV`, `SEND`):

```bash
python3 scripts/scenarios.py sandbox
```

**Cửa sổ A, B và M** (buyer_a, buyer_b, manager), mỗi cửa sổ chạy:

```bash
./bin/client 127.0.0.1 43636
```

Ngoài ra cần một cửa sổ **Phụ** để gõ lệnh Linux. Dữ liệu nằm ở `/tmp/ticket-sandbox/data`. Mỗi lần chạy lại `sandbox`, dữ liệu trở về ban đầu. Thêm `--continue` để giữ dữ liệu.

Làm lần lượt các bài dưới đây. Mã đặt chỗ phụ thuộc thứ tự lệnh; nếu làm lẫn, chạy lại `sandbox` từ đầu.

### Bài 1. Được hết hoặc không được ghế nào

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| A | `login buyer_a BuyerA1234` | `Logged in as BUYER (user #3).` |
| B | `login buyer_b BuyerB1234` | `Logged in as BUYER (user #4).` |
| A | `book 2 A1 A2` | `Booking #2 confirmed.` |
| B | `book 2 B1 A2` | `SEAT_UNAVAILABLE: Seat A2 is already booked.` |
| B | `seats 2` | `XX  XX  A3` |

Hàng B vẫn hiện `B1`: ghế này không bị giữ dù nằm trong lượt đặt hỏng.

### Bài 2. Tự tay tạo tranh ghế

Gõ tay thì hai lệnh luôn đến lần lượt. Mẹo: giữ khóa dữ liệu của server từ bên ngoài, để cả hai lệnh cùng phải xếp hàng. Bạn có 20 giây để gõ ở A và B.

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| Phụ | `flock /tmp/ticket-sandbox/data/.tickets.lock sleep 20` | Không in gì, chờ 20 giây. |
| A | `book 1 B1 B2` | Đứng im, chưa có `RECV`. |
| B | `book 1 B3 B2` | Đứng im. Cửa sổ Server đã in `RECV` của cả hai. |

Hết 20 giây, cả hai cùng nhận trả lời: một bên `Booking #3 confirmed.`, bên kia `SEAT_UNAVAILABLE`. Đây là vùng khóa đang làm việc: đọc, kiểm tra và ghi của mỗi lượt không xen vào nhau. Ai thắng không cố định.

### Bài 3. Sơ đồ ghế cũ

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| M | `login manager Manager1234` | `Logged in as MANAGER (user #2).` |
| B | `seats 3` | `2030-01-15 20:00` |
| M | `update-showing 3 starts_at="2030-01-15 20:30"` | `Showing #3 updated to theater #1 at 2030-01-15 20:30.` |
| B | `book 3 C1` | `SHOWING_CHANGED` |
| B | `seats 3` | `2030-01-15 20:30` |
| B | `book 3 C1` | `Booking #4 confirmed.` |
| M | `update-showing 3 starts_at="2030-01-15 21:00"` | `SHOWING_HAS_BOOKINGS` |

So `expected_showing` trong hai dòng `SEND` của lệnh `book 3 C1`.

### Bài 4. Hủy vé

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| A | `cancel-booking 4` | `NOT_FOUND: Booking not found.` |
| A | `cancel-booking 2` | `Booking #2 cancelled.` |
| A | `bookings` | `CANCELLED` |
| B | `book 2 A1` | `Booking #5 confirmed.` |
| Phụ | `python3 -m json.tool --no-ensure-ascii /tmp/ticket-sandbox/data/bookings.json` | `"status": "CANCELLED"` |

Vé #4 là của buyer_b nên buyer_a được trả lời như thể vé không tồn tại.

### Bài 5. Giết server

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| Phụ | `pkill -9 -f 'bin/server 43636'` | Cửa sổ Server in `Killed`. |
| Server | `python3 scripts/scenarios.py sandbox --continue` | `Giữ dữ liệu của lần trước.` |

Client cũ báo mất kết nối ở lệnh tiếp theo và tự thoát. Mở lại client ở B:

| Cửa sổ | Gõ | Phải thấy |
| --- | --- | --- |
| B | `login buyer_b BuyerB1234` | `Logged in as BUYER (user #4).` |
| B | `seats 2` | `XX  A2  A3` |

Ghế A1 của lượt #5 vẫn còn. Bài này cho thấy dữ liệu còn nguyên khi tiến trình chết, chưa chứng minh trường hợp mất điện.

### Bài 6. Nói chuyện với server bằng byte thô

Gửi ba frame dính nhau, frame giữa sai. Phải thấy ba dòng trả lời theo đúng thứ tự:

```bash
printf '{"id":1,"action":"LOGOUT","data":{}}\nabc\n{"id":2,"action":"FLY","data":{}}\n' | nc -q 1 127.0.0.1 43636
```

Gửi nửa frame, đợi 3 giây rồi gửi nốt. Câu trả lời chỉ xuất hiện sau khi có LF:

```bash
(printf '{"id":7,"action":"LOG'; sleep 3; printf 'OUT","data":{}}\n'; sleep 1) | nc -q 1 127.0.0.1 43636
```

Gửi nửa frame rồi bỏ đó. Sau khoảng 10 giây server tự đóng kết nối và in `TIMEOUT ... incomplete request` (sandbox đặt 10 giây, mặc định là 30):

```bash
time (printf '{"id":8,"action":"GET_SEA'; sleep 12) | nc 127.0.0.1 43636
```

Lệnh `time` báo khoảng 12 giây vì còn chờ `sleep`. Hãy so giờ của dòng `CONNECT` và `TIMEOUT` ở cửa sổ Server.

Xem log và đi tìm mật khẩu: trong `server.log` là `<redacted>`, trong `users.json` là nguyên văn.

```bash
grep action=LOGIN /tmp/ticket-sandbox/data/server.log
grep password /tmp/ticket-sandbox/data/users.json
```

Xong thì bấm Ctrl+C ở cửa sổ Server.

## 4. Phá thử để biết bài kiểm tra có thật

Một bài kiểm tra chỉ đáng tin nếu nó báo lỗi khi hệ thống sai. Đoạn này sao mã nguồn ra `/tmp`, bỏ hết khóa trong bản sao rồi chạy kịch bản 7. Mã nguồn thật không bị sửa.

```bash
mkdir -p /tmp/ticket-broken && cp -r Makefile src include /tmp/ticket-broken/
sed -i '/pthread_mutex_\(un\)\?lock(&store_mutex)/d; s/flock(store->lock_fd, LOCK_EX)/0/' /tmp/ticket-broken/src/server/ticket_store.c
make -C /tmp/ticket-broken
TICKET_TEST_BIN=/tmp/ticket-broken/bin python3 scripts/scenarios.py 7
```

Phải thấy `KHÔNG ĐẠT`: nhiều vòng có hơn một người thắng. Để ý file vẫn có thể không trùng ghế, vì lượt ghi sau đè mất lượt ghi trước: hai người được báo thành công nhưng chỉ một vé được lưu.

Nếu chỉ bỏ mutex và giữ `flock`, kịch bản 7 vẫn đạt. Mỗi request tự `open()` tệp khóa, nên `flock` cũng chặn được các thread với nhau. Mutex là lớp khóa trong tiến trình, còn `flock` chặn thêm tiến trình khác dùng chung thư mục `data`.

## 5. Đọc code tương ứng

| Muốn hiểu | Xem hàm |
| --- | --- |
| Ghép byte thành frame, timeout | `ticket_read_line` trong `src/common/ticket_protocol.c` |
| Mỗi client một thread, giới hạn 100 | `serve`, `client_worker` trong `src/server/main.c` |
| Kiểm tra quyền ở mỗi request | `authorize` trong `src/server/request_handler.c` |
| Che mật khẩu trong log | `redact_passwords` trong `src/server/request_handler.c` |
| Khóa, ghi tệp tạm, `fsync`, `rename` | `ticket_store_open`, `ticket_store_finish` trong `src/server/ticket_store.c` |
| Trùng ghế, sơ đồ cũ, hủy vé | `check_seats` và các hàm sau nó trong `src/server/ticket_booking.c` |
| Trùng lịch chiếu | `check_slot` trong `src/server/ticket_catalog.c` |
| Chặn dò mật khẩu | `login_wait`, `login_failed` trong `src/server/ticket_auth.c` |

## 6. Bộ kiểm thử đầy đủ

```bash
make test
```

69 ca, khoảng 10 giây, kết thúc bằng `OK`. Danh sách từng ca: [TEST_CASES.md](../tests/TEST_CASES.md).

Chưa được kiểm thử ở đâu cả: hai máy vật lý khác nhau, mất điện thật, chạy tải kéo dài.

## Khi gặp sự cố

| Hiện tượng | Cách xử lý |
| --- | --- |
| `Chưa có chương trình trong ...` | Chạy `make`. |
| `Cổng 43636 đang bận` | Còn server khác đang chạy (sandbox hoặc demo). Dừng nó bằng Ctrl+C. |
| Mã đặt chỗ khác tài liệu | Có lệnh sai thứ tự. Chạy lại `sandbox`, không kèm `--continue`. |
| Có dòng `✗` | Đọc frame `RECV` ngay phía trên để biết server thực sự trả gì. |
