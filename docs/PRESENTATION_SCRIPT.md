# Script thuyết trình: Implementation Progress

Tài liệu đi kèm bộ slide `IT4062_Implementation_Progress_v2.pptx` (37 slide). Mỗi slide gồm:

- **Say (EN):** lời nói bằng tiếng Anh, có thể đọc gần như nguyên văn. Câu ngắn, dễ nói, dễ nghe.
- **Dịch (VI):** bản dịch tiếng Việt của đoạn tiếng Anh ngay trên, để hiểu rõ ý trước khi nói. Các câu trả lời mẫu trong phần hỏi đáp cũng có bản dịch.
- **Giải thích (VI):** lý thuyết và thuật ngữ đằng sau slide, để hiểu kỹ trước khi nói và để trả lời câu hỏi.
- **Nếu bị hỏi:** câu hỏi dễ gặp, kèm câu trả lời mẫu bằng tiếng Anh.

Ảnh slide đặt ngay dưới tiêu đề mỗi mục, xuất từ chính bộ slide (thư mục `docs/presentation-slides/`). Nếu sửa slide, cần xuất lại ảnh.

Số liệu trong tài liệu lấy từ code hiện tại trên nhánh `trace-and-docs-sync` và lần chạy demo ngày 22/12/2026 (`docs/demo-report/logs/cli/`), sau khi merge phần lịch sử và hủy vé của nhóm (commit `7c7bde0`).

Điểm mới cần nhớ khi nói:

- Có **19 action**. Mới nhất là `LIST_BOOKINGS` và `CANCEL_BOOKING`: người mua xem lại và hủy vé của mình (cảnh 9, slide 33). Trước đó là `ADD_CINEMA`, `ADD_THEATER`, `LIST_CINEMAS`. Server mới cài **chưa có rạp và phòng nào**; admin phải tạo trước khi manager lên lịch (cảnh 1, slide 22).
- Mật khẩu giờ được **lưu nguyên văn** (plain text) trong `users.json`; PBKDF2 và OpenSSL đã bị bỏ. Nên nói thẳng đây là giới hạn.
- Client có **menu theo vai trò**, xóa màn hình trước mỗi lệnh; `register` thành công thì client **tự đăng nhập** luôn.
- Server từ chối đặt, hủy hoặc xếp suất trong quá khứ; bắt chờ 30 giây sau 5 lần sai mật khẩu; báo `SERVER_BUSY` cho kết nối thứ 101; ngắt client không chịu đọc phản hồi (slide 13).
- 69 test tự động.

## Cách dùng và phân bổ thời gian

| Phần | Slide | Thời gian gợi ý |
| --- | --- | --- |
| Mở đầu | 1–2 | 0,5 phút |
| I. Implementation overview | 3–5 | 2 phút |
| II. Implementation details | 6–13 | 8 phút |
| III. Protocol demo – raw messages | 14–18 | 3 phút |
| IV. Demo scenarios (CLI) | 19–33 | 11–13 phút nếu demo trực tiếp |
| V. Testing & results | 34–37 | 3 phút |

Phần IV có hai cách dùng:

1. **Demo trực tiếp (khuyên dùng):** chiếu slide 20 (sơ đồ kịch bản), rồi chuyển sang terminal và chạy theo `docs/DEMO.md`. Mỗi khi xong một cảnh, có thể quay lại slide của cảnh đó để nhắc ý chính, hoặc bỏ qua.
2. **Demo hỏng hoặc thiếu thời gian:** trình bày thẳng trên slide 21–33. Các slide này là output thật đã ghi lại, nên vẫn đủ bằng chứng.

Nếu chỉ có khoảng 15 phút: nói ngắn phần I, chọn slide 7, 8, 11, 12 ở phần II, chiếu 1 slide trace (16), demo cảnh 1, 3, 5, 7, rồi kết bằng slide 36.

Mẹo khi nói:

- Nói chậm hơn bình thường. Mỗi slide chỉ có một ý chính; câu đầu tiên luôn là ý chính đó.
- Khi chỉ vào trace, đọc to mã lỗi (`NOT_LOGGED_IN`, `SEAT_UNAVAILABLE`…), người nghe sẽ theo kịp.
- Không cần đọc hết chữ trên slide. Script dưới đây cố ý ngắn hơn nội dung slide.

---

## Mở đầu

### Slide 1. Cover

![Slide 1](presentation-slides/s01.png)

**Say (EN)**

> Good morning, everyone. We are the team behind the Online Movie Ticket Booking System.

**Dịch (VI)**

> Chào buổi sáng thầy cô và các bạn. Chúng em là nhóm thực hiện Hệ thống đặt vé xem phim trực tuyến.

### Slide 2. Title

![Slide 2](presentation-slides/s02.png)

**Say (EN)**

> Today we report our implementation progress for IT4062, Network Programming. In the design review we presented the architecture and the protocol. Today we show how we built it, how it behaves under concurrency, and we demonstrate it live on the command line.

**Dịch (VI)**

> Hôm nay chúng em báo cáo tiến độ cài đặt của môn IT4062, Lập trình mạng. Ở buổi review thiết kế, chúng em đã trình bày kiến trúc và giao thức. Hôm nay chúng em sẽ cho thấy đã xây dựng hệ thống như thế nào, hệ thống hoạt động ra sao khi nhiều người dùng cùng lúc, và demo trực tiếp trên dòng lệnh.

**Giải thích (VI)**

Câu mở đầu nên nói rõ ba phần sẽ trình bày: đã xây dựng thế nào, chạy ổn định ra sao khi nhiều người dùng cùng lúc, và demo. Hội đồng sẽ nắm được bố cục trước.

---

## I. Implementation overview

### Slide 3. Divider "Implementation overview"

![Slide 3](presentation-slides/s03.png)

**Say (EN)**

> Let's start with an overview.

**Dịch (VI)**

> Trước tiên là phần tổng quan.

### Slide 4. Progress at a glance

![Slide 4](presentation-slides/s04.png)

**Say (EN)**

> The design from the previous review is now fully implemented in C. All nineteen actions of our protocol work end to end, including booking history and cancellation, which we merged last. We have two programs: a server and a command-line client with a menu for each role, about 3,200 lines of C in total. The server uses one thread per client and stores its data in JSON files. Both programs print every raw message they send and receive, which we will use in the demo. Finally, we have 69 automated tests, and all of them pass, also when the code is built with AddressSanitizer and UndefinedBehaviorSanitizer.

**Dịch (VI)**

> Thiết kế từ buổi review trước giờ đã được cài đặt đầy đủ bằng C. Cả mười chín action của giao thức đều chạy trọn vẹn từ đầu đến cuối, gồm cả xem lịch sử và hủy vé mà chúng em vừa merge. Chúng em có hai chương trình: một server và một client dòng lệnh có menu riêng cho từng vai trò, tổng cộng khoảng 3.200 dòng C. Server dùng một luồng cho mỗi client và lưu dữ liệu trong các tệp JSON. Cả hai chương trình đều in ra mọi thông điệp thô mà chúng gửi và nhận, và chúng em sẽ dùng điều này trong phần demo. Cuối cùng, chúng em có 69 test tự động, và tất cả đều đạt, kể cả khi biên dịch với AddressSanitizer và UndefinedBehaviorSanitizer.

**Giải thích (VI)**

- **End to end:** chức năng chạy trọn vẹn từ client, qua mạng, tới server, ghi dữ liệu, rồi trả lời về client. Không phải chỉ có từng mảnh riêng lẻ.
- **19 protocol actions:** 19 loại yêu cầu mà server hiểu: REGISTER, LOGIN, LOGOUT, SEARCH_MOVIES, BROWSE_MOVIES, GET_SHOWINGS, GET_SEATS, BOOK_TICKETS, LIST_BOOKINGS, CANCEL_BOOKING, LIST_CINEMAS, LIST_THEATERS, ADD_MOVIE, ADD_SHOWING, UPDATE_SHOWING, CREATE_USER, SET_ROLE, ADD_CINEMA, ADD_THEATER (chi tiết trong `docs/PROTOCOL.md`).
- **pthread:** POSIX thread, thư viện luồng chuẩn trên Linux/macOS.
- **AddressSanitizer (ASan):** công cụ của GCC/Clang, chèn thêm mã kiểm tra lúc biên dịch để bắt lỗi bộ nhớ khi chạy: đọc/ghi ngoài mảng, dùng vùng nhớ đã free, rò rỉ bộ nhớ.
- **UndefinedBehaviorSanitizer (UBSan):** bắt các hành vi "không xác định" của C như tràn số nguyên có dấu, dịch bit quá độ rộng, con trỏ lệch.
- "Pass with sanitizers" nghĩa là cả 69 test chạy trên bản build có kiểm tra này mà không có lỗi bộ nhớ nào. Đây là bằng chứng mạnh hơn "chạy thử thấy được".

- **Thư viện:** chỉ còn json-c. OpenSSL đã bị bỏ cùng với PBKDF2 trong lần merge `bde0a53`.

**Nếu bị hỏi**

- *How did you count the lines?* "That is the C source and header files of both programs, without tests and documentation."
  - *Dịch:* Đó là các tệp mã nguồn C và tệp header của cả hai chương trình, không tính test và tài liệu.

### Slide 5. Source code structure

![Slide 5](presentation-slides/s05.png)

**Say (EN)**

> The code has three parts. The client part reads commands and turns them into JSON requests. The shared part, used by both programs, handles the TCP framing, so client and server read and write messages in exactly the same way. The server part is split by responsibility: main.c accepts connections, the request handler checks and dispatches each request, and each business area has its own file: accounts, catalog and booking. Finally, ticket_store.c owns the data files and the lock around every request.

**Dịch (VI)**

> Mã nguồn gồm ba phần. Phần client đọc lệnh và chuyển thành request JSON. Phần dùng chung, được cả hai chương trình sử dụng, lo việc đóng khung thông điệp trên TCP, nên client và server đọc và ghi thông điệp theo đúng một cách. Phần server được chia theo trách nhiệm: main.c nhận kết nối, request handler kiểm tra và điều phối từng request, và mỗi mảng nghiệp vụ có tệp riêng: tài khoản, danh mục phim và đặt vé. Cuối cùng, ticket_store.c quản lý các tệp dữ liệu và khóa bao quanh mỗi request.

**Giải thích (VI)**

- **Framing:** cách tách một dòng byte liên tục thành từng thông điệp riêng. Xem slide 8.
- **Dispatch:** dựa vào tên action để gọi đúng hàm xử lý.
- **Tách theo trách nhiệm (separation of concerns):** mỗi tệp lo một việc, nên dễ đọc, dễ test và dễ chia việc trong nhóm.
- Phần "shared" được link vào cả hai chương trình, nên định dạng thông điệp ở hai đầu chắc chắn giống nhau.

---

## II. Implementation details

### Slide 6. Divider "Implementation details"

![Slide 6](presentation-slides/s06.png)

**Say (EN)**

> Now let's look at the details.

**Dịch (VI)**

> Bây giờ chúng ta đi vào chi tiết.

### Slide 7. Server architecture as implemented

![Slide 7](presentation-slides/s07.png)

**Say (EN)**

> This is the architecture from the design review, now in code. It is a centralized client-server system over TCP. The main thread of the server runs an accept loop. For each new connection it starts one detached thread, the client worker. The worker keeps a small session, basically the id of the logged-in user, and it reads complete messages with two timeouts. Each request goes to the request handler, then to a business module. All data lives in six JSON files. Every request reads, checks and writes the data under one lock, so the clients never interfere with each other.

**Dịch (VI)**

> Đây là kiến trúc từ buổi review thiết kế, giờ đã thành code. Đó là một hệ thống client–server tập trung trên TCP. Luồng chính của server chạy vòng lặp accept. Với mỗi kết nối mới, nó khởi tạo một luồng tách rời (detached), gọi là client worker. Worker giữ một session nhỏ, về cơ bản là id của người dùng đã đăng nhập, và đọc các thông điệp hoàn chỉnh với hai mức thời hạn chờ. Mỗi request đi tới request handler, rồi tới một module nghiệp vụ. Toàn bộ dữ liệu nằm trong sáu tệp JSON. Mỗi request đọc, kiểm tra và ghi dữ liệu dưới cùng một khóa, nên các client không bao giờ ảnh hưởng lẫn nhau.

**Giải thích (VI)**

- **Client–server tập trung:** mọi client nói chuyện với một server duy nhất; server là nơi duy nhất quyết định ghế nào đã được đặt. Kiến trúc P2P không phù hợp vì cần một "trọng tài" cho việc phân ghế.
- **Các bước của server TCP:** `socket()` tạo socket → `bind()` gắn vào cổng (mặc định 123, cần quyền root; demo dùng 43636) trên mọi địa chỉ (`INADDR_ANY`) → `listen()` chuyển sang chế độ chờ kết nối → `accept()` lấy từng kết nối mới ra, mỗi kết nối là một file descriptor (fd) riêng.
- **SO_REUSEADDR:** cho phép khởi động lại server ngay trên cổng cũ, không phải chờ các kết nối cũ ở trạng thái TIME_WAIT hết hạn.
- **Thread-per-client:** mỗi client có một luồng riêng. Ưu điểm: code tuần tự, dễ hiểu (đọc → xử lý → trả lời). Nhược điểm: mỗi luồng tốn bộ nhớ stack, không hợp với hàng chục nghìn kết nối. Server giới hạn 100 client cùng lúc (`MAX_CLIENTS`); kết nối thứ 101 nhận một frame `SERVER_BUSY` rồi bị đóng.
- **Detached thread:** luồng tự giải phóng tài nguyên khi kết thúc, luồng chính không cần `pthread_join`.
- **Session:** trạng thái gắn với một kết nối. Ở đây chỉ là `user_id` (0 nghĩa là chưa đăng nhập). Vai trò (role) không lưu trong session mà đọc lại mỗi request (slide 9).
- **SIGPIPE:** khi ghi vào socket mà phía kia đã đóng, Linux mặc định gửi tín hiệu SIGPIPE làm chết cả process. Server bỏ qua tín hiệu này (`signal(SIGPIPE, SIG_IGN)`), nên `send()` chỉ trả lỗi EPIPE và chỉ luồng đó kết thúc.

**Nếu bị hỏi**

- *Why threads and not select or epoll?* "With at most a hundred clients, one thread per client keeps the code simple and sequential. Every request already runs under one lock, so an event loop would not make it faster. For thousands of clients we would switch to epoll."
  - *Dịch:* Với tối đa một trăm client, một luồng cho mỗi client giúp code đơn giản và tuần tự. Mọi request đều đã chạy dưới một khóa, nên vòng lặp sự kiện cũng không làm nhanh hơn. Với hàng nghìn client, chúng em sẽ chuyển sang epoll.
- *Why did you move from SQLite to JSON files?* Nhóm cần thống nhất lý do thật với thành viên đã thực hiện thay đổi này trước buổi thuyết trình. Gợi ý cách trả lời trung thực: "We wanted no external database dependency and data files we can read directly in the demo. We kept the same guarantees with a global lock and atomic file replacement." Chỉ nói câu này nếu đúng là lý do của nhóm.
  - *Dịch:* Câu gợi ý: chúng em muốn không phụ thuộc vào cơ sở dữ liệu bên ngoài và có tệp dữ liệu đọc trực tiếp được trong demo; các bảo đảm vẫn giữ nhờ khóa toàn cục và thay tệp nguyên tử.

### Slide 8. TCP framing in code

![Slide 8](presentation-slides/s08.png)

**Say (EN)**

> TCP gives us a stream of bytes, not messages. One call to recv may return half a message, or two messages at once. So we need framing. Our rule is simple: each message is one JSON object followed by a line feed, at most 4096 bytes. The reader keeps leftover bytes in a buffer and only returns a message when it sees the line feed. If a line is too long, we drop it up to the next line feed and answer MESSAGE_TOO_LARGE, but we keep the connection open. On the sending side, send_all repeats send until every byte is written. And the trace function prints each frame exactly as it is on the socket.

**Dịch (VI)**

> TCP cho chúng ta một dòng byte, không phải các thông điệp. Một lần gọi recv có thể trả về nửa thông điệp, hoặc hai thông điệp cùng lúc. Vì vậy cần đóng khung (framing). Quy tắc của chúng em rất đơn giản: mỗi thông điệp là một đối tượng JSON kết thúc bằng ký tự xuống dòng (LF), tối đa 4096 byte. Phía đọc giữ phần byte thừa trong bộ đệm và chỉ trả về một thông điệp khi gặp LF. Nếu một dòng quá dài, chúng em bỏ nó đến LF tiếp theo và trả lời MESSAGE_TOO_LARGE, nhưng vẫn giữ kết nối. Ở phía gửi, send_all lặp lại send cho đến khi gửi hết mọi byte. Và hàm trace in ra mỗi frame đúng như nó nằm trên socket.

**Giải thích (VI)**

- **Byte stream:** TCP chỉ bảo đảm byte đến đủ và đúng thứ tự, không giữ ranh giới giữa các lần gửi. Gửi hai lần 50 byte, bên nhận có thể nhận 100 byte một lần, hoặc 30 + 70 byte.
- **Framing / message delimiter:** quy ước để biết một thông điệp kết thúc ở đâu. Có hai kiểu phổ biến: ký tự phân cách (dự án dùng LF, `\n`) hoặc tiền tố độ dài (gửi trước 4 byte độ dài). LF an toàn vì trong JSON, ký tự xuống dòng bên trong chuỗi luôn được viết thành `\n` (hai ký tự), nên LF thật chỉ xuất hiện ở cuối thông điệp. Định dạng này gọi là **JSON Lines**.
- **Partial send:** `send()` có thể chỉ gửi được một phần dữ liệu khi bộ đệm của kernel đầy; nó trả về số byte thật sự đã gửi. `send_all` lặp lại cho đến khi gửi hết.
- **Pipelining:** client gửi nhiều request liên tiếp mà không chờ trả lời. Reader giữ phần thừa sau LF để lần đọc sau dùng tiếp, nên vẫn xử lý đúng từng request.
- **Giới hạn 4096 byte (`TICKET_MESSAGE_MAX`):** chống client gửi dòng dài vô hạn làm cạn bộ nhớ. Con số này tính cả LF. Kết quả tìm kiếm dài được chia trang (tối đa 30 dòng và khoảng 3600 byte mỗi trang) để câu trả lời luôn dưới giới hạn.
- **UTF-8 và json-c:** json-c 0.18 ở chế độ strict không nhận byte UTF-8 thô trong chuỗi. Vì vậy chương trình kiểm tra chuỗi là UTF-8 hợp lệ rồi đổi các ký tự ngoài ASCII thành dạng `\uXXXX` trước khi parse. Nhờ vậy tên phim tiếng Việt vẫn đi qua nguyên vẹn.

**Nếu bị hỏi**

- *Why not a length prefix?* "A line feed delimiter keeps messages human-readable, so we can type them with netcat and read them in the trace. JSON never contains a raw line feed inside a string, so the delimiter is safe."
  - *Dịch:* Dùng LF làm dấu phân cách giúp thông điệp đọc được bằng mắt, nên có thể gõ tay bằng netcat và đọc trong trace. JSON không bao giờ chứa LF thật bên trong chuỗi, nên dấu phân cách này an toàn.
- *What happens if the client sends half a message and stops?* "The worker waits at most 30 seconds for the rest, then closes the connection. We show this in scene 7."
  - *Dịch:* Worker chờ phần còn lại tối đa 30 giây, rồi đóng kết nối. Chúng em cho thấy điều này ở cảnh 7.

### Slide 9. Request dispatch and authorization

![Slide 9](presentation-slides/s09.png)

**Say (EN)**

> All nineteen actions are in one table, with the roles allowed to call each one and the function that handles it. For every request the server does six steps. First it checks the shape of the message: a positive id, an action name and a data object. Then it looks up the action. Then it checks the role. A guest gets NOT_LOGGED_IN; a wrong role gets PERMISSION_DENIED. The important point is that the role is read again from users.json on every request, so when the admin changes a role, it takes effect on the very next request. Then the module validates every field and does the work, and the reply echoes the same id. Every request and reply is also written to the log.

**Dịch (VI)**

> Cả mười chín action nằm trong một bảng, cùng với các vai trò được phép gọi và hàm xử lý tương ứng. Với mỗi request, server làm sáu bước. Đầu tiên nó kiểm tra hình dạng thông điệp: một id dương, một tên action và một đối tượng data. Sau đó nó tra tên action. Rồi kiểm tra vai trò. Khách chưa đăng nhập nhận NOT_LOGGED_IN; sai vai trò nhận PERMISSION_DENIED. Điểm quan trọng là vai trò được đọc lại từ users.json ở mọi request, nên khi admin đổi vai trò của ai đó, thay đổi có hiệu lực ngay từ request tiếp theo. Sau đó module kiểm tra từng trường và thực hiện công việc, và câu trả lời gửi lại đúng id đó. Mọi request và reply cũng được ghi vào log.

**Giải thích (VI)**

- **Dispatch table:** bảng tra cứu `tên action → (vai trò được phép, hàm xử lý)`. Thêm action mới chỉ cần thêm một dòng, không phải viết thêm chuỗi `if/else`.
- **Role mask:** mỗi vai trò là một bit (GUEST, BUYER, MANAGER, ADMIN); "BUYER | MANAGER" nghĩa là cả hai được phép. Kiểm tra quyền chỉ cần một phép AND bit.
- **Authentication và authorization:** xác thực (anh là ai: LOGIN) khác với phân quyền (anh được làm gì: kiểm tra role mỗi request).
- **Request id (correlation id):** client đánh số mỗi request; server trả lời kèm đúng số đó, nên client biết câu trả lời nào ứng với câu hỏi nào.
- **Đọc lại role mỗi lần:** nếu cache role trong session, người bị hạ quyền vẫn giữ quyền cũ cho đến khi đăng nhập lại. Đọc lại trong cùng khóa với handler nên không có khoảng hở giữa lúc kiểm tra quyền và lúc thực hiện.
- **Mã lỗi chính:** `INVALID_REQUEST` (sai định dạng), `UNKNOWN_ACTION`, `NOT_LOGGED_IN`, `PERMISSION_DENIED`, `NOT_FOUND`, `SEAT_UNAVAILABLE`, `SHOWING_CHANGED`, `SHOWING_CONFLICT`, `SHOWING_STARTED`, `TOO_MANY_ATTEMPTS`, `SERVER_BUSY`, `MESSAGE_TOO_LARGE`, `INTERNAL_ERROR`.

### Slide 10. Data files on disk

![Slide 10](presentation-slides/s10.png)

**Say (EN)**

> After merging our latest main branch, the data is stored in six JSON files that follow the data model from the design: movies, showings, theaters, cinemas, users and bookings. A booking row holds the user, the showing, its list of seats and a status: confirmed or cancelled. Cinemas and theaters start empty; the admin adds them. For users, this build stores the password as it was sent, in plain text. The earlier PBKDF2 hashing was removed in a merge, and we list that as a known limit. A seat is just a label like A1, checked against the rows and columns of the theater. Our core rule is: a seat has at most one confirmed booking in a showing. Without a database, we keep this rule by doing the check and the write inside one lock. That is the next slide.

**Dịch (VI)**

> Sau khi merge nhánh main mới nhất, dữ liệu được lưu trong sáu tệp JSON theo đúng mô hình dữ liệu trong thiết kế: phim, suất chiếu, phòng chiếu, rạp, người dùng và vé đã đặt. Một dòng booking chứa người đặt, suất chiếu, danh sách ghế và trạng thái: đã xác nhận hoặc đã hủy. Rạp và phòng chiếu ban đầu trống; admin thêm vào. Với người dùng, bản này lưu mật khẩu đúng như khi gửi, dạng văn bản thường. Phần băm PBKDF2 trước đây đã bị bỏ trong một lần merge, và chúng em ghi nhận đó là một giới hạn. Một ghế chỉ là một nhãn như A1, được kiểm tra theo số hàng và số cột của phòng. Quy tắc cốt lõi là: mỗi ghế có tối đa một lượt đặt đã xác nhận trong một suất chiếu. Không có cơ sở dữ liệu, chúng em giữ quy tắc này bằng cách kiểm tra và ghi bên trong cùng một khóa. Đó là slide tiếp theo.

**Giải thích (VI)**

- **Mật khẩu plain text:** mỗi dòng trong `users.json` có `id`, `username`, `role`, `password`. Lúc đăng nhập server so sánh bằng `strcmp`. Ai đọc được thư mục `data/` là biết mật khẩu, nên trong demo chỉ in tên trường, không in giá trị.
- **Cách làm đúng (để trả lời nếu bị hỏi):** lưu hash một chiều chậm có salt, ví dụ PBKDF2-HMAC-SHA256 với salt ngẫu nhiên riêng cho mỗi tài khoản; lúc đăng nhập băm lại rồi so sánh. Nhánh trước đã làm vậy; lần merge `bde0a53` của nhóm bỏ đi. Đưa lại là bước tiếp theo (slide 36).
- **cinemas.json / theaters.json:** server mới cài không có dòng nào; admin tạo bằng `ADD_CINEMA` (tên, địa điểm) và `ADD_THEATER` (rạp, tên phòng, 1–26 hàng, 1–20 cột).
- **Invariant (bất biến):** điều kiện luôn phải đúng với dữ liệu, ở đây là "mỗi ghế có tối đa một booking `CONFIRMED` trong một suất". Booking `CANCELLED` vẫn nằm trong tệp nhưng không chiếm ghế. Với SQL có thể dùng ràng buộc PRIMARY KEY; với tệp JSON phải tự bảo đảm bằng khóa.

### Slide 11. One request = one critical section

![Slide 11](presentation-slides/s11.png)

**Say (EN)**

> This slide is the heart of our concurrency design. Every request of every client goes through the same six steps. First we lock: a mutex for the threads inside the server, and flock on a lock file for any other process. Then we load the six files, check the role, and run the handler on the data in memory. Only if the result is OK, we write the one file that changed: to a temporary file, fsync, then rename over the old file. Then we unlock and reply. Because the check and the write happen inside the same lock, two buyers can never both see a seat as free. Because of rename, a file is never half-written. The cost is that requests are served one at a time, so a quick request waits for the one ahead of it.

**Dịch (VI)**

> Slide này là trái tim của thiết kế xử lý đồng thời. Mọi request của mọi client đều đi qua cùng sáu bước. Đầu tiên là khóa: một mutex cho các luồng bên trong server, và flock trên một tệp khóa cho mọi process khác. Sau đó nạp sáu tệp, kiểm tra vai trò, và chạy handler trên dữ liệu trong bộ nhớ. Chỉ khi kết quả là OK, chúng em mới ghi đúng một tệp đã thay đổi: ghi ra tệp tạm, fsync, rồi rename đè lên tệp cũ. Sau đó mở khóa và trả lời. Vì bước kiểm tra và bước ghi nằm trong cùng một khóa, hai người mua không bao giờ cùng thấy một ghế còn trống. Nhờ rename, một tệp không bao giờ bị ghi dở. Cái giá phải trả là các request được phục vụ lần lượt từng cái, nên một request nhanh phải chờ request đứng trước nó.

**Giải thích (VI)**

- **Race condition (điều kiện tranh chấp):** kết quả phụ thuộc vào thứ tự chạy của các luồng. Ví dụ kinh điển ở đây là **check-then-act**: luồng A kiểm tra thấy ghế B2 trống, luồng B cũng kiểm tra thấy trống, rồi cả hai cùng ghi; kết quả là bán trùng ghế.
- **Critical section (vùng găng):** đoạn code mà tại một thời điểm chỉ một luồng được chạy. Đặt cả bước kiểm tra lẫn bước ghi vào cùng một vùng găng thì không còn khoảng hở để luồng khác chen vào.
- **Mutex:** khóa loại trừ lẫn nhau giữa các luồng *trong cùng một process*.
- **flock(LOCK_EX):** khóa độc quyền trên một tệp (`data/.tickets.lock`), có tác dụng giữa *các process khác nhau*, ví dụ khi chạy nhầm hai server trên cùng thư mục dữ liệu. Đây là khóa tư vấn (advisory lock): chỉ có tác dụng với các chương trình cùng tự giác gọi flock.
- **Ghi nguyên tử bằng rename:** ghi toàn bộ dữ liệu mới ra tệp tạm (`mkstemp`), `fsync` để chắc dữ liệu đã xuống đĩa, rồi `rename()` đè lên tệp cũ. Trên POSIX, rename trong cùng một hệ thống tệp là nguyên tử: ai đọc tệp cũng chỉ thấy bản cũ hoặc bản mới, không bao giờ thấy bản ghi dở. Nếu có lỗi ở bất kỳ bước nào, tệp cũ vẫn còn nguyên.
- **fsync:** buộc hệ điều hành ghi dữ liệu từ bộ đệm xuống đĩa ngay, tránh mất dữ liệu khi mất điện.
- **Đánh đổi (trade-off):** một khóa toàn cục rất đơn giản và đúng, nhưng biến mọi request thành tuần tự (serialization). Với quy mô bài tập thì chấp nhận được. Cải tiến có thể làm: khóa theo từng suất chiếu. Nếu sau này đưa lại băm mật khẩu (vốn cố ý chậm), nên băm bên ngoài khóa.
- **Test 55:** test giữ sẵn flock từ một process khác, gửi BOOK_TICKETS, kiểm tra server chờ đến khi khóa được nhả rồi mới đặt thành công.

**Nếu bị hỏi**

- *Isn't one global lock slow?* "Yes, requests are serialized. In our trace most requests take about one millisecond, so this is fine for our scale. Locking per showing would let bookings for different showings run in parallel."
  - *Dịch:* Đúng, các request được xử lý tuần tự. Trong trace, phần lớn request mất khoảng một mili giây, nên phù hợp với quy mô của chúng em. Khóa theo từng suất chiếu sẽ cho phép đặt vé ở các suất khác nhau chạy song song.
- *Why do you need flock if you already have a mutex?* "The mutex only protects threads in one process. flock also stops a second process, for example a second server started on the same data directory, from writing at the same time."
  - *Dịch:* Mutex chỉ bảo vệ các luồng trong một process. flock còn ngăn một process thứ hai, ví dụ một server khác chạy trên cùng thư mục dữ liệu, ghi cùng lúc.
- *What if the server crashes in the middle of a write?* "The new data goes to a temporary file first. The old file is replaced only by rename, which is atomic. So after a crash we have either the old file or the new one, never a broken one."
  - *Dịch:* Dữ liệu mới được ghi ra tệp tạm trước. Tệp cũ chỉ bị thay bằng rename, vốn là thao tác nguyên tử. Vì vậy sau khi sập, chúng em có hoặc tệp cũ hoặc tệp mới, không bao giờ có tệp hỏng.

### Slide 12. Atomic multi-seat booking

![Slide 12](presentation-slides/s12.png)

**Say (EN)**

> Here is a real booking request from our demo. The buyer asks for two seats, A1 and A2, of showing 2. The client also sends expected_showing: the room and time it showed in the seat map. Inside the critical section the server first checks that the showing still has this room and time. If the manager changed it in the meantime, the reply is SHOWING_CHANGED, and the buyer has to reopen the map. Then the server checks every seat. Only if all seats are free does it write one booking with all the seats. Any error returns before the write, so a buyer never gets only part of the seats.

**Dịch (VI)**

> Đây là một request đặt vé thật từ buổi demo. Người mua yêu cầu hai ghế A1 và A2 của suất chiếu 2. Client gửi kèm expected_showing: phòng và giờ chiếu mà nó đã hiển thị trên sơ đồ ghế. Bên trong vùng găng, server trước tiên kiểm tra suất chiếu vẫn ở đúng phòng và giờ đó. Nếu trong lúc đó manager đã đổi lịch, câu trả lời là SHOWING_CHANGED và người mua phải mở lại sơ đồ ghế. Sau đó server kiểm tra từng ghế. Chỉ khi tất cả ghế đều trống, nó mới ghi một booking gồm toàn bộ các ghế. Bất kỳ lỗi nào cũng trả về trước bước ghi, nên người mua không bao giờ chỉ nhận được một phần số ghế.

**Giải thích (VI)**

- **Atomicity (tính nguyên tử, chữ A trong ACID):** "tất cả hoặc không có gì". Đặt 2 ghế mà 1 ghế đã bị lấy thì cả yêu cầu thất bại, không giữ lại ghế còn lại.
- **expected_showing và optimistic concurrency control (kiểm soát đồng thời lạc quan):** client không khóa gì trong lúc người dùng xem sơ đồ ghế. Khi đặt, client gửi kèm "phiên bản" dữ liệu nó đã thấy (phòng và giờ chiếu). Server so sánh: nếu dữ liệu đã đổi thì từ chối và yêu cầu tải lại. Cách này tránh việc người mua đặt vé cho một giờ chiếu họ không hề chọn.
- **Lost update:** một người ghi đè thay đổi của người khác mà không biết. Kiểm tra expected_showing ngăn trường hợp này.
- Giới hạn tối đa 10 ghế mỗi request (`TICKET_BATCH_MAX`), cũng áp dụng cho số suất trong một lần ADD_SHOWING.

### Slide 13. Reliability of the server

![Slide 13](presentation-slides/s13.png)

**Say (EN)**

> A network server must survive bad clients. Every case in this table was triggered on purpose, by a test or in the demo. An idle client is closed after thirty minutes. A client that starts a message and never finishes it gets thirty seconds; in the demo we set ten seconds, and the server closed the socket after ten point zero seconds. Split and pipelined frames are joined correctly. A frame that is too large is rejected, but the connection stays usable. When the server runs out of file descriptors, accept fails, the error is logged, and the server keeps accepting. A client that disconnects in the middle never leaves a half booking. If writing to disk fails, the old file stays and the client gets INTERNAL_ERROR. The last three rows protect the server from abuse. Client number 101 gets a SERVER_BUSY message instead of a silent close. A client that never reads its replies is cut off. And after five wrong passwords, the same address must wait thirty seconds for that username.

**Dịch (VI)**

> Một server mạng phải chịu được các client xấu. Mọi trường hợp trong bảng này đều được cố ý tạo ra, bằng test hoặc trong demo. Client không hoạt động bị đóng kết nối sau ba mươi phút. Client bắt đầu gửi một thông điệp mà không bao giờ gửi xong có ba mươi giây; trong demo chúng em đặt mười giây, và server đã đóng socket sau đúng mười phẩy không giây. Các frame bị chia nhỏ hoặc gửi dồn được ghép đúng. Frame quá lớn bị từ chối nhưng kết nối vẫn dùng tiếp được. Khi server hết file descriptor, accept báo lỗi, lỗi được ghi log, và server vẫn tiếp tục nhận kết nối. Client ngắt kết nối giữa chừng không bao giờ để lại nửa booking. Nếu ghi đĩa thất bại, tệp cũ vẫn còn và client nhận INTERNAL_ERROR. Ba dòng cuối bảo vệ server khỏi bị lạm dụng. Client thứ 101 nhận thông báo SERVER_BUSY thay vì bị đóng trong im lặng. Client không bao giờ đọc phản hồi sẽ bị ngắt. Và sau năm lần sai mật khẩu, cùng một địa chỉ phải chờ ba mươi giây cho tên tài khoản đó.

**Giải thích (VI)**

- **poll():** chờ đến khi socket có dữ liệu để đọc, có thời hạn. Dùng `poll` thay vì `select` vì `select` chỉ xử lý được fd nhỏ hơn `FD_SETSIZE` (thường 1024).
- **Idle timeout và frame timeout:** chống chiếm dụng tài nguyên. Kiểu tấn công **Slowloris** gửi rất chậm từng mẩu nhỏ để giữ kết nối mãi; nếu không có frame timeout, mỗi kết nối như vậy giữ một luồng mãi mãi. Cấu hình qua biến môi trường `TICKET_IDLE_TIMEOUT` và `TICKET_FRAME_TIMEOUT`.
- **File descriptor (fd) và EMFILE:** mỗi socket, tệp đang mở là một fd. Mỗi process có giới hạn số fd (`ulimit -n`). Khi hết, `accept()` trả lỗi EMFILE. Server ghi log, nghỉ 100 ms để không quay vòng tốn CPU, rồi tiếp tục; các client đang kết nối không bị ảnh hưởng. Test 59 tạo đúng tình huống này.
- **SO_SNDTIMEO:** thời hạn cho `send()`. Nếu client không đọc, bộ đệm TCP đầy và `send()` bị chặn; hết 30 giây thì `send()` trả lỗi, server ghi `SEND_FAILED` và giải phóng luồng.
- **Brute force (dò mật khẩu):** server đếm lần sai theo cặp địa chỉ IP và username, giữ trong bộ nhớ. Sau 5 lần sai, kể cả mật khẩu đúng cũng bị từ chối trong 30 giây, nếu không việc dò vẫn tiếp tục được. Phải tính cả IP để người lạ ở máy khác không khóa được tài khoản của người dùng thật. Ngoại lệ là giao diện web: mọi trình duyệt dùng chung một bridge có cùng địa chỉ IP trong mắt server. Hạn chế: kẻ tấn công có nhiều địa chỉ IP vẫn dò được nhanh hơn, và bộ đếm mất khi khởi động lại server.
- **Graceful degradation:** khi có lỗi, hệ thống vẫn chạy ở mức tốt nhất có thể thay vì chết hẳn.

---

## III. Protocol demo – raw messages

### Slide 14. Divider "Protocol demo: raw messages"

![Slide 14](presentation-slides/s14.png)

**Say (EN)**

> Next, we show the protocol itself: the raw messages on the wire.

**Dịch (VI)**

> Tiếp theo, chúng em cho thấy chính giao thức: các thông điệp thô đi trên đường truyền.

### Slide 15. Where every message is printed

![Slide 15](presentation-slides/s15.png)

**Say (EN)**

> One requirement is to log every message sent and received. We print it in one shared function, trace_frame. On the sending side it is called after the frame is built and just before it goes to the socket. On the receiving side it is called as soon as the line feed arrives, before any parsing. So what you see after the bar is exactly the bytes on the socket. Nothing is re-encoded or shortened. The server also prints the socket number, fd, so we can tell clients apart. Test 58 checks that every client SEND line equals a server RECV line.

**Dịch (VI)**

> Một yêu cầu của đề bài là ghi log mọi thông điệp gửi và nhận. Chúng em in nó trong một hàm dùng chung là trace_frame. Ở phía gửi, hàm được gọi sau khi frame đã được tạo và ngay trước khi đưa xuống socket. Ở phía nhận, hàm được gọi ngay khi LF đến, trước mọi bước phân tích. Vì vậy những gì thấy sau dấu gạch đứng chính là các byte trên socket. Không có gì bị mã hóa lại hay cắt bớt. Server còn in số socket, tức fd, để phân biệt các client. Test 58 kiểm tra rằng mọi dòng SEND của client đều trùng với một dòng RECV của server.

**Giải thích (VI)**

- Hai nơi ghi lại thông điệp: màn hình console (trace thô, có cả mật khẩu vì đây là bằng chứng giao thức cho demo) và tệp `data/server.log` (mật khẩu được thay bằng `<redacted>`). Tắt trace bằng `TICKET_TRACE=0`.
- In "trước send" và "ngay khi có LF" có nghĩa là log phản ánh đúng thứ thật sự đi trên mạng, chứ không phải dữ liệu sau khi chương trình đã diễn giải.
- **fd trên server:** mỗi kết nối có một số fd khác nhau (4, 5, 6…), nên khi nhiều client chạy cùng lúc vẫn biết dòng nào của ai.

**Nếu bị hỏi**

- *Is it safe to print passwords?* "Only on the demo console, to prove the bytes on the wire. The log file on disk redacts passwords. In production we would turn the trace off and use TLS."
  - *Dịch:* Chỉ in trên console khi demo, để chứng minh các byte trên đường truyền. Tệp log trên đĩa che mật khẩu. Khi triển khai thật, chúng em sẽ tắt trace và dùng TLS.

### Slide 16. Admin: guest error, create account, set role

![Slide 16](presentation-slides/s16.png)

**Say (EN)**

> This is the admin terminal from our rehearsal. Red lines are requests, printed just before sending. Blue lines are replies. Grey lines are the normal output of the CLI. The first command is sent before login, so the server answers NOT_LOGGED_IN with the same id, one. Then the admin logs in, creates the manager account and gives it the MANAGER role. Two mistakes are refused: user 999 does not exist, and the only admin cannot remove their own admin role.

**Dịch (VI)**

> Đây là terminal của admin trong buổi chạy thử. Dòng màu đỏ là request, được in ngay trước khi gửi. Dòng màu xanh là reply. Dòng màu xám là output bình thường của CLI. Lệnh đầu tiên được gửi trước khi đăng nhập, nên server trả lời NOT_LOGGED_IN với cùng id là một. Sau đó admin đăng nhập, tạo tài khoản manager và cấp vai trò MANAGER. Hai thao tác sai bị từ chối: người dùng 999 không tồn tại, và admin duy nhất không thể tự bỏ quyền admin của mình.

**Giải thích (VI)**

- Chỉ cho hội đồng thấy cặp `id`: request `"id":1` và reply `"id":1`. Đây là cách ghép request với reply.
- Mỗi lệnh chỉ mất khoảng 1 ms từ SEND đến RECV, kể cả LOGIN, vì bản này không còn băm mật khẩu.
- Trên client thật, mỗi lệnh xóa màn hình và vẽ lại menu trước khi gửi, nên dòng SEND/RECV và kết quả hiện ngay dưới menu. Slide chỉ giữ phần trace.
- "At least one admin account must remain": quy tắc nghiệp vụ, để hệ thống không bao giờ mất quyền quản trị.

### Slide 17. Manager: add movie, announce and update showings

![Slide 17](presentation-slides/s17.png)

**Say (EN)**

> The manager terminal. The movie title is Vietnamese, and you can see it is sent and stored as UTF-8 without any change. One ADD_SHOWING request carries three slots, and the server returns three ids in the same order. UPDATE_SHOWING moves showing 2 to room 4. The last request tries a slot at 19:59 in room 1, but the 18:00 showing of a 120-minute film is still running, so the server answers SHOWING_CONFLICT.

**Dịch (VI)**

> Terminal của manager. Tên phim là tiếng Việt, và có thể thấy nó được gửi và lưu dưới dạng UTF-8 mà không bị thay đổi. Một request ADD_SHOWING mang ba khung giờ, và server trả về ba id theo đúng thứ tự. UPDATE_SHOWING chuyển suất 2 sang phòng 4. Request cuối cùng thử một suất lúc 19:59 ở phòng 1, nhưng suất 18:00 của bộ phim dài 120 phút vẫn đang chiếu, nên server trả lời SHOWING_CONFLICT.

**Giải thích (VI)**

- **Kiểm tra trùng lịch:** hai suất trong cùng phòng trùng nhau khi khoảng `[giờ bắt đầu, giờ bắt đầu + thời lượng)` giao nhau. Suất 18:00 dài 120 phút kết thúc lúc 20:00, nên suất 20:00 hợp lệ (nối đúng biên) còn 19:59 thì không.
- **Batch (lô):** nhiều suất trong một request. Cả lô cũng là "tất cả hoặc không có gì".

### Slide 18. Buyer: search, seat map, book two seats, then a taken seat

![Slide 18](presentation-slides/s18.png)

**Say (EN)**

> The buyer terminal. Search ignores upper and lower case, also for Vietnamese letters. GET_SEATS returns the layout, the booked seats and a snapshot of the showing. The client sends this snapshot back as expected_showing and books A1 and A2 in one request. The next seat map shows both as booked, and asking for A2 again fails with SEAT_UNAVAILABLE.

**Dịch (VI)**

> Terminal của người mua. Tìm kiếm không phân biệt chữ hoa chữ thường, kể cả với chữ tiếng Việt. GET_SEATS trả về bố cục phòng, các ghế đã đặt và ảnh chụp thông tin suất chiếu. Client gửi lại ảnh chụp này dưới dạng expected_showing và đặt A1, A2 trong một request. Sơ đồ ghế tiếp theo hiển thị cả hai ghế đã được đặt, và yêu cầu đặt lại A2 thất bại với SEAT_UNAVAILABLE.

**Giải thích (VI)**

- **Tìm kiếm không phân biệt hoa thường với tiếng Việt:** "đẠI dƯƠNG" vẫn tìm ra "Đại Dương". Cần chuyển sang ký tự rộng (`wchar_t`, `towlower`) vì chữ có dấu chiếm nhiều byte trong UTF-8.
- **Snapshot:** bản chụp trạng thái của suất chiếu (phòng, giờ) tại lúc xem. Đây chính là dữ liệu dùng cho kiểm soát đồng thời lạc quan ở slide 12.

---

## IV. Demo scenarios (CLI)

### Slide 19. Divider "Demo scenarios on the CLI"

![Slide 19](presentation-slides/s19.png)

**Say (EN)**

> Now the live demo, on the command line.

**Dịch (VI)**

> Bây giờ là phần demo trực tiếp trên dòng lệnh.

### Slide 20. Demo setup and scenario map

![Slide 20](presentation-slides/s20.png)

**Say (EN)**

> We start the server on port 43636 with an empty data directory and open five terminals: the server, one staff client for the admin and the manager, two buyers, and an observer for shell commands. We will run nine short scenes. The data directory is empty, so there are no cinemas or rooms yet: the admin creates them in scene 1. Each one proves a part of the rubric, shown in the last column.

**Dịch (VI)**

> Chúng em khởi động server trên cổng 43636 với thư mục dữ liệu trống và mở năm terminal: server, một client cho nhân viên dùng cho cả admin và manager, hai người mua, và một terminal quan sát để chạy lệnh shell. Chúng em sẽ chạy chín cảnh ngắn. Thư mục dữ liệu trống nên chưa có rạp hay phòng nào: admin tạo chúng ở cảnh 1. Mỗi cảnh chứng minh một phần của tiêu chí chấm điểm, ghi ở cột cuối.

**Giải thích (VI)**

Đây là slide để định hướng người nghe trước khi chuyển sang terminal. Sau slide này nên chuyển ngay sang demo trực tiếp theo `docs/DEMO.md`. Năm terminal nên xếp cạnh nhau với cỡ chữ lớn để hội đồng đọc được.

**Câu chuyển cảnh khi demo hỏng**

> The live run did not work as expected, so let me show the same scene from our recorded rehearsal.

**Dịch (VI)**

> Lần chạy trực tiếp không như mong đợi, nên em xin trình bày cùng cảnh này từ bản ghi buổi chạy thử.

### Slide 21. Scene 1 · Admin: accounts and roles

![Slide 21](presentation-slides/s21.png)

**Say (EN)**

> First, without logging in, I try to search. The server refuses: NOT_LOGGED_IN. Now I log in as admin, create the manager account, which starts as a buyer, and promote it to manager. If I try a user that does not exist, I get NOT_FOUND. And if I try to demote the only admin, the server refuses.

**Dịch (VI)**

> Đầu tiên, khi chưa đăng nhập, em thử tìm kiếm. Server từ chối: NOT_LOGGED_IN. Giờ em đăng nhập bằng admin, tạo tài khoản manager, ban đầu có vai trò buyer, rồi nâng lên manager. Nếu em thử với một người dùng không tồn tại, em nhận NOT_FOUND. Và nếu em thử hạ quyền admin duy nhất, server từ chối.

**Giải thích (VI)**

Client hiện menu theo vai trò: `Movie tickets | Guest` lúc đầu, `Admin (user #1)` sau khi đăng nhập. Mỗi lệnh xóa màn hình và vẽ lại menu trước khi gửi, rồi in dòng SEND, RECV và kết quả ngay bên dưới. Kết quả của lệnh trước bị xóa khỏi màn hình khi gõ lệnh mới; muốn xem lại thì nhìn terminal server hoặc `data/server.log`. `help` in cú pháp đầy đủ của mọi lệnh, `clear` chỉ vẽ lại menu.

### Slide 22. Scene 1 · Admin: cinemas and theaters

![Slide 22](presentation-slides/s22.png)

**Say (EN)**

> A new server has no cinemas and no rooms, so the admin creates them first. I add two cinemas, Hanoi and Da Nang, and two rooms in each, with their rows and columns. theaters lists the four rooms; the manager will use them in the next scene. Then I log out, and the client shows the guest menu again.

**Dịch (VI)**

> Server mới chưa có rạp và phòng nào, nên admin tạo trước. Em thêm hai rạp, Hà Nội và Đà Nẵng, mỗi rạp hai phòng, kèm số hàng và số cột. Lệnh theaters liệt kê bốn phòng; manager sẽ dùng chúng ở cảnh tiếp theo. Sau đó em đăng xuất, và client hiện lại menu của khách.

**Giải thích (VI)**

- Cú pháp: `add-cinema "<tên>" "<địa điểm>"`, `add-theater <cinema_id> "<tên phòng>" <số hàng> <số cột>`. Hàng từ 1 đến 26 (A–Z), cột từ 1 đến 20.
- Chỉ ADMIN được gọi `ADD_CINEMA` và `ADD_THEATER`; `LIST_CINEMAS` và `LIST_THEATERS` thì mọi vai trò đều xem được.
- Nếu quên bước này, `add-showing` ở cảnh 2 sẽ nhận `NOT_FOUND` vì phòng không tồn tại.
- Test 61 kiểm tra dữ liệu sai: tên hoặc địa điểm rỗng, quá dài hoặc sai kiểu; số hàng 0 hoặc 27, số cột 0 hoặc 21; rạp không tồn tại → `NOT_FOUND`; và không có dòng nào bị ghi khi lỗi. Test 62 đặt vé qua CLI ở phòng do admin vừa tạo.

**Nếu bị hỏi**

- *Why does the admin create rooms, not the manager?* "That is how our teammate split the roles: the admin sets up the venues once, and the manager plans showings in them."
  - *Dịch:* Đó là cách nhóm chia vai trò: admin thiết lập rạp và phòng một lần, manager lên lịch suất chiếu trong các phòng đó.

### Slide 23. Scene 2 · Manager: movies and showings

![Slide 23](presentation-slides/s23.png)

**Say (EN)**

> The same client logs in as manager. theaters lists the four rooms the admin just created. I add a movie with a Vietnamese title. One add-showing command announces three showings at once. Showings 1 and 3 are in the same room and touch exactly at the end of the film. Then I move showing 2 to room 4, and the list confirms it.

**Dịch (VI)**

> Cùng client đó đăng nhập bằng manager. Lệnh theaters liệt kê bốn phòng mà admin vừa tạo. Em thêm một phim có tên tiếng Việt. Một lệnh add-showing công bố ba suất cùng lúc. Suất 1 và suất 3 ở cùng phòng và nối đúng vào thời điểm phim kết thúc. Sau đó em chuyển suất 2 sang phòng 4, và danh sách xác nhận thay đổi.

### Slide 24. Scene 2 · Overlaps are refused, a bad batch adds nothing

![Slide 24](presentation-slides/s24.png)

**Say (EN)**

> Now the mistakes. As you see on the timeline, showing 1 runs from 18:00 to 20:00. A new showing at 19:59 overlaps by one minute, so it is refused. Moving showing 3 to 19:30 is refused by the same check. In the last batch, one slot is valid but the other uses room 999. The server answers NOT_FOUND and adds neither of them: the list still has only three showings.

**Dịch (VI)**

> Bây giờ là các thao tác sai. Như trên dòng thời gian, suất 1 chiếu từ 18:00 đến 20:00. Một suất mới lúc 19:59 trùng một phút, nên bị từ chối. Dời suất 3 về 19:30 cũng bị từ chối bởi cùng phép kiểm tra. Trong lô cuối, một khung giờ hợp lệ nhưng khung kia dùng phòng 999. Server trả lời NOT_FOUND và không thêm suất nào: danh sách vẫn chỉ có ba suất.

**Giải thích (VI)**

Điểm cần nhấn mạnh: lô bị từ chối thì ngay cả suất hợp lệ trong lô cũng không được tạo. Đây là tính nguyên tử áp dụng cho thao tác của Manager, không chỉ cho đặt vé.

### Slide 25. Scene 3 · Buyer: account, search and browse

![Slide 25](presentation-slides/s25.png)

**Say (EN)**

> Buyer A cannot browse before logging in, and cannot log in before registering. register creates the account, and the client logs in with it right away. After logout, a second registration with the same name is refused. Look at the wrong password: the message is exactly the same as for an unknown user, so the login reply does not say which part was wrong. After five failures, the server makes you wait thirty seconds. Search ignores case, also for Vietnamese. And the browse filters can be combined: genre, location, date and time together leave only showing 2.

**Dịch (VI)**

> Người mua A không thể duyệt phim khi chưa đăng nhập, và không thể đăng nhập khi chưa đăng ký. Lệnh register tạo tài khoản, và client đăng nhập bằng tài khoản đó ngay. Sau khi đăng xuất, đăng ký lần hai với cùng tên bị từ chối. Hãy nhìn trường hợp sai mật khẩu: thông báo giống hệt trường hợp tài khoản không tồn tại, nên câu trả lời không cho biết sai ở phần nào. Sau năm lần sai, server bắt chờ ba mươi giây. Tìm kiếm không phân biệt hoa thường, kể cả tiếng Việt. Và các bộ lọc có thể kết hợp: thể loại, địa điểm, ngày và giờ cùng lúc chỉ còn lại suất 2.

**Giải thích (VI)**

- **Tự đăng nhập sau register:** client gửi `REGISTER`, nếu OK thì tự gửi tiếp `LOGIN` với cùng tên và mật khẩu. Trace có hai cặp SEND/RECV. Phải `logout` trước khi thử register lần hai, vì người đã đăng nhập gọi REGISTER sẽ nhận `PERMISSION_DENIED`.
- **User enumeration (dò tên tài khoản):** nếu thông báo lỗi khác nhau giữa "không có tài khoản" và "sai mật khẩu", kẻ tấn công biết được tên nào tồn tại. `LOGIN` trả cùng một mã `INVALID_CREDENTIALS` cho cả hai. Nhưng `REGISTER` vẫn báo `USERNAME_TAKEN`, nên **đừng nói là hoàn toàn không dò được tên**. Nhiều hệ thống thật cũng chấp nhận điều này vì người dùng cần biết tên đã có người dùng. (Bản trước còn làm cho thời gian trả lời giống nhau bằng hàm băm và so sánh hằng thời gian; bản hiện tại so sánh bằng `strcmp`.)
- Slide chỉ giữ bộ lọc kết hợp cho gọn; trong demo trực tiếp vẫn chạy `browse location="Hanoi"` và `browse time=19:30` như `docs/DEMO.md`.

### Slide 26. Scene 3 · Buyer: seat map and multi-seat booking

![Slide 26](presentation-slides/s26.png)

**Say (EN)**

> seats 2 shows the map of theater 4: four rows, eight columns. I book A1 and A2 in one request: booking number 1. The map now shows them as XX. Then four requests that must fail: A2 is already taken, the same seat twice, seat E1 outside the room, and a buyer trying a manager action.

**Dịch (VI)**

> Lệnh seats 2 hiển thị sơ đồ phòng 4: bốn hàng, tám cột. Em đặt A1 và A2 trong một request: booking số 1. Sơ đồ giờ hiển thị hai ghế đó là XX. Tiếp theo là bốn request phải thất bại: A2 đã có người đặt, cùng một ghế hai lần, ghế E1 nằm ngoài phòng, và một người mua thử dùng chức năng của manager.

### Slide 27. Scene 4 · Second buyer: all or nothing

![Slide 27](presentation-slides/s27.png)

**Say (EN)**

> Buyer B asks for B1 and A2 together. A2 is taken, so the whole request fails. The seat map proves that B1 was not kept: it is still free. Booking B1 alone works. Back in the staff terminal, the manager tries to move showing 2, but people already hold tickets for it, so the server answers SHOWING_HAS_BOOKINGS.

**Dịch (VI)**

> Người mua B yêu cầu B1 và A2 cùng lúc. A2 đã có người đặt, nên toàn bộ request thất bại. Sơ đồ ghế chứng minh B1 không bị giữ lại: nó vẫn trống. Đặt riêng B1 thì thành công. Quay lại terminal nhân viên, manager thử dời suất 2, nhưng đã có người giữ vé của suất này, nên server trả lời SHOWING_HAS_BOOKINGS.

**Giải thích (VI)**

`SHOWING_HAS_BOOKINGS` là quy tắc nghiệp vụ: không được đổi phòng hoặc giờ của suất đã có người mua, để vé đã bán không bị sai thông tin.

### Slide 28. Scene 5 · Two buyers at the same moment

![Slide 28](presentation-slides/s28.png)

**Say (EN)**

> If I type in two terminals, the requests are never really simultaneous. So this small shell function starts two real clients at the same moment. Both want seat B2 of showing 1. Exactly one booking is confirmed; the other client gets SEAT_UNAVAILABLE. And the seat map shows only the winner's two seats taken. The loser's other seat was not kept.

**Dịch (VI)**

> Nếu em gõ ở hai terminal, các request không bao giờ thật sự đồng thời. Vì vậy hàm shell nhỏ này khởi động hai client thật vào cùng một thời điểm. Cả hai đều muốn ghế B2 của suất 1. Chỉ đúng một lượt đặt được xác nhận; client còn lại nhận SEAT_UNAVAILABLE. Và sơ đồ ghế chỉ hiển thị hai ghế của người thắng. Ghế còn lại của người thua không bị giữ.

**Giải thích (VI)**

- Hai tiến trình client chạy song song bằng `&` trong shell, mỗi tiến trình có một kết nối TCP riêng, nên trên server là hai luồng thật sự chạy đồng thời.
- Ai thắng có thể khác nhau giữa các lần chạy; điều luôn đúng là chỉ có một người thắng và người thua không giữ ghế nào.
- Test 33 và 51 kiểm tra tình huống này chính xác hơn, với thời điểm gửi được đồng bộ và đọc lại các tệp JSON.

### Slide 29. Scene 5 · On the server: one lock decides

![Slide 29](presentation-slides/s29.png)

**Say (EN)**

> Here is the same race on the server terminal. In this run fd 7 is buyer B and fd 8 is buyer A. Both logins, and then both bookings, arrive in the same millisecond. The server still handles them one after another under the lock. fd 7 is served first and gets B3 and B2. fd 8's booking then finds B2 taken, gets SEAT_UNAVAILABLE, and B1 stays free. Which buyer wins changes from run to run; that there is exactly one winner never changes.

**Dịch (VI)**

> Đây là cùng cuộc tranh ghế đó trên terminal của server. Ở lần chạy này fd 7 là người mua B và fd 8 là người mua A. Cả hai lượt đăng nhập, rồi cả hai lượt đặt vé, đến trong cùng một mili giây. Server vẫn xử lý lần lượt dưới khóa. fd 7 được phục vụ trước và lấy B3 và B2. Lượt đặt của fd 8 sau đó thấy B2 đã có người lấy, nhận SEAT_UNAVAILABLE, và B1 vẫn trống. Ai thắng thay đổi giữa các lần chạy; việc chỉ có đúng một người thắng thì không bao giờ đổi.

**Giải thích (VI)**

Slide này là bằng chứng trực quan cho slide 11: hai BOOK_TICKETS đến cùng mili giây nhưng khóa buộc chúng chạy lần lượt, nên request sau luôn thấy kết quả của request trước. Khi demo trực tiếp, fd và người thắng có thể khác slide; hãy đọc tên người dùng trong dòng LOGIN để biết fd nào là ai.

### Slide 30. Scene 6 · Stale seat map after a schedule change

![Slide 30](presentation-slides/s30.png)

**Say (EN)**

> Buyer A opens the seat map of showing 3, at 20:00. Before buyer A books, the manager moves the showing to 20:30. Now buyer A books C1 with the old map. The server compares the room and time the client saw with the current ones, and answers SHOWING_CHANGED instead of selling a ticket for a time the buyer never chose. After reopening the map, the booking goes through.

**Dịch (VI)**

> Người mua A mở sơ đồ ghế của suất 3, lúc 20:00. Trước khi người mua A đặt, manager dời suất chiếu sang 20:30. Giờ người mua A đặt ghế C1 với sơ đồ cũ. Server so sánh phòng và giờ mà client đã thấy với thông tin hiện tại, và trả lời SHOWING_CHANGED thay vì bán vé cho một giờ chiếu mà người mua chưa từng chọn. Sau khi mở lại sơ đồ, lượt đặt thành công.

**Giải thích (VI)**

Đây là minh họa trực tiếp của optimistic concurrency control (slide 12). Thuật ngữ cho tình huống này là **stale data**: dữ liệu client đang hiển thị đã cũ so với server.

### Slide 31. Scene 7 · Raw frames, split TCP and timeout

![Slide 31](presentation-slides/s31.png)

**Say (EN)**

> Now without our client, using netcat and bash. First, three lines in one send: a valid request, a line that is not JSON, and an unknown action. The server answers all three, in order, and keeps the connection. Second, one frame sent in two pieces, two seconds apart. The server waits for the line feed and answers once. Third, a frame that never ends. The server closes the connection after the frame timeout, here ten seconds.

**Dịch (VI)**

> Bây giờ không dùng client của nhóm, mà dùng netcat và bash. Thứ nhất, ba dòng trong một lần gửi: một request hợp lệ, một dòng không phải JSON, và một action không tồn tại. Server trả lời cả ba, đúng thứ tự, và giữ kết nối. Thứ hai, một frame được gửi thành hai mảnh, cách nhau hai giây. Server chờ đến khi có LF rồi trả lời một lần. Thứ ba, một frame không bao giờ kết thúc. Server đóng kết nối sau thời hạn frame, ở đây là mười giây.

**Giải thích (VI)**

- **nc (netcat):** công cụ gửi/nhận byte thô qua TCP. Dùng nó chứng tỏ server tuân theo giao thức chứ không phụ thuộc vào client của nhóm.
- **/dev/tcp/host/port:** tính năng của bash, mở kết nối TCP như mở một tệp; dùng để gửi từng mảnh có kiểm soát thời gian.
- `"id":null` trong câu trả lời cho dòng không phải JSON: server không đọc được id nên không thể trả id gốc.
- `real 0m10.003s`: lệnh `cat` kết thúc đúng lúc server đóng kết nối, sau 10 giây.

### Slide 32. Scene 8 · Logs and data survive a restart

![Slide 32](presentation-slides/s32.png)

**Say (EN)**

> Next, the log and the data files. The log file on disk has every request and reply; note that the password is replaced by "redacted". It also records the timeout from the previous scene. The JSON files can be read directly: four bookings, two movies and four users. For users we print only the field names, because this build stores the password itself. Finally, I stop the server with Ctrl+C and start it again. Buyer A logs in and sees exactly the same seat map. The data survived the restart.

**Dịch (VI)**

> Tiếp theo là log và các tệp dữ liệu. Tệp log trên đĩa có mọi request và reply; lưu ý mật khẩu được thay bằng "redacted". Nó cũng ghi lại lần timeout ở cảnh trước. Các tệp JSON có thể đọc trực tiếp: bốn booking, hai phim và bốn người dùng. Với người dùng, chúng em chỉ in tên các trường, vì bản này lưu chính mật khẩu. Cuối cùng, em dừng server bằng Ctrl+C rồi khởi động lại. Người mua A đăng nhập và thấy đúng sơ đồ ghế như cũ. Dữ liệu vẫn còn sau khi khởi động lại.

**Giải thích (VI)**

- **Persistence (tính bền vững):** dữ liệu vẫn còn sau khi chương trình tắt. Có được nhờ mỗi thay đổi được ghi xuống đĩa (fsync) trước khi trả lời client.
- Tài khoản và vé vẫn còn nhưng session thì không: client phải đăng nhập lại, vì session chỉ nằm trong bộ nhớ của kết nối.

### Slide 33. Scene 9 · Buyer: booking history and cancel

![Slide 33](presentation-slides/s33.png)

**Say (EN)**

> Last scene. After the restart, buyer A lists the bookings of this account. Booking 2 belongs to buyer B, so it is not in the list. If buyer A tries to cancel it, the answer is NOT_FOUND, the same as for a booking that does not exist. Then buyer A cancels booking 4. It stays in the history as CANCELLED, and seat C1 is free again. In scene 4 the manager could not move a showing with bookings. Showing 3 has no confirmed booking any more, so now it works. And a showing in 1999 is refused, because a showing must start in the future.

**Dịch (VI)**

> Cảnh cuối. Sau khi khởi động lại, người mua A liệt kê các lượt đặt của tài khoản này. Lượt đặt 2 là của người mua B nên không có trong danh sách. Nếu người mua A thử hủy nó, câu trả lời là NOT_FOUND, giống như với một lượt đặt không tồn tại. Sau đó người mua A hủy lượt đặt 4. Nó vẫn nằm trong lịch sử với trạng thái CANCELLED, và ghế C1 trống trở lại. Ở cảnh 4, manager không dời được suất đã có vé. Giờ suất 3 không còn lượt đặt nào được xác nhận, nên dời được. Và một suất vào năm 1999 bị từ chối, vì suất chiếu phải bắt đầu trong tương lai.

**Giải thích (VI)**

- **Vì sao trả NOT_FOUND chứ không phải PERMISSION_DENIED:** trả "không có quyền" sẽ cho người lạ biết lượt đặt đó có thật. Lỗi truy cập dữ liệu của người khác bằng cách đổi số ID gọi là **IDOR** (insecure direct object reference); ở đây server luôn so `user_id` của lượt đặt với phiên.
- **Soft delete (xóa mềm):** không xóa bản ghi mà đổi trạng thái. Giữ được lịch sử và không dùng lại ID cũ.
- **Idempotent (lặp lại không đổi kết quả):** gửi lại lệnh hủy cùng ID vẫn trả thành công. Nếu client mất phản hồi, gửi lại vẫn an toàn.
- Hủy cả lượt đặt, không hủy từng ghế. Suất đã bắt đầu thì không đặt và không hủy được nữa: `SHOWING_STARTED`.
- Hai action này là phần nhóm làm thêm ngoài đề bài.

**Nếu bị hỏi**

- *Why can a buyer not cancel after the showing has started?* "The seat has already been used or wasted, so freeing it makes no sense. The server compares the start time with its own clock."
  - *Dịch:* Ghế đã được dùng hoặc đã bỏ phí, nên mở lại không còn ý nghĩa. Server so giờ chiếu với đồng hồ của chính nó.

---

## V. Testing & results

### Slide 34. Divider "Testing & results"

![Slide 34](presentation-slides/s34.png)

**Say (EN)**

> Finally, testing and results.

**Dịch (VI)**

> Cuối cùng là phần kiểm thử và kết quả.

### Slide 35. Automated tests mapped to the rubric

![Slide 35](presentation-slides/s35.png)

**Say (EN)**

> Every rubric item is covered by automated tests. The test suite is written in Python. It starts the real server and the real client and talks to them over TCP. Each test uses its own data directory, log and port, so tests never affect each other. Test 38 runs the whole demo for all three roles through the real CLI. Tests 48 to 60 were added for the raw trace, file locking, timeouts and running out of file descriptors, tests 61 to 64 for cinemas, theaters and cancelling a booking, and tests 65 to 69 for past showings, password guessing, a full server and clients that misbehave.

**Dịch (VI)**

> Mọi tiêu chí chấm điểm đều được bao phủ bởi test tự động. Bộ test viết bằng Python. Nó khởi động server và client thật, rồi giao tiếp với chúng qua TCP. Mỗi test dùng thư mục dữ liệu, tệp log và cổng riêng, nên các test không bao giờ ảnh hưởng nhau. Test 38 chạy toàn bộ kịch bản demo cho cả ba vai trò qua CLI thật. Các test từ 48 đến 60 được thêm cho trace thô, khóa tệp, thời hạn chờ và tình huống hết file descriptor, test 61 đến 64 cho rạp, phòng chiếu và hủy vé, còn test 65 đến 69 cho suất trong quá khứ, dò mật khẩu, server hết chỗ và client cư xử sai.

**Giải thích (VI)**

- **Black-box / integration test:** test nhìn hệ thống từ bên ngoài, giống như người dùng thật (gửi byte qua TCP, đọc trả lời), thay vì gọi trực tiếp các hàm C. Kiểm tra cả mạng, giao thức và lưu trữ cùng lúc.
- **Test isolation:** mỗi test một thư mục dữ liệu, một cổng riêng, nên kết quả không phụ thuộc thứ tự chạy.
- Chi tiết đầu vào và kết quả mong đợi của từng ca có trong `tests/TEST_CASES.md`.

### Slide 36. Results, known limits and next steps

![Slide 36](presentation-slides/s36.png)

**Say (EN)**

> The results. All 69 tests pass in about 10 seconds, also with the sanitizers. In our recorded demo script, all 86 expected results matched, including the race with exactly one winner. We also want to be honest about the limits. The connection is not encrypted. Passwords are stored as plain text. And with one global lock, requests wait in line. Our next steps are: encrypt the connection with TLS, hash passwords again with PBKDF2 and a salt, and test with two machines on a real network. The live demo plan at the bottom is what we just showed.

**Dịch (VI)**

> Kết quả. Cả 69 test đều đạt trong khoảng 10 giây, kể cả với các sanitizer. Trong kịch bản demo đã ghi lại, cả 86 kết quả mong đợi đều khớp, gồm cả cuộc tranh ghế với đúng một người thắng. Chúng em cũng muốn nói thẳng về các giới hạn. Kết nối chưa được mã hóa. Mật khẩu được lưu dạng văn bản thường. Và với một khóa toàn cục, các request phải xếp hàng. Bước tiếp theo của chúng em là: mã hóa kết nối bằng TLS, băm mật khẩu lại bằng PBKDF2 có salt, và thử nghiệm với hai máy trên mạng thật. Kế hoạch demo ở dưới cùng chính là những gì chúng em vừa trình bày.

**Giải thích (VI)**

- Đăng nhập khi đang đăng nhập vẫn bị từ chối với `PERMISSION_DENIED`; slide không còn ghi điểm này để nhường chỗ cho mật khẩu plain text, nhưng nếu bị hỏi thì nói thật.
- Nói thẳng các giới hạn đã biết thường được đánh giá cao hơn là che giấu; nó cho thấy nhóm hiểu hệ thống của mình.
- **Tại sao chưa chạy trên hai máy:** server bind `INADDR_ANY` nên về nguyên tắc nhận kết nối từ máy khác, nhưng nhóm chưa kiểm tra thực tế (tường lửa, địa chỉ IP trong mạng LAN). Chỉ nói "đã kiểm tra" khi nhóm đã thật sự thử.

### Slide 37. Thank you

![Slide 37](presentation-slides/s37.png)

**Say (EN)**

> Thank you for listening. We are happy to take your questions.

**Dịch (VI)**

> Cảm ơn thầy cô và các bạn đã lắng nghe. Chúng em rất sẵn lòng trả lời câu hỏi.

---

## Bảng thuật ngữ

| Thuật ngữ | Nghĩa | Trong dự án |
| --- | --- | --- |
| Socket | Điểm cuối của một kết nối mạng, chương trình đọc/ghi như một tệp | Client gọi `socket()` + `connect()`; server gọi `socket()`, `bind()`, `listen()`, `accept()` |
| File descriptor (fd) | Số nguyên đại diện cho một tệp hoặc socket đang mở | `fd=7`, `fd=8` trong trace để phân biệt client |
| Port | Số hiệu để phân biệt dịch vụ trên một máy | Mặc định 123, demo dùng 43636 |
| TCP byte stream | TCP truyền dòng byte đúng thứ tự, không giữ ranh giới thông điệp | Lý do cần framing bằng LF |
| Framing | Quy ước tách dòng byte thành từng thông điệp | Một đối tượng JSON + LF, tối đa 4096 byte |
| JSON Lines | Mỗi dòng là một đối tượng JSON | Định dạng giao thức |
| Partial send | `send()` chỉ gửi được một phần | `send_all()` lặp đến khi hết |
| Pipelining | Gửi nhiều request liên tiếp không chờ trả lời | Reader giữ phần thừa sau LF |
| Thread / pthread | Luồng thực thi trong cùng process, chia sẻ bộ nhớ | Một luồng mỗi client |
| Detached thread | Luồng tự giải phóng khi kết thúc | `pthread_detach` |
| Race condition | Kết quả phụ thuộc thứ tự chạy của các luồng | Hai người mua cùng ghế B2 |
| Check-then-act | Kiểm tra rồi mới hành động, có khoảng hở ở giữa | Kiểm tra ghế trống rồi ghi booking |
| Critical section | Đoạn code chỉ một luồng được chạy tại một thời điểm | Mỗi request là một vùng găng |
| Mutex | Khóa loại trừ giữa các luồng trong một process | `pthread_mutex_lock` trong `ticket_store_open` |
| flock / advisory lock | Khóa trên tệp, có tác dụng giữa các process cùng tuân thủ | `data/.tickets.lock` |
| Atomic rename | `rename()` thay tệp trong một bước không thể chia nhỏ | Ghi tệp tạm rồi rename |
| fsync | Buộc ghi dữ liệu từ bộ đệm xuống đĩa | Trước khi rename |
| Atomicity / all or nothing | Thao tác hoặc thành công trọn vẹn hoặc không để lại gì | Đặt nhiều ghế, thêm nhiều suất |
| Optimistic concurrency control | Không khóa lúc xem, kiểm tra phiên bản lúc ghi | `expected_showing` → `SHOWING_CHANGED` |
| Stale data | Dữ liệu client đang hiển thị đã cũ | Sơ đồ ghế cũ ở cảnh 6 |
| Invariant | Điều kiện luôn đúng với dữ liệu | Mỗi ghế có tối đa một booking `CONFIRMED` mỗi suất |
| Serialization (xử lý tuần tự) | Các request được xử lý lần lượt từng cái | Hệ quả của khóa toàn cục |
| Session | Trạng thái gắn với một kết nối | `user_id` của người đăng nhập |
| Authentication / Authorization | Xác thực danh tính / kiểm tra quyền | LOGIN / role mask mỗi request |
| Role mask | Mỗi vai trò là một bit, kiểm tra bằng AND | `BUYER | MANAGER` |
| Correlation id | Số định danh để ghép request với reply | Trường `id` |
| Plain text password | Mật khẩu lưu nguyên văn, ai đọc tệp cũng thấy | Trường `password` trong `users.json` (giới hạn hiện tại) |
| Hash / PBKDF2 + salt | Hàm băm một chiều cố ý chậm, trộn chuỗi ngẫu nhiên riêng mỗi tài khoản | Bước tiếp theo, bản trước đã có |
| User enumeration | Dò xem tên tài khoản nào tồn tại | `LOGIN` trả cùng một lỗi; `REGISTER` vẫn báo `USERNAME_TAKEN` |
| Timing attack | Suy ra bí mật từ thời gian xử lý | Bản hiện tại so sánh bằng `strcmp`, chưa chống |
| poll() | Chờ fd sẵn sàng, có thời hạn | Idle 30 phút, frame 30 giây |
| Slowloris | Tấn công giữ kết nối bằng cách gửi rất chậm | Chống bằng frame timeout |
| EMFILE | Lỗi hết fd của process | `accept()` lỗi nhưng server vẫn chạy (test 59) |
| SIGPIPE | Tín hiệu khi ghi vào socket đã đóng | Bỏ qua bằng `SIG_IGN` |
| SO_REUSEADDR | Tùy chọn cho phép bind lại cổng ngay | Khởi động lại server không phải chờ |
| TIME_WAIT | Trạng thái chờ của TCP sau khi đóng kết nối | Lý do cần SO_REUSEADDR |
| UTF-8 / `\uXXXX` | Mã hóa Unicode nhiều byte / dạng thoát ký tự trong JSON | Tên phim tiếng Việt |
| ASan / UBSan | Công cụ bắt lỗi bộ nhớ / hành vi không xác định lúc chạy | 69/69 test sạch |
| Integration test | Test toàn hệ thống qua giao diện thật | Python gọi binary thật qua TCP |
| Redaction | Che dữ liệu nhạy cảm | `<redacted>` trong `server.log` |
| Persistence | Dữ liệu còn sau khi tắt chương trình | Cảnh 8, khởi động lại server |

---

## Chuẩn bị hỏi đáp

Mỗi câu có câu trả lời mẫu bằng tiếng Anh và ghi chú tiếng Việt.

**1. Why TCP and not UDP?**

> Booking needs every message to arrive, exactly once and in order. TCP gives us that. With UDP we would have to rebuild acknowledgements, retransmission and ordering ourselves.

**Dịch (VI)**

> Đặt vé cần mọi thông điệp đến nơi, đúng một lần và đúng thứ tự. TCP cho chúng em điều đó. Nếu dùng UDP, chúng em sẽ phải tự xây lại cơ chế xác nhận, gửi lại và sắp xếp thứ tự.

UDP không bảo đảm gói đến, không bảo đảm thứ tự; với đặt vé thì mất một thông điệp là sai dữ liệu.

**2. How do you know where one message ends?**

> Each message ends with a line feed. JSON escapes line feeds inside strings, so a raw line feed can only be the end of a message. The reader buffers bytes until it sees one.

**Dịch (VI)**

> Mỗi thông điệp kết thúc bằng ký tự LF. JSON luôn viết ký tự xuống dòng bên trong chuỗi ở dạng thoát, nên một LF thật chỉ có thể là điểm kết thúc thông điệp. Phía đọc gom byte vào bộ đệm cho đến khi gặp LF.

**3. What happens when two buyers book the same seat at the same time?**

> Both requests go through the same lock. The first one checks and writes; the second one then sees the seat taken and gets SEAT_UNAVAILABLE. We show this in scene 5, and tests 33 and 51 check it automatically.

**Dịch (VI)**

> Cả hai request đi qua cùng một khóa. Request đầu tiên kiểm tra và ghi; request thứ hai sau đó thấy ghế đã có người lấy và nhận SEAT_UNAVAILABLE. Chúng em cho thấy điều này ở cảnh 5, và test 33, 51 kiểm tra tự động.

**4. Does the global lock limit performance?**

> Yes. Requests are processed one at a time. In our trace most take about one millisecond, so for our scale this is acceptable. Locking per showing would let bookings for different showings run in parallel.

**Dịch (VI)**

> Có. Các request được xử lý lần lượt từng cái. Trong trace, phần lớn mất khoảng một mili giây, nên với quy mô của chúng em thì chấp nhận được. Khóa theo từng suất chiếu sẽ cho phép đặt vé ở các suất khác nhau chạy song song.

**5. What happens if the server crashes or loses power?**

> Each change is written to a temporary file, flushed with fsync, and then renamed over the old file. Rename is atomic, so we always have either the old or the new version of a file. Only a change that was not yet confirmed to the client can be lost.

**Dịch (VI)**

> Mỗi thay đổi được ghi ra một tệp tạm, đẩy xuống đĩa bằng fsync, rồi rename đè lên tệp cũ. Rename là nguyên tử, nên chúng em luôn có hoặc bản cũ hoặc bản mới của tệp. Chỉ thay đổi nào chưa được xác nhận với client mới có thể bị mất.

Ghi chú trung thực: code fsync tệp dữ liệu nhưng không fsync thư mục sau rename. Khi mất điện đúng lúc, về lý thuyết thao tác rename có thể chưa được ghi xuống đĩa, khi đó tệp cũ vẫn còn nguyên. Chỉ nhắc nếu hội đồng hỏi rất sâu.

**6. Are passwords safe?**

> Not yet. users.json stores the password as plain text, and the protocol is plain TCP, so passwords are not encrypted on the wire either. Our earlier branch stored a PBKDF2 hash with a random salt; bringing that back is a next step, and a real deployment would also add TLS.

**Dịch (VI)**

> Chưa. users.json lưu mật khẩu dạng văn bản thường, và giao thức là TCP thuần nên trên đường truyền mật khẩu cũng không được mã hóa. Nhánh trước của chúng em lưu hash PBKDF2 với salt ngẫu nhiên; đưa lại phần đó là bước tiếp theo, và khi triển khai thật sẽ thêm TLS.

Đây là hai giới hạn thật: lưu trữ và đường truyền đều chưa bảo vệ mật khẩu. Nên chủ động nói ra. Log vẫn che mật khẩu bằng `<redacted>`.

**7. What if a client sends garbage or a huge message?**

> Invalid JSON gets INVALID_REQUEST, an unknown action gets UNKNOWN_ACTION, and a line over 4096 bytes gets MESSAGE_TOO_LARGE. In all cases the connection stays open and the next request works.

**Dịch (VI)**

> JSON sai định dạng nhận INVALID_REQUEST, action không tồn tại nhận UNKNOWN_ACTION, và dòng dài hơn 4096 byte nhận MESSAGE_TOO_LARGE. Trong mọi trường hợp kết nối vẫn mở và request tiếp theo vẫn chạy bình thường.

**8. What if a client connects and does nothing?**

> The worker waits with poll. After 30 minutes idle, or 30 seconds in the middle of a message, the server closes the connection and frees the thread.

**Dịch (VI)**

> Worker chờ bằng poll. Sau 30 phút không hoạt động, hoặc 30 giây khi đang gửi dở một thông điệp, server đóng kết nối và giải phóng luồng.

**9. How many clients can connect?**

> Up to 100 at the same time. That is a constant in the code; the next connection gets a SERVER_BUSY message and is closed, and the clients that are already connected are not affected. We also handle running out of file descriptors without stopping the server.

**Dịch (VI)**

> Tối đa 100 client cùng lúc. Đó là một hằng số trong code; kết nối tiếp theo nhận thông báo SERVER_BUSY rồi bị đóng, còn các client đang kết nối không bị ảnh hưởng. Chúng em cũng xử lý tình huống hết file descriptor mà không làm dừng server.

**10. How does the client show the seat map?**

> It sends GET_SEATS. The server returns the layout, for example 4x8, the list of booked seats, and the showing's room and time. The client draws the grid and marks booked seats with XX.

**Dịch (VI)**

> Client gửi GET_SEATS. Server trả về bố cục phòng, ví dụ 4x8, danh sách ghế đã đặt, cùng phòng và giờ của suất chiếu. Client vẽ lưới ghế và đánh dấu ghế đã đặt bằng XX.

**11. Why does the client send expected_showing?**

> Because the manager can move a showing while a buyer is looking at the map. The client sends the room and time it showed, and the server refuses with SHOWING_CHANGED if they no longer match. Otherwise the buyer could get a ticket for a time they never chose.

**Dịch (VI)**

> Vì manager có thể dời suất chiếu trong lúc người mua đang xem sơ đồ. Client gửi phòng và giờ mà nó đã hiển thị, và server từ chối với SHOWING_CHANGED nếu chúng không còn khớp. Nếu không, người mua có thể nhận vé cho một giờ chiếu họ chưa từng chọn.

**12. How did you test concurrency?**

> In the demo we start two real clients at the same moment. In the test suite, tests 33 and 51 start several clients, synchronize the moment they send, and then read the JSON files to check that each seat was sold at most once. Test 55 holds the file lock from another process to check that the server waits.

**Dịch (VI)**

> Trong demo, chúng em khởi động hai client thật vào cùng một thời điểm. Trong bộ test, test 33 và 51 khởi động nhiều client, đồng bộ thời điểm gửi, rồi đọc các tệp JSON để kiểm tra mỗi ghế chỉ được bán tối đa một lần. Test 55 giữ khóa tệp từ một process khác để kiểm tra server có chờ hay không.

**13. Why did you change from SQLite to JSON files?**

Nhóm cần thống nhất câu trả lời với thành viên đã đổi trước buổi thuyết trình. Nếu được hỏi mà chưa thống nhất, có thể nói:

> SQLite gave us transactions for free. With JSON files we keep the same guarantees ourselves: one lock around each request, and atomic file replacement. The files are also easy to inspect in the demo.

**Dịch (VI)**

> SQLite cho sẵn transaction. Với tệp JSON, chúng em tự giữ các bảo đảm tương tự: một khóa quanh mỗi request, và thay tệp một cách nguyên tử. Các tệp này cũng dễ xem trực tiếp trong demo.

**14. Does it work across two machines?**

> The server listens on all network interfaces, so clients on other machines can connect with the server's IP address. We have not yet tested it on two machines; that is one of our next steps.

**Dịch (VI)**

> Server lắng nghe trên mọi giao diện mạng, nên client ở máy khác có thể kết nối bằng địa chỉ IP của server. Chúng em chưa thử nghiệm trên hai máy; đó là một trong các bước tiếp theo.

**15. Why print raw frames on the console?**

> The course requires logging every message sent and received. Printing the exact bytes, before sending and right after receiving, is the strongest proof that client and server really speak the protocol. It can be turned off with TICKET_TRACE=0.

**Dịch (VI)**

> Môn học yêu cầu ghi log mọi thông điệp gửi và nhận. In ra đúng các byte, ngay trước khi gửi và ngay sau khi nhận, là bằng chứng mạnh nhất rằng client và server thật sự nói chuyện theo giao thức. Có thể tắt bằng TICKET_TRACE=0.

**16. Can someone guess a password by trying many times?**

> Not quickly. After five wrong passwords, the same address has to wait thirty seconds for that username, even with the right password. An attacker with many addresses could still try more, so a real system would add stronger limits.

**Dịch (VI)**

> Không thể dò nhanh. Sau năm lần sai mật khẩu, cùng một địa chỉ phải chờ ba mươi giây cho tên tài khoản đó, kể cả khi nhập đúng. Kẻ tấn công có nhiều địa chỉ vẫn thử được nhiều hơn, nên hệ thống thật cần giới hạn mạnh hơn.

**17. The reply to a booking is lost. Does the buyer have a ticket?**

> The server saves the booking before it replies, so the booking may exist. The buyer logs in again and types bookings to check. Sending the same booking again is safe: the seats are taken, so it returns SEAT_UNAVAILABLE and never books twice.

**Dịch (VI)**

> Server lưu lượt đặt trước khi trả lời, nên lượt đặt có thể đã tồn tại. Người mua đăng nhập lại và gõ bookings để kiểm tra. Gửi lại đúng lượt đặt đó vẫn an toàn: ghế đã có người, nên server trả SEAT_UNAVAILABLE và không bao giờ đặt hai lần.

**18. Can one buyer take every seat?**

> One request is limited to ten seats, but there is no limit on the number of requests, so yes. A real system would limit seats per account and ask for payment. We did not add that rule because the assignment does not ask for it.

**Dịch (VI)**

> Mỗi request giới hạn mười ghế, nhưng không giới hạn số request, nên câu trả lời là có. Hệ thống thật sẽ giới hạn số ghế mỗi tài khoản và yêu cầu thanh toán. Chúng em chưa thêm quy tắc này vì đề bài không yêu cầu.

## Câu nói hữu ích khi thuyết trình

| Tình huống | Câu tiếng Anh |
| --- | --- |
| Chuyển slide | "Let's move on to…" / "Next, …" |
| Nhấn mạnh | "The key point here is…" / "This is the heart of our design." |
| Chỉ vào màn hình | "As you can see on the left…" / "Look at the red line here." |
| Demo hỏng | "The live run did not work as expected, so let me show the recording from our rehearsal." |
| Chưa nghe rõ câu hỏi | "Sorry, could you repeat the question?" |
| Chưa chắc câu trả lời | "That's a good question. We have not measured that yet, but our expectation is…" |
| Câu hỏi ngoài phạm vi | "That is outside what we implemented, but one way to do it would be…" |
| Chuyển lời cho bạn cùng nhóm | "My teammate will explain this part." |
