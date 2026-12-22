# Script thuyết trình cuối kỳ (11 slide)

Đi kèm bộ slide `IT4062_Final_Presentation.pptx`. Mỗi slide có lời nói tiếng Anh, bản dịch tiếng Việt và câu hỏi dễ gặp. Lời nói cũng nằm trong phần Notes của từng slide, xem được ở Presenter View.

Bộ slide cũ `IT4062_Implementation_Progress_v2.pptx` (37 slide) nên mở sẵn làm dự phòng: các slide 21–33 có output thật của từng cảnh demo.

## Phân bổ thời gian

| Slide | Nội dung | Thời gian | Kết thúc ở phút |
| --- | --- | --- | --- |
| 1 | Title | 20 giây | 0:20 |
| 2 | Problem and scope | 55 giây | 1:15 |
| 3 | System architecture | 60 giây | 2:15 |
| 4 | Protocol: message and framing | 80 giây | 3:35 |
| 5 | Protocol: actions and states | 55 giây | 4:30 |
| 6 | Booking flow | 60 giây | 5:30 |
| 7 | Concurrency: no double booking | 85 giây | 6:55 |
| 8 | Persistence and reliability | 60 giây | 7:55 |
| 9 | Testing and results | 60 giây | 8:55 |
| 10 | Limitations and future work | 45 giây | 9:40 |
| 11 | Live demo | 25 giây | 10:05 |
| Demo | 5 cảnh | khoảng 7 phút | |

Lời nói dài 991 từ, ứng với khoảng 98 từ mỗi phút. Hãy đọc thử có bấm giờ. Nếu quá giờ, rút ngắn slide 5, 8 và 10 trước; giữ nguyên slide 4 và 7.

---

## Slide 1. Title (20 giây)

![Slide 1](final-slides/s01.png)

**Say (EN)**

> Good morning. We are presenting our project for IT4062: an online movie ticket booking system. The server and the client are written in C and talk over TCP sockets. We will explain the design in about ten minutes, and then show it running.

**Dịch (VI)**

> Em chào thầy cô và các bạn. Nhóm em xin trình bày đồ án môn IT4062: hệ thống đặt vé xem phim trực tuyến. Server và client viết bằng C và giao tiếp qua TCP socket. Chúng em sẽ giải thích thiết kế trong khoảng mười phút, sau đó chạy demo.

## Slide 2. Problem and scope (55 giây)

![Slide 2](final-slides/s02.png)

**Say (EN)**

> Selling a cinema seat over a network is three problems in one. First, TCP gives us a stream of bytes, so we must decide where a message ends. Second, many clients are connected at once, and a slow one must not stop the others. Third, two people may want the same seat, and only one can get it. The rest of this talk follows these three problems. The system has four kinds of users. A guest can only register or log in. A buyer searches, books and cancels. A sales manager adds movies and showings. An administrator manages accounts, roles, cinemas and rooms.

**Dịch (VI)**

> Bán một chỗ ngồi qua mạng là ba bài toán trong một. Thứ nhất, TCP chỉ cho một dòng byte, nên chúng em phải tự quy định một thông điệp kết thúc ở đâu. Thứ hai, nhiều client kết nối cùng lúc, và một client chậm không được làm dừng các client khác. Thứ ba, hai người có thể muốn cùng một ghế, và chỉ một người được nhận. Phần còn lại của bài đi theo ba bài toán này. Hệ thống có bốn loại người dùng. Khách chỉ đăng ký hoặc đăng nhập. Người mua tìm phim, đặt vé và hủy vé. Quản lý bán vé thêm phim và suất chiếu. Quản trị viên quản lý tài khoản, vai trò, rạp và phòng.

## Slide 3. System architecture (60 giây)

![Slide 3](final-slides/s03.png)

**Say (EN)**

> This is a centralized client-server system. The main thread only accepts connections. Each client gets its own worker thread, with its own socket, buffer and login session. All workers share the data, which is six JSON files, and every access goes through one lock. We chose TCP because a booking must arrive complete and in order. We chose one thread per client because the code stays simple: each worker just reads, processes and replies. The limit is one hundred clients. Client number one hundred and one receives SERVER_BUSY.

**Dịch (VI)**

> Đây là hệ thống client-server tập trung. Luồng chính chỉ nhận kết nối. Mỗi client có một luồng worker riêng, với socket, bộ đệm và phiên đăng nhập riêng. Mọi worker dùng chung dữ liệu là sáu tệp JSON, và mọi lần truy cập đều đi qua một khóa. Chúng em chọn TCP vì một lượt đặt vé phải đến đầy đủ và đúng thứ tự. Chúng em chọn mỗi client một luồng vì mã đơn giản: mỗi worker chỉ đọc, xử lý rồi trả lời. Giới hạn là một trăm client. Client thứ một trăm lẻ một nhận SERVER_BUSY.

**Nếu bị hỏi**

- *Why not select() or epoll?*

  > With at most one hundred clients, one thread per client is simpler and fast enough. An event loop would scale better, but the code would be harder to read and to test.

  > (VI) Tối đa một trăm client thì mỗi client một luồng đơn giản hơn và đủ nhanh. Vòng lặp sự kiện mở rộng tốt hơn, nhưng mã khó đọc và khó kiểm thử hơn.

## Slide 4. Protocol: message and framing (80 giây)

![Slide 4](final-slides/s04.png)

**Say (EN)**

> Every message is one JSON object on one line. A request has an id, an action and data. The response repeats the id and has a status, so the client knows which request it answers. The important part is framing. TCP does not keep message boundaries: one recv may return half a message, or one and a half. So we end each message with a line feed. The receiver keeps bytes in a buffer until it finds a line feed, and keeps the rest for the next message. This is safe, because JSON must escape a line feed inside a string. A frame is limited to 4096 bytes. If it is longer, the server skips it, replies MESSAGE_TOO_LARGE and keeps the connection.

**Dịch (VI)**

> Mỗi thông điệp là một đối tượng JSON trên một dòng. Request có id, action và data. Response lặp lại id và có status, nên client biết nó trả lời request nào. Phần quan trọng là tách frame. TCP không giữ ranh giới thông điệp: một lần recv có thể trả về nửa thông điệp, hoặc một thông điệp rưỡi. Vì vậy chúng em kết thúc mỗi thông điệp bằng ký tự xuống dòng LF. Bên nhận giữ byte trong bộ đệm cho đến khi thấy LF, phần dư để dành cho thông điệp sau. Cách này an toàn vì JSON bắt buộc phải escape ký tự xuống dòng trong chuỗi. Một frame dài tối đa 4096 byte. Nếu dài hơn, server bỏ qua, trả MESSAGE_TOO_LARGE và vẫn giữ kết nối.

**Nếu bị hỏi**

- *What if the text itself contains a line feed?*

  > JSON does not allow a raw line feed inside a string. It must be written as backslash n, so a real line feed is always the end of a message.

  > (VI) JSON không cho phép ký tự xuống dòng thô trong chuỗi. Nó phải được viết thành \n, nên một LF thật luôn là điểm kết thúc thông điệp.

- *Why not a length prefix?*

  > Both work. A line feed is easy to read in the trace and easy to test with netcat. Our messages are short text, so we do not need binary data.

  > (VI) Cả hai cách đều được. LF dễ đọc trong trace và dễ thử bằng netcat. Thông điệp của chúng em là văn bản ngắn, không cần dữ liệu nhị phân.

## Slide 5. Protocol: actions and states (55 giây)

![Slide 5](final-slides/s05.png)

**Say (EN)**

> The protocol has nineteen actions in six groups. Every connection starts as a guest, and LOGIN moves it to the logged-in state. The session stores only the user ID. The role is read again from the data for every request. So when an administrator changes a role, the change applies to the very next request, even on an open connection. The client menu hides commands you cannot use, but that is only for convenience: the server always checks. There are seventeen error codes, and a rejected request never changes any data.

**Dịch (VI)**

> Giao thức có mười chín action chia thành sáu nhóm. Mọi kết nối bắt đầu ở trạng thái khách, và LOGIN chuyển sang trạng thái đã đăng nhập. Phiên chỉ lưu ID người dùng. Vai trò được đọc lại từ dữ liệu ở mỗi request. Vì vậy khi quản trị viên đổi vai trò, thay đổi có hiệu lực ngay ở request kế tiếp, kể cả trên kết nối đang mở. Menu của client ẩn những lệnh không dùng được, nhưng chỉ để tiện: server luôn kiểm tra. Có mười bảy mã lỗi, và request bị từ chối không bao giờ làm thay đổi dữ liệu.

**Nếu bị hỏi**

- *Can a modified client skip the role check?*

  > No. The client menu is only for convenience. The server reads the role from its own data for every request.

  > (VI) Không. Menu của client chỉ để tiện dùng. Server đọc vai trò từ dữ liệu của chính nó ở mỗi request.

## Slide 6. Booking flow (60 giây)

![Slide 6](final-slides/s06.png)

**Say (EN)**

> Here is a real booking from our demo. The buyer logs in and asks for the seat map. The reply contains the taken seats, and also the room and start time of the showing. When the buyer books A1 and A2, the client sends that room and time back as expected_showing. Why? Because a manager may move the showing while the buyer is still choosing. The server compares the two. If they differ, it answers SHOWING_CHANGED, and nobody buys a ticket for a time they did not see. If any seat is already taken, the answer is SEAT_UNAVAILABLE and none of the seats is booked.

**Dịch (VI)**

> Đây là một lượt đặt vé thật trong demo. Người mua đăng nhập và xin sơ đồ ghế. Phản hồi có các ghế đã đặt, và cả phòng cùng giờ bắt đầu của suất chiếu. Khi người mua đặt A1 và A2, client gửi lại phòng và giờ đó trong expected_showing. Vì sao? Vì quản lý có thể đổi suất chiếu trong lúc người mua còn đang chọn. Server so sánh hai bên. Nếu khác nhau, server trả SHOWING_CHANGED, nên không ai mua vé cho một giờ mà họ chưa thấy. Nếu có bất kỳ ghế nào đã bị đặt, câu trả lời là SEAT_UNAVAILABLE và không ghế nào được đặt.

**Nếu bị hỏi**

- *What if the reply is lost after the booking is saved?*

  > The booking stays saved. The buyer logs in again and checks the booking list. If the client repeats the request, the seats are already taken, so nothing is sold twice.

  > (VI) Lượt đặt vẫn được lưu. Người mua đăng nhập lại và xem danh sách đặt vé. Nếu client gửi lại request, ghế đã có người đặt nên không bị bán hai lần.

## Slide 7. Concurrency: no double booking (85 giây)

![Slide 7](final-slides/s07.png)

**Say (EN)**

> This is the core of the project. On the left, without a lock: both threads read that B2 is free, then both save. Each thread is correct alone, but the seat is sold twice. On the right is our server. One lock covers the whole sequence: read, check and save. The second request waits, then reads the new data, sees that B2 is taken and saves nothing. It does not even keep B1, which is still free. The lock is a mutex for threads, plus flock for other processes. The trace below is real: both requests arrived in the same millisecond, one got OK and the other SEAT_UNAVAILABLE. We also repeated this with eight clients for two hundred rounds. Every round had exactly one winner.

**Dịch (VI)**

> Đây là phần cốt lõi của đồ án. Bên trái là khi không có khóa: cả hai luồng đều đọc thấy B2 còn trống, rồi cả hai cùng lưu. Từng luồng thì đúng, nhưng ghế bị bán hai lần. Bên phải là server của chúng em. Một khóa bao trọn cả chuỗi: đọc, kiểm tra và lưu. Request thứ hai phải chờ, sau đó đọc dữ liệu mới, thấy B2 đã bị đặt và không lưu gì. Nó cũng không giữ B1, dù ghế này còn trống. Khóa gồm mutex cho các luồng và flock cho các tiến trình khác. Đoạn trace bên dưới là thật: hai request đến trong cùng một mili giây, một bên nhận OK, bên kia nhận SEAT_UNAVAILABLE. Chúng em cũng lặp lại với tám client trong hai trăm vòng. Vòng nào cũng có đúng một người thắng.

**Nếu bị hỏi**

- *Why do you need both a mutex and flock?*

  > The mutex works between threads of one process. flock works between processes, for example a second server using the same data directory.

  > (VI) Mutex có tác dụng giữa các luồng trong một tiến trình. flock có tác dụng giữa các tiến trình, ví dụ một server thứ hai dùng chung thư mục dữ liệu.

- *Is one global lock slow?*

  > Yes, requests wait for each other. We chose it because it is easy to prove correct. The chart on slide nine shows the cost.

  > (VI) Có, các request phải chờ nhau. Chúng em chọn vì dễ chứng minh là đúng. Biểu đồ ở slide 9 cho thấy cái giá của nó.

## Slide 8. Persistence and reliability (60 giây)

![Slide 8](final-slides/s08.png)

**Say (EN)**

> Data must survive failures. We never overwrite a file in place. The server writes a complete temporary file, flushes it with fsync, and then renames it over the old one. A reader sees the old file or the new file, never half of one. The buyer gets OK only after that. The table shows what happens with difficult clients. An unfinished message is closed after thirty seconds, an idle client after thirty minutes. If a client disconnects in the middle of a message, nothing is booked. If the disk cannot be written, the old file stays and the client gets INTERNAL_ERROR.

**Dịch (VI)**

> Dữ liệu phải an toàn khi có sự cố. Chúng em không bao giờ ghi đè trực tiếp lên tệp. Server ghi một tệp tạm đầy đủ, đẩy xuống đĩa bằng fsync, rồi rename để thay tệp cũ. Bên đọc thấy tệp cũ hoặc tệp mới, không bao giờ thấy nửa tệp. Người mua chỉ nhận OK sau bước đó. Bảng cho thấy server xử lý các client khó như thế nào. Thông điệp gửi dở bị đóng sau ba mươi giây, client không hoạt động bị đóng sau ba mươi phút. Nếu client ngắt giữa chừng một thông điệp, không có gì được đặt. Nếu không ghi được đĩa, tệp cũ vẫn còn và client nhận INTERNAL_ERROR.

**Nếu bị hỏi**

- *Is the data safe after a power failure?*

  > The file content is flushed before the rename. We do not flush the directory, so after a sudden power loss the previous version could come back. We have not tested a real power failure.

  > (VI) Nội dung tệp được đẩy xuống đĩa trước khi rename. Chúng em chưa fsync thư mục, nên khi mất điện đột ngột có thể quay về phiên bản trước. Chúng em chưa thử mất điện thật.

## Slide 9. Testing and results (60 giây)

![Slide 9](final-slides/s09.png)

**Say (EN)**

> We have sixty-nine automated tests. They start the real server and send real messages over TCP. All of them pass, also in a build that checks for memory errors. All eleven items of the assignment are covered. The chart shows the price of our simple storage. With no data, a booking takes about five milliseconds, mostly for the disk flush. With ten thousand bookings it takes about thirty-three, because every request reads all files again. This is fine for a small cinema, but it is a real limit.

**Dịch (VI)**

> Chúng em có sáu mươi chín ca kiểm thử tự động. Chúng khởi động server thật và gửi thông điệp thật qua TCP. Tất cả đều đạt, kể cả ở bản build có kiểm tra lỗi bộ nhớ. Cả mười một yêu cầu của đề đều có ca kiểm thử. Biểu đồ cho thấy cái giá của cách lưu trữ đơn giản. Khi chưa có dữ liệu, một lượt đặt mất khoảng năm mili giây, chủ yếu để ghi xuống đĩa. Với mười nghìn lượt đặt thì khoảng ba mươi ba mili giây, vì mỗi request đọc lại toàn bộ tệp. Mức này ổn với rạp nhỏ, nhưng là một giới hạn thật.

**Nếu bị hỏi**

- *Why is a simple read also slow with many bookings?*

  > Because every request loads all six files, even a request that only lists cinemas. A database with indexes would fix this.

  > (VI) Vì mỗi request nạp cả sáu tệp, kể cả request chỉ liệt kê rạp. Cơ sở dữ liệu có chỉ mục sẽ giải quyết việc này.

## Slide 10. Limitations and future work (45 giây)

![Slide 10](final-slides/s10.png)

**Say (EN)**

> We want to be clear about the limits. Traffic is not encrypted and passwords are stored as plain text. These come first: we would add TLS and salted password hashes. One lock and rereading files limit the speed, so the next step is a database and finer locks. There is no payment, so seats cannot be held for a few minutes. And all our tests ran on one computer, so a test on a real network is still to be done.

**Dịch (VI)**

> Chúng em muốn nói rõ các hạn chế. Dữ liệu trên đường truyền chưa mã hóa và mật khẩu đang lưu dạng chữ thường. Đây là việc ưu tiên: thêm TLS và băm mật khẩu có salt. Một khóa chung và việc đọc lại tệp làm giới hạn tốc độ, nên bước tiếp theo là dùng cơ sở dữ liệu và khóa nhỏ hơn. Hệ thống chưa có thanh toán, nên chưa giữ ghế trong vài phút được. Và toàn bộ kiểm thử chạy trên một máy, nên vẫn cần thử trên mạng thật.

**Nếu bị hỏi**

- *Why are passwords stored as plain text?*

  > It is a known weakness, and the first thing we would fix. This version uses test accounts only. The fix is a salted hash such as PBKDF2, together with TLS.

  > (VI) Đây là điểm yếu chúng em biết rõ và là việc đầu tiên sẽ sửa. Bản này chỉ dùng tài khoản thử nghiệm. Cách sửa là băm có salt như PBKDF2, đi cùng TLS.

## Slide 11. Live demo (25 giây)

![Slide 11](final-slides/s11.png)

**Say (EN)**

> Now we will show the system running. There are five short scenes. Please watch the server window: it prints every message it receives and sends. The most important scene is number three, where two buyers ask for the same seat at the same moment.

**Dịch (VI)**

> Bây giờ chúng em sẽ chạy hệ thống. Có năm cảnh ngắn. Mời thầy cô để ý cửa sổ server: nó in mọi thông điệp nhận và gửi. Quan trọng nhất là cảnh số ba, khi hai người mua xin cùng một ghế ở cùng thời điểm.

---

## Demo sau slide 11

Lệnh cụ thể nằm trong [DEMO.md](DEMO.md). Năm cảnh trên slide ứng với các cảnh sau:

| Trên slide | Cảnh trong DEMO.md | Điều cần chỉ ra |
| --- | --- | --- |
| 1. Staff set up the cinema | Cảnh 1 và 2 | Guest bị từ chối, suất chiếu trùng giờ bị từ chối |
| 2. Buyer books seats | Cảnh 3 và 4 | Đặt hai ghế cùng lúc; một ghế đã bán thì cả lượt bị từ chối |
| 3. Two buyers, one seat | Cảnh 5 | Hai `RECV` khác `fd`, một `OK`, một `SEAT_UNAVAILABLE` |
| 4. Raw TCP frames | Cảnh 7 | Hai mảnh được ghép lại; frame dở bị đóng sau 10 giây |
| 5. Restart the server | Cảnh 8 | Lượt đặt vẫn còn sau khi khởi động lại |

DEMO.md ghi khoảng 9 phút cho các cảnh này. Muốn còn khoảng 7 phút, chuẩn bị sẵn tài khoản và rạp trước giờ, chỉ chạy phần phân quyền ở cảnh 1 và phần trùng lịch ở cảnh 2.

Nếu demo lỗi, chuyển sang slide 21–33 của bộ slide cũ và trình bày trên output đã ghi.
