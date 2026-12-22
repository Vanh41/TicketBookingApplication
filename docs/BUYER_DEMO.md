# Kịch bản demo và ôn bảo vệ chức năng Buyer (IT4062E)

Tài liệu dành cho người trình bày phần Buyer của Online Movie Ticket Booking System. Nội dung đi từ một lượt demo xuyên suốt các mục chấm điểm đến các chức năng mở rộng, ca lỗi, message giao thức, log, dữ liệu và câu hỏi về mã nguồn.

Khi giáo viên yêu cầu chỉ code, bấm vào link file/dòng trong từng bước hoặc dùng Cmd+P trong VS Code, nhập đường dẫn kèm số dòng, ví dụ `src/server/ticket_store.c:336`. Các khối C bên dưới được trích nguyên văn từ source hiện tại để chỉ đúng nhánh xử lý tương ứng với lời nói.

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

Các bảng dưới đây ghi nhận dữ liệu dự án tại thời điểm soạn tài liệu. Khi demo nhiều lần, sử dụng ID thực tế server trả về và kiểm tra ghế còn trống trước khi đặt.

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

Booking #1 thuộc Buyer `user` (user ID 3), đặt các ghế A1–A4 trong suất #1. Suất #3 hiện có sơ đồ 4×8 và chưa có ghế đã đặt. Kịch bản chính chọn suất #3 để chứng minh được đầy đủ quá trình xem ghế trống, đặt nhiều ghế và kiểm tra lại sơ đồ.

## 3. Bắt đầu demo từ lúc chạy server và kết nối client (3 điểm)

Khi đứng báo cáo, mở terminal server, terminal client và editor có `data/server.log`. Trình bày theo thứ tự dưới đây. Phần 3–5 là một kịch bản diễn ra liên tục, gồm thao tác phải gõ, lời nói, request/response, log và vị trí mở code.

Log `listening` và `CONNECT` ở phần này sử dụng đúng ví dụ ngày 21/12 bạn chụp. Mình đã chạy thử các lệnh ở phần 4–5 trên một bản sao dữ liệu, cùng client và server thật. Các cặp log trong đó lấy từ lượt thử này; `[T]` là timestamp thực tế thay đổi mỗi lần, `fd=4`, user ID 7 và booking ID 2 là giá trị của lượt thử. Kịch bản giả định một kết nối mới, nhập đúng thứ tự và tài khoản `buyer_demo21` chưa tồn tại. Nếu có thêm thao tác, ID request và ID bản ghi có thể khác.

### Bước 0.1 — Khởi động server

**Làm gì trên terminal server?** Nếu server cũ đang chạy thì nhấn Ctrl+C, sau đó chạy từ thư mục dự án.

```bash
make
./bin/server
```

**Nói với thầy trước khi chạy**

> Trước tiên em khởi động server. Server sẽ kiểm tra sáu file JSON chứa dữ liệu, mở socket TCP và lắng nghe trên cổng mặc định 123 để nhận kết nối từ các client.

#### Theo từng câu nói, mở đúng đoạn code theo thứ tự chương trình chạy

**1. Khi nói server dùng cổng mặc định 123 và thư mục dữ liệu**

[include/common.h, dòng 4](../include/common.h#L4)

```c
#define SERVER_PORT 123
#define MAX_CLIENTS 100

#define DATA_DIR "./data"
#define LOG_FILE DATA_DIR "/server.log"
```

`SERVER_PORT` là cổng mặc định. `DATA_DIR` chỉ thư mục `./data` tương đối với thư mục đang chạy server. `LOG_FILE` ghép thành `./data/server.log`.

**2. Khi nói main() chọn cổng mặc định**

[src/server/main.c, dòng 148](../src/server/main.c#L148)

```c
    int setup = argc == 3 && !strcmp(argv[1], "--init-admin");
    long port = SERVER_PORT;
    if (argc == 2) {
        char *end;
        port = strtol(argv[1], &end, 10);
        if (*end || port < 1 || port > 65535)
            port = 0;
    } else if (argc != 1 && !setup) {
        port = 0;
    }
    if (!port) {
        fprintf(stderr, "Usage: %s [port] | --init-admin USERNAME\n", argv[0]);
        return 1;
    }
```

Biến `port` ban đầu nhận `SERVER_PORT`. Nếu có đối số cổng, `strtol()` chuyển sang số và kiểm tra phạm vi 1–65535. Chạy `./bin/server` như kịch bản thì dùng 123.

**3. Khi nói server kiểm tra dữ liệu trước khi mở socket**

[src/server/main.c, dòng 168](../src/server/main.c#L168)

```c
    if (mkdir(DATA_DIR, 0700) != 0 && errno != EEXIST) {
        perror("Could not create data directory");
        return 1;
    }

    if (setup)
        return initialize_admin(argv[2]) != 0;

    TicketStore store;
    if (ticket_store_open(&store, true) != 0)
        return 1;
    ticket_store_finish(&store, (TicketResult){0});
    return serve((int)port);
```

`mkdir()` bảo đảm thư mục data tồn tại. Khi chạy bình thường, `ticket_store_open(&store, true)` kiểm tra/mở dữ liệu. Nếu hàm trả lỗi, `main()` kết thúc ngay với mã 1. Nếu thành công, `ticket_store_finish()` giải phóng store rồi `serve((int)port)` mới được gọi. Đây chính là thứ tự khởi động cần giải thích.

**4. Khi thầy hỏi sáu file JSON được khai báo ở đâu**

[src/server/ticket_store.c, dòng 135](../src/server/ticket_store.c#L135)

```c
static const struct {
    const char *key;
    const char *path;
    const char *previous_path;
} collections[] = {
    {"users",    DATA_DIR "/users.json",    DATA_DIR "/tk.json"},
    {"movies",   DATA_DIR "/movies.json",   DATA_DIR "/phim.json"},
    {"cinemas",  DATA_DIR "/cinemas.json",  DATA_DIR "/rap.json"},
    {"theaters", DATA_DIR "/theaters.json", DATA_DIR "/phong.json"},
    {"showings", DATA_DIR "/showings.json", DATA_DIR "/suat_chieu.json"},
    {"bookings", DATA_DIR "/bookings.json", DATA_DIR "/dat_ve.json"},
};

#define COLLECTION_COUNT (sizeof(collections) / sizeof(collections[0]))
```

Mảng `collections[]` chứa sáu nhóm dữ liệu với tên key, đường dẫn file hiện tại và đường dẫn cũ dùng khi chuyển đổi dữ liệu. Macro `COLLECTION_COUNT` tính số phần tử của mảng, hiện bằng 6.

**5. Khi thầy hỏi ticket_store_open() gọi hàm đọc file nào**

[src/server/ticket_store.c, dòng 379](../src/server/ticket_store.c#L379)

```c
int ticket_store_open(TicketStore *store, bool create)
{
    *store = (TicketStore){.lock_fd = -1};
    pthread_mutex_lock(&store_mutex);
    store->lock_fd = open(TICKET_LOCK_FILE, O_CREAT | O_RDWR, 0600);
    if (store->lock_fd < 0) {
        perror("Could not open ticket data lock");
        close_store(store);
        return -1;
    }

    int locked;
    do {
        locked = flock(store->lock_fd, LOCK_EX);
    } while (locked != 0 && errno == EINTR);
    if (locked != 0) {
        perror("Could not lock ticket data");
        close_store(store);
        return -1;
    }

    if (load_store(store, create) == 0)
        return 0;

    close_store(store);
    return -1;
}
```

Store được khởi tạo với lock_fd = -1. Server khóa `store_mutex`, mở file `.tickets.lock` và lấy khóa `flock(LOCK_EX)`. Dòng 400 gọi `load_store(store, create)`. Thành công trả 0; lỗi thì gọi `close_store()` và trả -1.

**6. Khi thầy hỏi chương trình thực sự đọc đủ sáu file như thế nào**

[src/server/ticket_store.c, dòng 336](../src/server/ticket_store.c#L336)

```c
static int load_store(TicketStore *store, bool create)
{
    store->root = json_object_new_object();
    if (!store->root)
        return -1;

    size_t loaded = 0;
    for (size_t i = 0; i < COLLECTION_COUNT; i++) {
        FILE *file = fopen(collections[i].path, "r");
        if (!file) {
            if (errno == ENOENT)
                continue;
            perror(collections[i].path);
            return -1;
        }
        struct json_object *rows = read_rows(file, collections[i].path);
        fclose(file);
        if (!rows)
            return -1;
        json_object_object_add(store->root, collections[i].key, rows);
        loaded++;
    }
    if (loaded == COLLECTION_COUNT)
        return 0;
    if (loaded || !create) {
        fputs("One or more ticket JSON files are missing.\n", stderr);
        return -1;
    }
    if (has_earlier_data()) {
        fputs("Existing ticket data found. Run scripts/migrate_to_json.py before starting the server.\n", stderr);
        return -1;
    }
    return seed_store(store);
}
```

Vòng `for` chạy từ 0 tới COLLECTION_COUNT - 1, gọi `fopen(collections[i].path, "r")` cho từng file. `read_rows()` đọc JSON thành mảng rồi đưa mảng vào `store->root` với key tương ứng. Biến loaded đếm số file đọc thành công. Nếu loaded bằng 6, load_store trả 0. Nếu một phần file bị thiếu, in `One or more ticket JSON files are missing.` và trả -1. Nếu toàn bộ file chưa tồn tại và create=true, chương trình kiểm tra dữ liệu phiên bản cũ rồi gọi `seed_store()` để tạo sáu file mới.

**7. Khi nói kiểm tra dữ liệu JSON hợp lệ**

[src/server/ticket_store.c, dòng 252](../src/server/ticket_store.c#L252)

```c
static struct json_object *read_rows(FILE *file, const char *path)
{
    char *buffer = NULL;
    size_t capacity = 0;
    ssize_t length = getdelim(&buffer, &capacity, '\0', file);
    struct json_object *rows = NULL;
    if (!ferror(file) && length > 0 && length <= INT_MAX && !memchr(buffer, '\0', (size_t)length)) {
        struct json_tokener *parser = json_tokener_new();
        if (parser) {
            json_tokener_set_flags(parser, JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
            rows = json_tokener_parse_ex(parser, buffer, (int)length);
            if (json_tokener_get_error(parser) != json_tokener_success) {
                json_object_put(rows);
                rows = NULL;
            }
            json_tokener_free(parser);
        }
    }
    free(buffer);

    if (!validate_rows(rows)) {
        fprintf(stderr, "Invalid ticket data in %s\n", path);
        json_object_put(rows);
        return NULL;
    }
    return rows;
}
```

`getdelim()` đọc nội dung file, json-c parse JSON với chế độ strict và kiểm tra UTF-8. Nếu parse thất bại hoặc `validate_rows()` trả false, in `Invalid ticket data in ...` rồi trả NULL. Vì main() gọi store_open trước serve(), server sẽ dừng trước khi lắng nghe nếu lỗi dữ liệu.

**8. Khi thầy hỏi validate_rows() kiểm tra những gì**

[src/server/ticket_store.c, dòng 237](../src/server/ticket_store.c#L237)

```c
static bool validate_rows(struct json_object *rows)
{
    if (!json_object_is_type(rows, json_type_array))
        return false;
    json_object_array_sort(rows, compare_ids);
    int previous_id = 0;
    for (size_t i = 0; i < json_object_array_length(rows); i++) {
        int id = ticket_number(json_object_array_get_idx(rows, i), "id");
        if (id <= previous_id)
            return false;
        previous_id = id;
    }
    return true;
}
```

Mỗi file phải chứa một JSON array. Code sắp xếp theo ID, sau đó xác nhận từng ID lớn hơn ID trước đó, bắt đầu từ 0. Do vậy ID phải dương và duy nhất. Phạm vi kiểm tra khi khởi động là định dạng mảng và ID; các quan hệ như movie_id, cinema_id và giới hạn ghế tiếp tục được kiểm tra ở handler nghiệp vụ.

**9. Trường hợp tạo dữ liệu từ đầu**

[src/server/ticket_store.c, dòng 223](../src/server/ticket_store.c#L223)

```c
static struct json_object *empty_store(void)
{
    static const char initial[] =
        "{\"users\":[],\"movies\":[],\"showings\":[],\"bookings\":[],"
        "\"cinemas\":[],\"theaters\":[]}";
    return ticket_parse_json(initial, sizeof(initial) - 1);
}
```

`empty_store()` định nghĩa sáu mảng JSON rỗng. `seed_store()` tại [ticket_store.c dòng 307](../src/server/ticket_store.c#L307) ghi mỗi mảng vào một file theo `collections[]`. Admin sau đó có thể tạo tài khoản, rạp và phòng qua các chức năng đã có.

**10. Khi nói server đã tạo socket TCP**

[src/server/main.c, dòng 77](../src/server/main.c#L77)

```c
static int serve(int port)
{
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return 1;
    }
```

`AF_INET` chọn IPv4; `SOCK_STREAM` chọn socket dạng luồng trên TCP; tham số 0 để hệ điều hành chọn protocol mặc định phù hợp. `socket()` trả listener file descriptor; giá trị âm thể hiện lỗi và server dừng.

**11. Khi nói server bind cổng 123 và lắng nghe**

[src/server/main.c, dòng 85](../src/server/main.c#L85)

```c
    int reuse = 1;
    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_port = htons(port),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) != 0 ||
        bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 ||
        listen(listener, MAX_CLIENTS) != 0) {
        perror("Could not start TCP listener");
        close(listener);
        return 1;
    }
```

`htons(port)` đưa cổng sang network byte order. `INADDR_ANY` cho phép lắng nghe trên các địa chỉ IPv4 của máy server. `setsockopt(...SO_REUSEADDR...)` hỗ trợ việc sử dụng lại địa chỉ khi khởi động. `bind()` gắn địa chỉ/cổng vào listener, `listen()` chuyển socket sang trạng thái lắng nghe. `MAX_CLIENTS` là 100, dùng cho backlog và giới hạn kết nối đang hoạt động ở đoạn kiểm tra sau accept.

**12. Khi nói log listening chỉ hiện sau khi server sẵn sàng**

[src/server/main.c, dòng 99](../src/server/main.c#L99)

```c
    char message[96];
    snprintf(message, sizeof(message), "Ticket server listening on TCP port %d", port);
    log_activity(message);
    for (;;) {
        struct sockaddr_in peer;
        socklen_t peer_length = sizeof(peer);
        int fd = accept(listener, (struct sockaddr *)&peer, &peer_length);
```

Sau khi socket, bind và listen thành công, `snprintf()` tạo thông báo listening, `log_activity()` in log. Vòng lặp tiếp theo gọi `accept()` chờ kết nối. Nếu bind/listen thất bại, đoạn log này chưa được thực hiện.

**13. Khi nói timestamp và log được ghi ra file, đồng thời in trên terminal**

[src/common/utils.c, dòng 10](../src/common/utils.c#L10)

```c
void log_activity(const char *msg) {
    static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&log_mutex);
    FILE *f = fopen(LOG_FILE, "a");
    if (f == NULL) {
        perror("Cannot open log file");
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    // Get current time
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    char time_str[64];
    // Format: YYYY-MM-DD HH:MM:SS
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &local);

    // Write to file
    fprintf(f, "[%s] %s\n", time_str, msg);

    // Also print to server console for monitoring
    printf("[%s] %s\n", time_str, msg);

    fclose(f);
    pthread_mutex_unlock(&log_mutex);
}
```

`log_activity()` dùng mutex riêng để các worker ghi log lần lượt. Mở LOG_FILE bằng chế độ append, lấy `time(NULL)` và `localtime_r()` để tạo giờ địa phương, định dạng timestamp bằng `strftime()`, dùng `fprintf()` ghi vào file rồi `printf()` in ra console.

**Câu tổng kết khi đứng chỉ code**

> Luồng khởi động bắt đầu ở main.c, mở dữ liệu qua ticket_store_open, load_store đọc sáu file từ collections[], read_rows kiểm tra JSON và validate_rows kiểm tra ID. Khi tất cả thành công, main gọi serve, serve tạo socket, bind và listen. Sau đó log_activity mới in dòng server listening.

**Log xuất hiện trên server** (ví dụ trong ảnh)

```text
[2026-12-21 22:22:53] Ticket server listening on TCP port 123
```

**Nói rõ dòng log này chứng minh điều gì**

> Dòng log cho thấy server đã tạo socket, bind địa chỉ và port, rồi listen thành công. Từ thời điểm này server chờ accept kết nối tới. Cổng 123 là cổng mặc định của ứng dụng; khi chạy server có thể truyền tham số cổng khác nếu cần.

| Thành phần                | Giải thích                                             |
| --------------------------- | -------------------------------------------------------- |
| `[2026-12-21 22:22:53]`   | Thời điểm server ghi log theo giờ địa phương.    |
| `Ticket server listening` | Socket lắng nghe đã được thiết lập thành công. |
| `TCP`                     | Giao thức truyền tải của ứng dụng.                 |
| `port 123`                | Số cổng server bind và listen.                        |

**Payload của message**

Đây là log sự kiện khởi động do server tự tạo, chưa có client gửi JSON request. Các field `id`, `action`, `data` bắt đầu xuất hiện khi client gửi một action nghiệp vụ.

**Mở code nếu thầy hỏi**

| Vị trí                                            | Nội dung cần chỉ vào                                                                                   |
| --------------------------------------------------- | ---------------------------------------------------------------------------------------------------------- |
| [include/common.h dòng 4](../include/common.h#L4)   | `#define SERVER_PORT 123`.                                                                               |
| [server/main.c dòng 149](../src/server/main.c#L149) | Lấy cổng mặc định hoặc đọc cổng từ tham số dòng lệnh.                                         |
| [server/main.c dòng 176](../src/server/main.c#L176) | Kiểm tra và khởi tạo store trước khi gọi `serve()`.                                               |
| [server/main.c dòng 79](../src/server/main.c#L79)   | `socket(AF_INET, SOCK_STREAM, 0)` tạo socket TCP IPv4.                                                  |
| [server/main.c dòng 86](../src/server/main.c#L86)   | Cấu trúc `sockaddr_in`, `htons(port)` và `INADDR_ANY` để lắng nghe trên các giao diện IPv4. |
| [server/main.c dòng 91](../src/server/main.c#L91)   | Kiểm tra `setsockopt()`, `bind()` và `listen()`.                                                   |
| [server/main.c dòng 100](../src/server/main.c#L100) | Tạo thông báo listening và gọi `log_activity()`.                                                    |
| [common/utils.c dòng 10](../src/common/utils.c#L10) | Ghi timestamp, nội dung sự kiện vào `data/server.log` và console.                                   |

Nếu thầy hỏi trường hợp server bind thất bại, chỉ nhánh [server/main.c dòng 94](../src/server/main.c#L94). Server in `Could not start TCP listener` kèm lỗi hệ điều hành, đóng listener và thoát với mã lỗi.

### Bước 0.2 — Client kết nối TCP

**Làm gì trên terminal client?**

```bash
./bin/client 127.0.0.1 123
```

**Nói trước khi nhập**

> Bây giờ em mở client. Client nhận địa chỉ IPv4 và cổng từ dòng lệnh, tạo socket TCP rồi gọi connect đến server vừa chạy.

#### Theo từng câu nói, mở đúng code kết nối

**1. Client lấy IP và port ở đâu**

[src/client/main.c, dòng 16](../src/client/main.c#L16)

```c
    // 1. Validate command-line arguments
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s <Server_IP> <Port>\n", argv[0]);
        fprintf(stderr, "Example: %s 127.0.0.1 %d\n", argv[0], SERVER_PORT);
        return EXIT_FAILURE;
    }

    char *server_ip = argv[1];
    char *end;
    long port = strtol(argv[2], &end, 10);

    // Validate port range
    if (*end || port <= 0 || port > 65535)
    {
        fprintf(stderr, "Error: Invalid port number '%s'. Must be between 1-65535.\n", argv[2]);
        return EXIT_FAILURE;
    }

    printf("Connecting to %s:%ld ...\n", server_ip, port);
```

`argc` phải là 3 vì đối số gồm tên chương trình, IP và port. `argv[1]` là 127.0.0.1, `argv[2]` là 123; `strtol()` kiểm tra cổng. Dòng 35 in `Connecting to...`.

**2. Client tạo socket và điền địa chỉ server**

[src/client/main.c, dòng 37](../src/client/main.c#L37)

```c
    // 2. Create TCP socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // 3. Setup server address structure
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);

    // Convert IP address from text to binary form
    if (inet_pton(AF_INET, server_ip, &serv_addr.sin_addr) <= 0)
    {
        fprintf(stderr, "Error: Invalid address or Address not supported: %s\n", server_ip);
        close(sockfd);
        return EXIT_FAILURE;
    }
```

`socket(AF_INET, SOCK_STREAM, 0)` tạo socket phía client, `htons()` chuyển port, `inet_pton()` chuyển IPv4 từ chuỗi sang dạng nhị phân và lưu vào `serv_addr`. Đây là địa chỉ đích để truyền vào connect.

**3. Client kết nối và hiện thông báo thành công**

[src/client/main.c, dòng 59](../src/client/main.c#L59)

```c
    // 4. Connect to server
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        perror("Connection failed");
        fprintf(stderr, "Could not connect to %s:%ld\n", server_ip, port);
        fprintf(stderr, "Please ensure the server is running.\n");
        close(sockfd);
        return EXIT_FAILURE;
    }

    printf("✓ Connected to server successfully!\n");
    printf("═══════════════════════════════════════\n\n");

    int status = client_main_loop(sockfd);
    close(sockfd);
```

Nếu `connect()` trả giá trị âm, in lỗi và đóng socket. Khi trả thành công, client in thông báo Connected rồi gọi `client_main_loop(sockfd)`. Socket được dùng xuyên suốt phiên CLI.

**4. Server nhận kết nối, fd=4 từ đâu ra**

[src/server/main.c, dòng 102](../src/server/main.c#L102)

```c
    for (;;) {
        struct sockaddr_in peer;
        socklen_t peer_length = sizeof(peer);
        int fd = accept(listener, (struct sockaddr *)&peer, &peer_length);
        if (fd < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            break;
        }

        if (atomic_load(&active_clients) >= MAX_CLIENTS) {
            close(fd);
            continue;
        }

        int *argument = malloc(sizeof(*argument));
        if (!argument) {
            close(fd);
            continue;
        }
        *argument = fd;
        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        snprintf(message, sizeof(message), "CONNECT fd=%d peer=%s", fd, ip);
        log_activity(message);
```

`accept()` trả fd của kết nối mới và điền thông tin `peer`. Nếu đã có 100 client đang phục vụ thì đóng kết nối mới. `inet_ntop()` chuyển địa chỉ peer sang chuỗi, `snprintf()` tạo đúng dòng CONNECT fd=... peer=... trong log. Số fd được hệ điều hành cấp, server không tự chọn số 4.

**5. Một kết nối được giao cho một pthread**

[src/server/main.c, dòng 129](../src/server/main.c#L129)

```c
        pthread_t thread;
        atomic_fetch_add(&active_clients, 1);
        int rc = pthread_create(&thread, NULL, client_worker, argument);
        if (rc != 0) {
            fprintf(stderr, "Could not start client thread: %s\n", strerror(rc));
            atomic_fetch_sub(&active_clients, 1);
            free(argument);
            close(fd);
            continue;
        }
        pthread_detach(thread);
```

Server tăng active_clients, chạy `client_worker` trong thread mới và detach thread để hệ điều hành thu hồi tài nguyên thread khi kết thúc. Listener tiếp tục accept các client khác.

**6. Vì sao kết nối mới là Guest**

[src/server/main.c, dòng 20](../src/server/main.c#L20)

```c
static void *client_worker(void *argument)
{
    TicketStream stream = {.fd = *(int *)argument};
    free(argument);

    TicketSession session = {0};
    int fd = stream.fd;
    char line[TICKET_MESSAGE_MAX];
    size_t length;
    int status;
    while ((status = ticket_read_line(&stream, line, &length)) != TICKET_READ_CLOSED &&
           status != TICKET_READ_FAILED) {
        int sent = status == TICKET_READ_TOO_LARGE
            ? ticket_reject_large_request(fd)
            : ticket_handle_request(&session, fd, line, length);
        if (sent != 0)
            break;
    }
```

Worker nhận fd đã accept, tạo TicketStream để đọc TCP, tạo `TicketSession session = {0}` với user_id mặc định bằng 0. Vòng while chờ từng JSON message và chuyển cho handler. Vì chưa có request LOGIN nên session vẫn là Guest.

**7. Cấu trúc dữ liệu của từng phiên server**

[src/server/ticket_server.h, dòng 15](../src/server/ticket_server.h#L15)

```c
typedef struct {
    TicketStore *store;
    int user_id;
} TicketSession;
```

`TicketSession` có con trỏ store được gán trong từng request và user_id xác định người đang đăng nhập trong kết nối. Khi mở socket mới, worker tạo session riêng.

**Màn hình client**

```text
Connecting to 127.0.0.1:123 ...
✓ Connected to server successfully!
...
Movie tickets | Guest
tickets>
```

**Log mới trên server**

```text
[2026-12-21 22:23:15] CONNECT fd=4 peer=127.0.0.1
```

**Nói về dòng log ngay khi nó xuất hiện**

> Server đã accept một kết nối TCP mới. `fd=4` là file descriptor của socket mà hệ điều hành cấp cho server sau accept. `peer=127.0.0.1` là địa chỉ IPv4 của phía client, trong lần tập này là loopback vì hai chương trình chạy cùng máy. Server sử dụng fd này để nhận và gửi các request/response tiếp theo, đồng thời tạo worker thread phục vụ kết nối.

Hai dòng `listening` và `CONNECT` cùng thông báo client kết nối thành công chứng minh yêu cầu kết nối socket. `CONNECT` khác với thao tác LOGIN của ứng dụng. Phiên mới vẫn là Guest và chưa có tài khoản gắn với nó.

**Payload của message**

Kết nối được thiết lập ở tầng TCP thông qua cơ chế handshake của hệ điều hành. Log CONNECT được tạo từ kết quả `accept()` và địa chỉ peer, chưa có payload JSON của ứng dụng. Action đầu tiên xuất hiện sau khi gõ lệnh nghiệp vụ.

**Mở code nếu thầy hỏi**

| Vị trí                                            | Nội dung cần giải thích                                           |
| --------------------------------------------------- | --------------------------------------------------------------------- |
| [client/main.c dòng 24](../src/client/main.c#L24)   | Đọc IP và port từ `argv`.                                       |
| [client/main.c dòng 38](../src/client/main.c#L38)   | Tạo socket của client.                                              |
| [client/main.c dòng 49](../src/client/main.c#L49)   | `htons(port)` chuyển port sang byte order mạng.                   |
| [client/main.c dòng 52](../src/client/main.c#L52)   | `inet_pton()` chuyển chuỗi địa chỉ IPv4 sang dạng nhị phân. |
| [client/main.c dòng 60](../src/client/main.c#L60)   | `connect()` tới socket server.                                     |
| [server/main.c dòng 105](../src/server/main.c#L105) | `int fd = accept(listener, ...)` lấy socket riêng của client.    |
| [server/main.c dòng 125](../src/server/main.c#L125) | `inet_ntop()` chuyển địa chỉ peer sang chuỗi để ghi log.     |
| [server/main.c dòng 126](../src/server/main.c#L126) | Tạo đúng log `CONNECT fd=%d peer=%s`.                            |
| [server/main.c dòng 131](../src/server/main.c#L131) | `pthread_create()` tạo worker xử lý kết nối.                   |
| [server/main.c dòng 25](../src/server/main.c#L25)   | Worker tạo `TicketSession session = {0}` tương ứng với Guest.  |
| [client/main.c dòng 72](../src/client/main.c#L72)   | Gọi `client_main_loop()` trên socket đã kết nối.              |

**Nếu giáo viên hỏi `fd=4` có phải ID tài khoản hay ID request?**

> fd là số nguyên quản lý socket trong tiến trình server. Cùng một user có thể mở nhiều kết nối với các fd khác nhau. Request ID được sinh trong từng client để đối chiếu message. User ID được lấy từ users.json sau đăng nhập. Ba giá trị phục vụ ba mục đích khác nhau.

### Bước 0.3 — Giới thiệu giao thức trước khi gõ lệnh đầu tiên

Mở [ticket_protocol.h](../include/ticket_protocol.h) và [ticket_cli.c dòng 570](../src/client/ticket_cli.c#L570).

> Em dùng JSON Lines UTF-8 trên TCP. Một request gồm `id`, `action` và `data`, trong đó data là payload nghiệp vụ. Một response mang lại cùng id, status OK hoặc ERROR và object data hoặc error. Mỗi JSON kết thúc bằng ký tự xuống dòng LF để phân tách message trong luồng TCP.

#### Đoạn code chung cho mọi request/response trong các bước sau

**1. Client nhận dòng lệnh và tra tên lệnh**

[src/client/ticket_cli.c, dòng 660](../src/client/ticket_cli.c#L660)

```c
        char *words[MAX_WORDS];
        int count = split_words(line, words);
        if (count < 0) {
            refresh_screen(session);
            puts("Invalid quoting or too many arguments. Type help for usage.");
            continue;
```

Vòng lặp đọc stdin tại dòng 652 rồi `split_words()` tách lệnh. Ví dụ `book 3 A1 A2` có words[0] = book, words[1] = 3, words[2] = A1, words[3] = A2.

**2. Kiểm tra tên lệnh và tạo payload**

[src/client/ticket_cli.c, dòng 683](../src/client/ticket_cli.c#L683)

```c
        const Command *command = find_command(words[0]);
        if (!command) {
            refresh_screen(session);
            puts("Unknown command. Type help for usage.");
            continue;
        }
        struct json_object *data = json_object_new_object();
        if (!fill_data(command, words + 1, count - 1, data, interactive)) {
            refresh_screen(session);
            printf("Usage: %s\n", command->usage);
            json_object_put(data);
            continue;
        }
        struct json_object *login_data = NULL;
        if (interactive && !strcmp(command->command, "register"))
            login_data = json_object_get(data);

        int outcome = exchange(&stream, id, command, data, seat_maps, &session);
```

`find_command(words[0])` tra bảng commands. `fill_data()` nhận danh sách tham số từ words+1, tạo JSON data theo từng lệnh. Sai cú pháp thì in Usage và quay lại vòng lặp; hợp lệ thì gọi `exchange()` để gửi.

**3. Đóng gói request JSON**

[src/client/ticket_cli.c, dòng 570](../src/client/ticket_cli.c#L570)

```c
    struct json_object *request = json_object_new_object();
    json_object_object_add(request, "id", json_object_new_int(id));
    put_text(request, "action", command->action);
    json_object_object_add(request, "data", data);

    size_t length;
    json_object_to_json_string_length(request, JSON_C_TO_STRING_PLAIN, &length);
    if (length >= TICKET_MESSAGE_MAX) {
        refresh_screen(*session);
        puts("Command is too large.");
        json_object_put(request);
        return 0;
    }
    int sent = ticket_send_json(stream->fd, request);
```

`exchange()` tạo object gồm id, action và data. Action lấy từ bảng commands[]; data là payload được fill_data tạo. Dòng 576 kiểm tra kích thước JSON trước khi gửi qua `ticket_send_json()`.

**4. Thêm LF và gửi đủ byte trên TCP**

[src/common/ticket_protocol.c, dòng 48](../src/common/ticket_protocol.c#L48)

```c
int ticket_send_json(int fd, struct json_object *object)
{
    size_t length;
    const char *json = json_object_to_json_string_length(object, JSON_C_TO_STRING_PLAIN, &length);
    if (!json || length >= TICKET_MESSAGE_MAX)
        return -1;

    char line[TICKET_MESSAGE_MAX];
    memcpy(line, json, length);
    line[length] = '\n';
    return send_all(fd, line, length + 1);
}
```

JSON được serialize thành chuỗi, copy vào buffer, thêm LF ở cuối rồi gọi send_all với length+1. Dấu LF dùng phân tách từng message trong luồng byte TCP.

**5. send_all() xử lý gửi thiếu hoặc bị ngắt**

[src/common/network.c, dòng 7](../src/common/network.c#L7)

```c
int send_all(int sockfd, const void *buffer, size_t len)
{
    const char *bytes = buffer;
    size_t sent = 0;

    while (sent < len) {
        ssize_t count = send(sockfd, bytes + sent, len - sent, 0);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0) {
            if (count < 0)
                perror("send");
            return -1;
        }
        sent += (size_t)count;
    }

    return 0;
}
```

Hàm lặp cho tới khi gửi hết buffer, cập nhật vị trí và số byte còn lại sau từng lần send. Nếu gặp EINTR thì thử lại; lỗi gửi thực sự trả mã lỗi.

**6. Server đọc đủ một message từ TCP**

[src/common/ticket_protocol.c, dòng 10](../src/common/ticket_protocol.c#L10)

```c
int ticket_read_line(TicketStream *stream, char line[TICKET_MESSAGE_MAX], size_t *length)
{
    *length = 0;
    int too_large = 0;

    for (;;) {
        if (stream->offset == stream->length) {
            ssize_t received = recv(stream->fd, stream->pending, sizeof(stream->pending), 0);
            if (received < 0 && errno == EINTR)
                continue;
            if (received < 0)
                return TICKET_READ_FAILED;
            if (received == 0)
                return TICKET_READ_CLOSED;
            stream->offset = 0;
            stream->length = (size_t)received;
        }

        const char *start = stream->pending + stream->offset;
        size_t remaining = stream->length - stream->offset;
        const char *lf = memchr(start, '\n', remaining);
        size_t chunk = lf ? (size_t)(lf - start) : remaining;
        stream->offset += chunk + (lf != NULL);

        if (!too_large && chunk < TICKET_MESSAGE_MAX - *length) {
            memcpy(line + *length, start, chunk);
            *length += chunk;
        } else {
            too_large = 1;
        }

        if (lf) {
            line[*length] = '\0';
            return too_large ? TICKET_READ_TOO_LARGE : TICKET_READ_OK;
        }
    }
}
```

`recv()` nạp byte vào pending, `memchr()` tìm LF. Nếu chưa tìm thấy LF, tiếp tục đọc; nếu một lần recv chứa nhiều message, offset giữ lại phần dư cho lần đọc tiếp. Khi vượt giới hạn, đánh dấu too_large và đọc đến LF để có thể xử lý message sau.

**7. Server parse, ghi RECV và điều phối action**

[src/server/request_handler.c, dòng 143](../src/server/request_handler.c#L143)

```c
int ticket_handle_request(TicketSession *session, int fd, const char *line, size_t length)
{
    struct json_object *request = ticket_parse_json(line, length);
    int id = ticket_id(ticket_field(request, "id"));
    const char *name = ticket_text(ticket_field(request, "action"));
    struct json_object *data = ticket_field(request, "data");
    const Action *action = find_action(name);
    const char *action_name = action ? action->name : "-";
    log_request(fd, id, action_name, session->user_id, action ? data : NULL);

    TicketResult result;
    if (!id || !name || !json_object_is_type(data, json_type_object)) {
        result = ticket_invalid("Expected a JSON object with a positive id, action, and data object.");
    } else if (!action) {
        result = ticket_error("UNKNOWN_ACTION", "Unknown action.");
    } else {
        TicketStore store;
        if (ticket_store_open(&store, false) != 0) {
            result = ticket_store_error();
        } else {
            session->store = &store;
            result = authorize(session, action);
            if (!result.code)
                result = action->handle(session, data);
            result = ticket_store_finish(&store, result);
            session->store = NULL;
        }
    }
    json_object_put(request);
    return send_result(fd, id, action_name, result);
}
```

Server parse JSON, lấy id/action/data, tra bảng actions và ghi RECV. Envelope hợp lệ và action tồn tại thì mở store; `authorize()` kiểm tra session và role. Chỉ khi không có mã lỗi mới gọi `action->handle(session, data)`. `ticket_store_finish()` hoàn thành đọc/ghi dữ liệu rồi `send_result()` gửi response.

**8. Cách RECV lấy payload và che mật khẩu**

[src/server/request_handler.c, dòng 132](../src/server/request_handler.c#L132)

```c
static void log_request(int fd, int id, const char *action_name, int user_id, struct json_object *data)
{
    char message[TICKET_MESSAGE_MAX + 128];
    struct json_object *safe = json_object_is_type(data, json_type_object) ? redact_passwords(data) : NULL;
    const char *payload = safe ? json_object_to_json_string_ext(safe, JSON_C_TO_STRING_PLAIN) : "<omitted>";
    snprintf(message, sizeof(message), "RECV fd=%d id=%d action=%s user_id=%d data=%s",
             fd, id, action_name, user_id, payload);
    log_activity(message);
    json_object_put(safe);
}
```

Log lấy data từ request đã parse, gọi redact_passwords để tạo bản sao đã che password, rồi format chuỗi RECV gồm fd, id, action, user_id và payload. Hàm xử lý nghiệp vụ vẫn nhận data gốc.

**9. Đóng gói response và ghi SEND**

[src/server/request_handler.c, dòng 85](../src/server/request_handler.c#L85)

```c
static int send_result(int fd, int id, const char *action_name, TicketResult result)
{
    const char *status = result.code ? "ERROR" : "OK";
    struct json_object *response = json_object_new_object();
    json_object_object_add(response, "id", id ? json_object_new_int(id) : NULL);
    json_object_object_add(response, "status", json_object_new_string(status));
    if (result.code) {
        struct json_object *error = json_object_new_object();
        json_object_object_add(error, "code", json_object_new_string(result.code));
        json_object_object_add(error, "message", json_object_new_string(result.message));
        json_object_object_add(response, "error", error);
    } else {
        json_object_object_add(response, "data", result.data);
    }

    int sent = ticket_send_json(fd, response);
    char message[TICKET_MESSAGE_MAX + 128];
    snprintf(message, sizeof(message), "%s fd=%d id=%d action=%s status=%s code=%s response=%s",
             sent == 0 ? "SEND" : "SEND_FAILED", fd, id, action_name, status,
             result.code ? result.code : "-", json_object_to_json_string_ext(response, JSON_C_TO_STRING_PLAIN));
    log_activity(message);
    json_object_put(response);
    return sent;
}
```

Khi result.code rỗng, server tạo status OK và gắn result.data vào response. Khi có code thì tạo status ERROR với object error gồm code/message. Response giữ đúng id của request. Sau đó gửi bằng ticket_send_json và ghi SEND hoặc SEND_FAILED theo kết quả gửi.

**10. Client kiểm tra kết quả trước khi hiển thị**

[src/client/ticket_cli.c, dòng 596](../src/client/ticket_cli.c#L596)

```c
    struct json_object *response = ticket_parse_json(line, length);
    const char *status = text_field(response, "status");
    int ok = !strcmp(status, "OK");
    struct json_object *reply = ticket_field(response, ok ? "data" : "error");
    const char *code = ticket_text(ticket_field(reply, "code"));
    const char *message = ticket_text(ticket_field(reply, "message"));
    if (int_field(response, "id") != id || !json_object_is_type(reply, json_type_object) ||
        (!ok && (strcmp(status, "ERROR") || !code || !message))) {
        json_object_put(response);
        fputs("Invalid reply from the server.\n", stderr);
        return -1;
```

Client parse response, đối chiếu id với request vừa gửi, kiểm tra status và object data/error. Response sai cấu trúc hoặc sai ID dẫn đến thông báo Invalid reply và CLI kết thúc với mã lỗi.

**11. Client đưa kết quả lên UI**

[src/client/ticket_cli.c, dòng 624](../src/client/ticket_cli.c#L624)

```c
        refresh_screen(*session);
        show_success(command, reply);
    } else {
        if (!strcmp(code, "NOT_LOGGED_IN"))
            *session = (ClientSession){.role = GUEST};
        refresh_screen(*session);
        printf("%s%s%s: %s\n", ui_style("\033[1m"), code, ui_style("\033[0m"), message);
    }
    json_object_put(response);
    return ok;
```

Với response OK, refresh_screen dựng lại menu, show_success in kết quả theo action. Với ERROR, client lấy code/message từ response, dựng lại màn hình và in `CODE: Message`.

Từ đây, sau mỗi lệnh, chỉ cặp `RECV`/`SEND` mới nhất trong console server. Nếu cần mở file log riêng, chạy `tail -f data/server.log` ở terminal quan sát. Mật khẩu demo là `Buyer1234`, có thể bỏ đối số mật khẩu để client hiện `Password:` khi muốn minh họa nhập mật khẩu ẩn.

## 4. Test case chính BUYER-01 — Demo đủ các mục chấm điểm

**Tiền điều kiện**

- Server và client đã kết nối.
- Username `buyer_demo21` chưa tồn tại. Nếu đã chạy demo trước đó, chọn một username mới và sử dụng thống nhất trong các bước đăng ký, đăng nhập.
- Suất #3 còn trống. Nếu đã có lượt đặt, dùng `seats 3` để chọn các ghế khác hoặc hủy lượt đặt cũ qua tài khoản sở hữu.

### Toàn bộ lệnh cần nhập theo thứ tự

```text
register buyer_demo21 Buyer1234
logout
login buyer_demo21 Buyer1234
search "Avatar"
browse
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
register buyer_demo21 Buyer1234
```

**Nói trước khi gõ**

> Em sẽ tạo một tài khoản Buyer mới từ giao diện Guest và quan sát request đăng ký ở terminal server.

**Message gửi trên socket**

```json
{"id":1,"action":"REGISTER","data":{"username":"buyer_demo21","password":"Buyer1234"}}
{"id":2,"action":"LOGIN","data":{"username":"buyer_demo21","password":"Buyer1234"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=1 action=REGISTER user_id=0 data={"username":"buyer_demo21","password":"<redacted>"}
[T] SEND fd=4 id=1 action=REGISTER status=OK code=- response={"id":1,"status":"OK","data":{"user_id":7}}
[T] RECV fd=4 id=2 action=LOGIN user_id=0 data={"username":"buyer_demo21","password":"<redacted>"}
[T] SEND fd=4 id=2 action=LOGIN status=OK code=- response={"id":2,"status":"OK","data":{"user_id":7,"role":"BUYER"}}
```

**Nói khi log xuất hiện**

> Lệnh register tạo hai request liên tiếp trên cùng socket fd=4. Request 1 là REGISTER với username và password, response trả user_id=7 và status OK. Request 2 là LOGIN do client tự gửi sau đăng ký thành công. Trước LOGIN session vẫn là Guest nên RECV có user_id=0, response LOGIN trả role BUYER và user_id=7. Mật khẩu trong log được che thành <redacted></redacted>.

**Kết quả mong đợi**

- Server thêm tài khoản với role `BUYER` vào `users.json`.
- Client tương tác gửi tiếp request `LOGIN` và mở màn hình Buyer.
- UI in `Logged in as BUYER (user #...).` và `Account created successfully.`

**Lời trình bày**

> Người dùng đăng ký trên client. Client gửi action REGISTER cùng username và password. Server kiểm tra dữ liệu, bảo đảm username duy nhất rồi lưu tài khoản. Client tự đăng nhập sau khi nhận kết quả thành công.

**Mở code khi được hỏi**

- [ticket_cli.c dòng 345](../src/client/ticket_cli.c#L345) — `fill_data()` xử lý username và password.
- [ticket_auth.c dòng 94](../src/server/ticket_auth.c#L94) — `ticket_register()` gọi `insert_user()` với role `BUYER`. Role được server quyết định.
- [ticket_auth.c dòng 74](../src/server/ticket_auth.c#L74) — kiểm tra username, password và username trùng trước khi tạo JSON object tại dòng 79.
- [ticket_cli.c dòng 702](../src/client/ticket_cli.c#L702) — sau REGISTER thành công trong terminal tương tác, client sử dụng thông tin vừa nhập để gửi LOGIN.

Nếu thầy hỏi tại sao log có hai request sau một lệnh `register`, chỉ dòng 702. REGISTER tạo tài khoản, LOGIN tạo trạng thái đăng nhập của session.

#### Đoạn code trực tiếp để giải thích từng ý của REGISTER

**Khi nói client lấy username và password từ lệnh**

[src/client/ticket_cli.c, dòng 288](../src/client/ticket_cli.c#L288)

```c
static int put_credentials(struct json_object *data, char **words, int count,
                           int with_role, int interactive)
{
    int required = with_role ? 2 : 1;
    if (count != required + 1 && !(interactive && count == required))
        return 0;
    const char *password = count == required ? getpass("Password: ") : words[required];
    if (!password)
        return 0;
    put_text(data, "username", words[0]);
    put_text(data, "password", password);
    if (with_role)
        put_text(data, "role", words[1]);
    return 1;
}
```

`put_credentials()` lấy username từ words[0] sau khi đã bỏ tên lệnh; password lấy từ đối số hoặc `getpass()` nếu nhập tương tác. Hai trường được thêm vào JSON data bằng put_text.

**Khi nói tài khoản tự đăng ký luôn là Buyer**

[src/server/ticket_auth.c, dòng 94](../src/server/ticket_auth.c#L94)

```c
TicketResult ticket_register(TicketSession *session, struct json_object *data)
{
    return insert_user(session->store, ticket_text(ticket_field(data, "username")),
                       ticket_text(ticket_field(data, "password")), "BUYER");
}
```

`ticket_register()` lấy username, password trong JSON data và gọi `insert_user()` với chuỗi role cố định BUYER. Đây là chỗ server quyết định quyền tài khoản mới.

**Khi nói server kiểm tra dữ liệu và username trùng**

[src/server/ticket_auth.c, dòng 71](../src/server/ticket_auth.c#L71)

```c
static TicketResult insert_user(TicketStore *store, const char *username, const char *password,
                                const char *role)
{
    if (!valid_username(username) || !valid_password(password) || !valid_role(role))
        return ticket_invalid("Expected a 3–20 character username, a 6–32 character password without spaces, and a valid role.");
    if (find_username(store, username))
        return ticket_error("USERNAME_TAKEN", "That username already exists.");

    struct json_object *user = json_object_new_object();
    ticket_put_text(user, "username", username);
    ticket_put_text(user, "role", role);
    ticket_put_text(user, "password", password);
    int id = ticket_append(store, "users", user);
    return id ? ticket_created("user_id", id) : ticket_store_error();
}
```

Đầu tiên gọi validate username/password/role; nếu sai trả INVALID_REQUEST. Sau đó find_username() kiểm tra trùng và trả USERNAME_TAKEN. Chỉ khi hợp lệ mới tạo object user và gọi ticket_append.

**Khi nói thế nào để cấp user ID mới**

[src/server/ticket_store.c, dòng 194](../src/server/ticket_store.c#L194)

```c
int ticket_append(TicketStore *store, const char *collection, struct json_object *row)
{
    if (store->dirty_collection && strcmp(store->dirty_collection, collection)) {
        json_object_put(row);
        return 0;
    }
    struct json_object *rows = ticket_rows(store, collection);
    size_t count = json_object_array_length(rows);
    int last_id = count ? ticket_number(json_object_array_get_idx(rows, count - 1), "id") : 0;
    if (last_id == INT_MAX) {
        json_object_put(row);
        return 0;
    }

    int id = last_id + 1;
    ticket_put_number(row, "id", id);
    if (json_object_array_add(rows, row) != 0) {
        json_object_put(row);
        return 0;
    }
    store->dirty_collection = collection;
    return id;
}
```

`ticket_append()` lấy mảng users đang có, đọc ID cuối, cộng một, thêm record và đánh dấu dirty_collection. Khi dữ liệu rỗng ID đầu tiên bằng 1. Đây là hàm dùng chung để cấp ID cho các collection.

**Khi nói tài khoản thực sự được lưu trước response OK**

[src/server/ticket_store.c, dòng 407](../src/server/ticket_store.c#L407)

```c
TicketResult ticket_store_finish(TicketStore *store, TicketResult result)
{
    if (!result.code && store->dirty_collection) {
        int saved = -1;
        for (size_t i = 0; i < COLLECTION_COUNT; i++) {
            if (strcmp(store->dirty_collection, collections[i].key))
                continue;
            saved = write_rows(collections[i].path, ticket_rows(store, collections[i].key));
            break;
        }
        if (saved != 0) {
            json_object_put(result.data);
            result = ticket_store_error();
        }
    }
    close_store(store);
    return result;
}
```

Nếu result không có lỗi và có dirty_collection, hàm tìm đường dẫn tương ứng rồi gọi write_rows. Nếu ghi thất bại, thay kết quả bằng INTERNAL_ERROR. Sau đó close_store giải phóng khóa và trả kết quả cho handler gửi response.

**Khi nói lưu file tạm để cập nhật dữ liệu**

[src/server/ticket_store.c, dòng 280](../src/server/ticket_store.c#L280)

```c
static int write_rows(const char *path, struct json_object *rows)
{
    char temporary[128];
    snprintf(temporary, sizeof(temporary), "%s.tmp.XXXXXX", path);
    int fd = mkstemp(temporary);
    if (fd < 0) {
        perror("Could not create ticket data file");
        return -1;
    }

    int flags = JSON_C_TO_STRING_PRETTY | JSON_C_TO_STRING_SPACED;
    int failed = json_object_to_fd(fd, rows, flags) != 0 || write(fd, "\n", 1) != 1 || fsync(fd) != 0;
    int write_error = errno;
    if (close(fd) != 0 && !failed) {
        failed = 1;
        write_error = errno;
    }
    if (!failed && rename(temporary, path) == 0)
        return 0;

    if (failed)
        errno = write_error;
    perror("Could not save ticket data");
    unlink(temporary);
    return -1;
}
```

`mkstemp()` tạo file tạm, json_object_to_fd ghi JSON, fsync đẩy dữ liệu xuống file. Nếu ghi/đóng thành công, rename thay file chính. Khi gặp lỗi trước khi thay thế, xóa file tạm và giữ file chính.

**Khi nói tại sao vừa register đã có thêm log LOGIN**

[src/client/ticket_cli.c, dòng 696](../src/client/ticket_cli.c#L696)

```c
        struct json_object *login_data = NULL;
        if (interactive && !strcmp(command->command, "register"))
            login_data = json_object_get(data);

        int outcome = exchange(&stream, id, command, data, seat_maps, &session);
        id = id == INT_MAX ? 1 : id + 1;
        if (outcome > 0 && login_data) {
            outcome = exchange(&stream, id, find_command("login"), login_data, seat_maps, &session);
            login_data = NULL;
            id = id == INT_MAX ? 1 : id + 1;
            if (outcome > 0)
                puts("Account created successfully.");
            else if (outcome == 0)
                puts("Account created. Use login to sign in.");
        }
```

Client tương tác giữ thêm một tham chiếu đến data của register. Khi REGISTER trả OK, client gọi exchange lần nữa với command login và tăng request ID. Đó là lý do cùng một lệnh nhập tạo RECV/SEND id=1 và RECV/SEND id=2.

### Bước 2 — Đăng xuất và đăng nhập riêng

```text
logout
login buyer_demo21 Buyer1234
```

**Nói trước khi gõ**

> Để chứng minh riêng chức năng đăng nhập, em đăng xuất tài khoản vừa tạo rồi đăng nhập lại trên cùng kết nối.

**Message gửi trên socket**

```json
{"id":3,"action":"LOGOUT","data":{}}
{"id":4,"action":"LOGIN","data":{"username":"buyer_demo21","password":"Buyer1234"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=3 action=LOGOUT user_id=7 data={}
[T] SEND fd=4 id=3 action=LOGOUT status=OK code=- response={"id":3,"status":"OK","data":{}}
[T] RECV fd=4 id=4 action=LOGIN user_id=0 data={"username":"buyer_demo21","password":"<redacted>"}
[T] SEND fd=4 id=4 action=LOGIN status=OK code=- response={"id":4,"status":"OK","data":{"user_id":7,"role":"BUYER"}}
```

**Nói khi log xuất hiện**

> LOGOUT có payload rỗng vì session đã biết user hiện tại là 7. Server đặt lại user ID về 0 và trả data rỗng. Request LOGIN kế tiếp vẫn dùng fd=4 nhưng RECV có user_id=0. Response trả user_id=7 và role BUYER, các request sau xác định đúng người dùng đã đăng nhập.

**Kết quả mong đợi**

- `logout` đưa UI về Guest.
- `login` mở lại menu Buyer và in ID người dùng.
- Mỗi lệnh tạo một cặp log `RECV`/`SEND`.

**Lời trình bày**

> Server lưu user ID trong TicketSession của từng kết nối TCP. Đăng xuất đặt user ID về 0. Đăng nhập tra username và so sánh mật khẩu với dữ liệu trong users.json, sau đó cập nhật session.

**Mở code khi được hỏi**

- [main.c dòng 25](../src/server/main.c#L25) — mỗi worker tạo `TicketSession session = {0}` riêng.
- [ticket_auth.c dòng 107](../src/server/ticket_auth.c#L107) — lấy thông tin từ request, tìm username và so sánh password tại dòng 120; gán `session->user_id` tại dòng 123.
- [ticket_auth.c dòng 127](../src/server/ticket_auth.c#L127) — logout đặt `session->user_id = 0`.
- [request_handler.c dòng 66](../src/server/request_handler.c#L66) — `authorize()` dùng user ID của session và role hiện tại trong dữ liệu để quyết định quyền.
- [ticket_cli.c dòng 609](../src/client/ticket_cli.c#L609) — cập nhật vai trò hiển thị khi response LOGIN/LOGOUT thành công.

#### Đoạn code trực tiếp để giải thích LOGIN và LOGOUT

**Khi nói session kiểm tra quyền trước khi xử lý nghiệp vụ**

[src/server/request_handler.c, dòng 66](../src/server/request_handler.c#L66)

```c
static TicketResult authorize(TicketSession *session, const Action *action)
{
    if (!session->user_id) {
        if (action->roles & GUEST)
            return (TicketResult){0};
        return ticket_error("NOT_LOGGED_IN", "Log in to use this action.");
    }

    struct json_object *user = ticket_find(session->store, "users", session->user_id);
    if (!user) {
        session->user_id = 0;
        return ticket_error("NOT_LOGGED_IN", "Log in to use this action.");
    }
    Role role = role_from_text(ticket_string(user, "role"));
    if (!(action->roles & role))
        return ticket_error("PERMISSION_DENIED", "Your role cannot use this action.");
    return (TicketResult){0};
}
```

Guest có user_id bằng 0, chỉ được gọi các action có bit GUEST. Người đã đăng nhập được tra users theo user ID; role hiện tại quyết định quyền thông qua bitmask. Sai quyền trả PERMISSION_DENIED.

**Khi nói server tìm tài khoản và so mật khẩu**

[src/server/ticket_auth.c, dòng 107](../src/server/ticket_auth.c#L107)

```c
TicketResult ticket_login(TicketSession *session, struct json_object *data)
{
    const char *username = ticket_text(ticket_field(data, "username"));
    const char *password = ticket_text(ticket_field(data, "password"));
    if (!valid_username(username) || !valid_password(password))
        return ticket_invalid("Expected a valid username and password.");

    struct json_object *user = find_username(session->store, username);
    if (!user)
        return ticket_error("INVALID_CREDENTIALS", "Invalid username or password.");
    const char *stored_password = ticket_text(ticket_field(user, "password"));
    if (!stored_password || !valid_role(ticket_string(user, "role")))
        return ticket_store_error();
    if (strcmp(password, stored_password))
        return ticket_error("INVALID_CREDENTIALS", "Invalid username or password.");

    session->user_id = ticket_number(user, "id");
    return user_with_role(session->user_id, ticket_string(user, "role"));
}
```

ticket_login đọc username/password từ data, kiểm tra định dạng, gọi find_username tra trong users.json. Nếu tài khoản không có hoặc strcmp mật khẩu khác nhau thì trả INVALID_CREDENTIALS. Khi thông tin khớp, gán session->user_id và trả role cùng ID.

**Khi nói logout đưa session server về Guest**

[src/server/ticket_auth.c, dòng 127](../src/server/ticket_auth.c#L127)

```c
TicketResult ticket_logout(TicketSession *session, struct json_object *data)
{
    (void)data;
    session->user_id = 0;
    return ticket_ok(NULL);
}
```

Đoạn code trực tiếp đặt user_id = 0, trả ticket_ok(NULL) cho response data rỗng. Chương trình vẫn đọc request tiếp theo trên socket hiện tại.

**Khi nói UI tự chuyển sang Buyer hoặc Guest**

[src/client/ticket_cli.c, dòng 609](../src/client/ticket_cli.c#L609)

```c
    if (ok) {
        if (!strcmp(command->command, "login")) {
            session->role = role_from_text(text_field(reply, "role"));
            session->user_id = int_field(reply, "user_id");
        } else if (!strcmp(command->command, "logout")) {
            *session = (ClientSession){.role = GUEST};
        } else if (!strcmp(command->command, "set-role") &&
                   int_field(reply, "user_id") == session->user_id) {
            session->role = role_from_text(text_field(reply, "role"));
        }
        if (!strcmp(command->command, "seats")) {
            struct json_object *snapshot = ticket_field(reply, "showing");
            if (json_object_is_type(snapshot, json_type_object))
                json_object_object_add(seat_maps, showing_key, json_object_get(snapshot));
        }
        refresh_screen(*session);
        show_success(command, reply);
```

LOGIN lấy role và user_id từ response vào ClientSession. LOGOUT đặt ClientSession về GUEST. refresh_screen() vẽ lại giao diện, show_success() in thông báo kết quả.

### Bước 3 — Tìm kiếm phim theo tên

```text
search "Avatar"
```

**Nói trước khi gõ**

> Bây giờ em cần tìm một phim cụ thể theo tên, ví dụ Avatar. Client gửi từ khóa để server tìm trong danh mục phim.

**Message gửi trên socket**

```json
{"id":5,"action":"SEARCH_MOVIES","data":{"title":"Avatar"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=5 action=SEARCH_MOVIES user_id=7 data={"title":"Avatar"}
[T] SEND fd=4 id=5 action=SEARCH_MOVIES status=OK code=- response={"id":5,"status":"OK","data":{"movies":[{"id":2,"title":"Avatar","genre":"vien tuong","duration":162}]}}
```

**Nói khi log xuất hiện**

> Action SEARCH_MOVIES nhận payload title là Avatar, response trả mảng movies có phim ID 2. Thể loại và thời lượng được đọc từ movies.json. Kết quả có ID phim để dùng cho bước xem suất chiếu.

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

Tham số `false` dẫn đến nhánh dùng `wcsstr()` trong [ticket_store.c dòng 113](../src/server/ticket_store.c#L113). Vì vậy `search "Ava"` và `search "avatar"` đều tìm được Avatar. Khi không có bản ghi phù hợp, mảng `movies` rỗng và `show_list()` tại [ticket_cli.c dòng 468](../src/client/ticket_cli.c#L468) in `No movies found.`

#### Đoạn code trực tiếp để giải thích SEARCH_MOVIES

**Khi nói client gói tên phim thành payload title**

[src/client/ticket_cli.c, dòng 353](../src/client/ticket_cli.c#L353)

```c
    if (!strcmp(name, "search")) {
        if (count < 1)
            return 0;
        put_text(data, "title", words[0]);
        return put_options(data, words + 1, count - 1, page, 1);
    }
```

`count < 1` trả lỗi cú pháp. Với `search "Avatar"`, words[0] của fill_data là Avatar, được put_text thành trường title. Các tham số còn lại được kiểm tra theo danh sách page.

**Khi nói tìm phim và tạo ra trường movies trong response**

[src/server/ticket_catalog.c, dòng 54](../src/server/ticket_catalog.c#L54)

```c
TicketResult ticket_search(TicketSession *session, struct json_object *data)
{
    int after = page_cursor(data);
    const char *title = ticket_text(ticket_field(data, "title"));
    if (after < 0 || !ticket_valid_text(title, 1, 100))
        return ticket_invalid("Expected a title of 1–100 characters and an optional positive after_id.");

    Page page = {.items = json_object_new_array()};
    struct json_object *movies = ticket_rows(session->store, "movies");
    for (size_t i = 0; i < json_object_array_length(movies); i++) {
        struct json_object *movie = json_object_array_get_idx(movies, i);
        if (ticket_number(movie, "id") <= after || !ticket_case_match(ticket_string(movie, "title"), title, false))
            continue;

        struct json_object *row = json_object_new_object();
        copy_field(row, "id", movie, "id");
        copy_field(row, "title", movie, "title");
        copy_field(row, "genre", movie, "genre");
        copy_field(row, "duration", movie, "duration");
        if (!page_add(&page, row))
            break;
    }
    return page_result(page, "movies");
}
```

ticket_search đọc title, kiểm tra độ dài và cursor, lấy mảng movies từ store. Mỗi phim được so khớp chuỗi con; nếu phù hợp, copy id/title/genre/duration vào row rồi page_add. page_result trả `data.movies` và cursor nếu còn trang.

**Khi nói cách không phân biệt hoa thường và tìm chuỗi con**

[src/server/ticket_store.c, dòng 100](../src/server/ticket_store.c#L100)

```c
bool ticket_case_match(const char *text, const char *query, bool exact)
{
    wchar_t folded_text[501], folded_query[501];
    size_t text_length = mbstowcs(folded_text, text, 501);
    size_t query_length = mbstowcs(folded_query, query, 501);
    if (text_length >= 501 || query_length >= 501)
        return false;

    for (size_t i = 0; i < text_length; i++)
        folded_text[i] = towlower(folded_text[i]);
    for (size_t i = 0; i < query_length; i++)
        folded_query[i] = towlower(folded_query[i]);

    return exact ? wcscmp(folded_text, folded_query) == 0
                 : wcsstr(folded_text, folded_query) != NULL;
}
```

Hàm chuyển chuỗi UTF-8 sang wchar_t, dùng towlower cho cả chuỗi nguồn và từ khóa. exact=false chọn wcsstr() để tìm chuỗi con; exact=true chọn wcscmp() để so khớp toàn bộ.

### Bước 4 — Lọc phim theo thể loại, địa điểm, ngày và giờ

**Nói trước khi demo các bộ lọc**

> Em sẽ duyệt danh sách suất chiếu, sau đó áp dụng từng điều kiện riêng lẻ để chứng minh tính năng lọc theo thể loại, địa điểm và thời gian. Cuối cùng em kết hợp các bộ lọc trong cùng request.

#### Bước 4.1 — Duyệt toàn bộ suất chiếu

**Lệnh gõ**

```text
browse
```

**Message gửi trên socket**

```json
{"id":6,"action":"BROWSE_MOVIES","data":{}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=6 action=BROWSE_MOVIES user_id=7 data={}
[T] SEND fd=4 id=6 action=BROWSE_MOVIES status=OK code=- response={"id":6,"status":"OK","data":{"showings":[{"id":1,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV1","theater":"Phong1","location":"Hanoi","starts_at":"1999-12-29 20:30"},{"id":2,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV Vincom","theater":"Phong VIP","location":"Hanoi","starts_at":"2030-01-15 18:00"},{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"},{"id":4,"movie_id":3,"title":"The Dark Knight","genre":"hanh dong","cinema":"Lotte Cinema Da Nang","theater":"Phong1","location":"Da Nang","starts_at":"2030-01-15 18:00"},{"id":5,"movie_id":4,"title":"Inside Out","genre":"hoat hinh","cinema":"Galaxy Hai Phong","theater":"Phong1","location":"Hai Phong","starts_at":"2030-01-16 16:00"},{"id":6,"movie_id":5,"title":"The Conjuring","genre":"kinh di","cinema":"CGV Can Tho","theater":"Phong1","location":"Can Tho","starts_at":"2030-01-16 20:30"}]}}
```

**Nói khi log xuất hiện**

> Em chưa truyền bộ lọc nào nên payload là object rỗng. Server trả tất cả sáu suất đang có. Đây là danh sách suất chiếu, mỗi dòng đã ghép thông tin phim, rạp và phòng.

**Code xử lý lệnh browse khi không truyền bộ lọc**

[src/server/ticket_catalog.c, dòng 148](../src/server/ticket_catalog.c#L148)

```c
TicketResult ticket_browse(TicketSession *session, struct json_object *data)
{
    ShowingFilter filter = {0};
    int after = page_cursor(data);
    if (after < 0)
        return ticket_invalid("Expected a positive after_id.");
    if (!optional_filter(data, "genre", &filter.genre) ||
        (filter.genre && !ticket_valid_text(filter.genre, 1, 30)) ||
        !optional_filter(data, "location", &filter.location) ||
        (filter.location && !ticket_valid_text(filter.location, 1, 30)) ||
        !optional_filter(data, "date", &filter.date) || (filter.date && !ticket_valid_date(filter.date)) ||
        !optional_filter(data, "time", &filter.time) || (filter.time && !ticket_valid_time(filter.time)))
        return ticket_error("INVALID_FILTER", "Expected genre, location, date (YYYY-MM-DD), or time (HH:MM).");

    TicketStore *store = session->store;
    if (!known_filter(ticket_rows(store, "movies"), "genre", filter.genre) ||
        !known_filter(ticket_rows(store, "cinemas"), "location", filter.location))
        return ticket_error("INVALID_FILTER", "Unknown genre or cinema location.");
    return showing_page(store, after, filter);
}
```

`ShowingFilter filter = {0}` khởi tạo các trường. optional_filter cho phép bỏ qua trường tùy chọn; các kiểm tra chỉ thực hiện với bộ lọc đã nhập. Cuối hàm gọi showing_page để lấy kết quả.

**Code lấy dữ liệu liên kết của từng suất**

[src/server/ticket_catalog.c, dòng 109](../src/server/ticket_catalog.c#L109)

```c
static TicketResult showing_page(TicketStore *store, int after, ShowingFilter filter)
{
    Page page = {.items = json_object_new_array()};
    struct json_object *showings = ticket_rows(store, "showings");
    for (size_t i = 0; i < json_object_array_length(showings); i++) {
        struct json_object *showing = json_object_array_get_idx(showings, i);
        int movie_id = ticket_number(showing, "movie_id");
        if (ticket_number(showing, "id") <= after || (filter.movie_id && movie_id != filter.movie_id))
            continue;

        struct json_object *movie = ticket_find(store, "movies", movie_id);
        struct json_object *theater = ticket_find(store, "theaters", ticket_number(showing, "theater_id"));
        struct json_object *cinema = ticket_find(store, "cinemas", ticket_number(theater, "cinema_id"));
        const char *start = ticket_string(showing, "starts_at");
        if (!movie || !theater || !cinema || !ticket_valid_start(start)) {
            json_object_put(page.items);
            return ticket_store_error();
        }
```

Server duyệt mảng showings, lấy movie qua movie_id, theater qua theater_id, cinema qua theater.cinema_id và starts_at. Nếu dữ liệu liên kết hoặc ngày giờ bất hợp lệ, server trả lỗi nội bộ.

**Code trả các trường mà user nhìn thấy trong hàng của browse**

[src/server/ticket_catalog.c, dòng 133](../src/server/ticket_catalog.c#L133)

```c
        struct json_object *row = json_object_new_object();
        copy_field(row, "id", showing, "id");
        copy_field(row, "movie_id", showing, "movie_id");
        copy_field(row, "title", movie, "title");
        copy_field(row, "genre", movie, "genre");
        copy_field(row, "cinema", cinema, "name");
        copy_field(row, "theater", theater, "name");
        copy_field(row, "location", cinema, "location");
        ticket_put_text(row, "starts_at", start);
        if (!page_add(&page, row))
            break;
    }
    return page_result(page, "showings");
}
```

Server tạo row mới, dùng copy_field để ghép id, title, genre, cinema, theater, location và starts_at, sau đó thêm vào page. Đây là payload showings trong response.

#### Bước 4.2 — Lọc thể loại hành động

**Lệnh gõ**

```text
browse genre="hanh dong"
```

**Message gửi trên socket**

```json
{"id":7,"action":"BROWSE_MOVIES","data":{"genre":"hanh dong"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=7 action=BROWSE_MOVIES user_id=7 data={"genre":"hanh dong"}
[T] SEND fd=4 id=7 action=BROWSE_MOVIES status=OK code=- response={"id":7,"status":"OK","data":{"showings":[{"id":1,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV1","theater":"Phong1","location":"Hanoi","starts_at":"1999-12-29 20:30"},{"id":2,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV Vincom","theater":"Phong VIP","location":"Hanoi","starts_at":"2030-01-15 18:00"},{"id":4,"movie_id":3,"title":"The Dark Knight","genre":"hanh dong","cinema":"Lotte Cinema Da Nang","theater":"Phong1","location":"Da Nang","starts_at":"2030-01-15 18:00"}]}}
```

**Nói khi log xuất hiện**

> Payload chỉ có genre. Server kiểm tra thể loại có trong movies.json và lọc các suất có phim thuộc thể loại này. Log trả về suất 1, 2, 4. Hai suất P1 và một suất The Dark Knight đều thuộc hanh dong.

**Code riêng của bộ lọc genre**

[src/server/ticket_catalog.c, dòng 127](../src/server/ticket_catalog.c#L127)

```c
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;
```

Điều kiện đầu kiểm tra filter.genre khác NULL và tên thể loại phim không khớp; nếu vậy bỏ qua suất. Do truyền `true` vào ticket_case_match, genre phải khớp toàn bộ chuỗi.

**Code kiểm tra thể loại có trong danh mục**

[src/server/ticket_catalog.c, dòng 163](../src/server/ticket_catalog.c#L163)

```c
    if (!known_filter(ticket_rows(store, "movies"), "genre", filter.genre) ||
        !known_filter(ticket_rows(store, "cinemas"), "location", filter.location))
        return ticket_error("INVALID_FILTER", "Unknown genre or cinema location.");
    return showing_page(store, after, filter);
```

known_filter() duyệt movies.json và cinemas.json để xác nhận giá trị genre, location có tồn tại trước khi gọi showing_page. Nếu thể loại chưa có, trả INVALID_FILTER với thông điệp Unknown genre or cinema location.

#### Bước 4.3 — Lọc địa điểm HCM

**Lệnh gõ**

```text
browse location="HCM"
```

**Message gửi trên socket**

```json
{"id":8,"action":"BROWSE_MOVIES","data":{"location":"HCM"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=8 action=BROWSE_MOVIES user_id=7 data={"location":"HCM"}
[T] SEND fd=4 id=8 action=BROWSE_MOVIES status=OK code=- response={"id":8,"status":"OK","data":{"showings":[{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"}]}}
```

**Nói khi log xuất hiện**

> Payload có location. Server lấy `theater_id` từ suất, tra phòng, lấy `cinema_id` để tìm địa điểm từ cinemas.json. Chỉ suất 3 của Avatar tại HCM khớp.

**Code truy xuất location**

[src/server/ticket_catalog.c, dòng 119](../src/server/ticket_catalog.c#L119)

```c
        struct json_object *movie = ticket_find(store, "movies", movie_id);
        struct json_object *theater = ticket_find(store, "theaters", ticket_number(showing, "theater_id"));
        struct json_object *cinema = ticket_find(store, "cinemas", ticket_number(theater, "cinema_id"));
        const char *start = ticket_string(showing, "starts_at");
```

Từ suất chiếu tra phòng, từ phòng tra rạp bằng cinema_id. Location nằm trong object cinema; phần so khớp tại dòng 128 kiểm tra giá trị người dùng nhập với location của rạp.

**Điều kiện so khớp location**

[src/server/ticket_catalog.c, dòng 127](../src/server/ticket_catalog.c#L127)

```c
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;
```

Khi filter.location được cung cấp, server gọi ticket_case_match(ticket_string(cinema,"location"), filter.location, true). Suất thuộc rạp khác địa điểm sẽ bị bỏ qua.

#### Bước 4.4 — Lọc giờ 18:00

**Lệnh gõ**

```text
browse time=18:00
```

**Message gửi trên socket**

```json
{"id":9,"action":"BROWSE_MOVIES","data":{"time":"18:00"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=9 action=BROWSE_MOVIES user_id=7 data={"time":"18:00"}
[T] SEND fd=4 id=9 action=BROWSE_MOVIES status=OK code=- response={"id":9,"status":"OK","data":{"showings":[{"id":2,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV Vincom","theater":"Phong VIP","location":"Hanoi","starts_at":"2030-01-15 18:00"},{"id":4,"movie_id":3,"title":"The Dark Knight","genre":"hanh dong","cinema":"Lotte Cinema Da Nang","theater":"Phong1","location":"Da Nang","starts_at":"2030-01-15 18:00"}]}}
```

**Nói khi log xuất hiện**

> Payload có time. Server so khớp phần HH:MM của starts_at. Suất 2 và 4 cùng bắt đầu 18:00 nên cả hai được trả về, dù là hai phim và hai rạp khác nhau.

**Code kiểm tra định dạng và giá trị giờ**

[src/server/ticket_store.c, dòng 81](../src/server/ticket_store.c#L81)

```c
int ticket_valid_time(const char *time)
{
    if (!time || strlen(time) != 5 || time[2] != ':')
        return 0;
    int hour = digits(time, 2);
    int minute = digits(time + 3, 2);
    return hour >= 0 && hour < 24 && minute >= 0 && minute < 60;
}
```

ticket_valid_time yêu cầu chuỗi đúng 5 ký tự, dấu hai chấm ở vị trí 2, hour 0–23 và minute 0–59. Giá trị 25:00 bị từ chối.

**Code lấy phần giờ từ starts_at để lọc**

[src/server/ticket_catalog.c, dòng 127](../src/server/ticket_catalog.c#L127)

```c
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;
```

Với chuỗi `2030-01-15 18:00`, vị trí 11 là ký tự đầu của 18:00. strcmp(start+11, filter.time) bằng 0 nếu giờ trùng; khác 0 thì bỏ qua suất.

#### Bước 4.5 — Lọc ngày 2030-01-15

**Lệnh gõ**

```text
browse date=2030-01-15
```

**Message gửi trên socket**

```json
{"id":10,"action":"BROWSE_MOVIES","data":{"date":"2030-01-15"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=10 action=BROWSE_MOVIES user_id=7 data={"date":"2030-01-15"}
[T] SEND fd=4 id=10 action=BROWSE_MOVIES status=OK code=- response={"id":10,"status":"OK","data":{"showings":[{"id":2,"movie_id":1,"title":"P1","genre":"hanh dong","cinema":"CGV Vincom","theater":"Phong VIP","location":"Hanoi","starts_at":"2030-01-15 18:00"},{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"},{"id":4,"movie_id":3,"title":"The Dark Knight","genre":"hanh dong","cinema":"Lotte Cinema Da Nang","theater":"Phong1","location":"Da Nang","starts_at":"2030-01-15 18:00"}]}}
```

**Nói khi log xuất hiện**

> Payload có date. Dữ liệu trả về suất 2, 3, 4 vì ba suất có cùng ngày dù giờ khác nhau.

**Code kiểm tra ngày tháng và năm nhuận**

[src/server/ticket_store.c, dòng 65](../src/server/ticket_store.c#L65)

```c
int ticket_valid_date(const char *date)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (!date || strlen(date) != 10 || date[4] != '-' || date[7] != '-')
        return 0;

    int year = digits(date, 4);
    int month = digits(date + 5, 2);
    int day = digits(date + 8, 2);
    if (year < 1 || month < 1 || month > 12 || day < 1)
        return 0;

    int leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return day <= days[month - 1] + (month == 2 && leap);
}
```

ticket_valid_date kiểm tra đúng 10 ký tự cùng dấu gạch ngang; tách year, month, day, kiểm tra số ngày tối đa theo tháng và năm nhuận. Ngày 2030-02-30 trả false.

**Code lấy phần ngày để lọc**

[src/server/ticket_catalog.c, dòng 127](../src/server/ticket_catalog.c#L127)

```c
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;
```

strncmp(start, filter.date, 10) so 10 ký tự `YYYY-MM-DD`. Nếu khác ngày cần lọc, continue bỏ qua suất đó.

#### Bước 4.6 — Kết hợp thể loại, địa điểm, ngày và giờ

**Lệnh gõ**

```text
browse genre="hanh dong" location="Da Nang" date=2030-01-15 time=18:00
```

**Message gửi trên socket**

```json
{"id":11,"action":"BROWSE_MOVIES","data":{"genre":"hanh dong","location":"Da Nang","date":"2030-01-15","time":"18:00"}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=11 action=BROWSE_MOVIES user_id=7 data={"genre":"hanh dong","location":"Da Nang","date":"2030-01-15","time":"18:00"}
[T] SEND fd=4 id=11 action=BROWSE_MOVIES status=OK code=- response={"id":11,"status":"OK","data":{"showings":[{"id":4,"movie_id":3,"title":"The Dark Knight","genre":"hanh dong","cinema":"Lotte Cinema Da Nang","theater":"Phong1","location":"Da Nang","starts_at":"2030-01-15 18:00"}]}}
```

**Nói khi log xuất hiện**

> Payload chứa đủ bốn điều kiện. Chỉ suất 4 của The Dark Knight đồng thời là phim hành động, tại Da Nang, đúng ngày 2030-01-15 và 18:00. Đây là minh chứng bộ lọc kết hợp AND.

**Code chuyển nhiều key=value thành một JSON data**

[src/client/ticket_cli.c, dòng 259](../src/client/ticket_cli.c#L259)

```c
static int put_options(struct json_object *data, char **words, int count,
                       const char *const *allowed, size_t allowed_count)
{
    for (int i = 0; i < count; i++) {
        char *equals = strchr(words[i], '=');
        if (!equals)
            return 0;
        *equals = '\0';
        const char *key = words[i];
        const char *value = equals + 1;
        int found = 0;
        for (size_t j = 0; j < allowed_count; j++) {
            if (!strcmp(key, allowed[j])) {
                found = 1;
                break;
            }
        }
        if (!found || ticket_field(data, key) || !*value)
            return 0;
        if (!strcmp(key, "after_id") || !strcmp(key, "theater_id") || !strcmp(key, "cinema_id")) {
            if (!put_id(data, key, value))
                return 0;
        } else {
            put_text(data, key, value);
        }
    }
    return 1;
```

Vòng lặp kiểm tra tên option, giá trị và trùng option. genre, location, date, time được put_text vào cùng một object. after_id, theater_id, cinema_id là trường số nguyên.

**Code giải thích vì sao điều kiện tạo kết quả AND**

[src/server/ticket_catalog.c, dòng 127](../src/server/ticket_catalog.c#L127)

```c
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;
```

Mỗi mệnh đề trong if mô tả một lý do loại suất. Chỉ cần một trong các điều kiện đã nhập không khớp thì continue. Do đó suất được giữ lại phải thỏa mãn đồng thời tất cả các điều kiện đã nhập.

#### Bảng đối chiếu kết quả nhanh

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
| Kiểm tra ngày không tồn tại ở đâu?                       | [ticket_store.c dòng 65](../src/server/ticket_store.c#L65)       | Kiểm tra tháng, ngày tối đa và năm nhuận.                                                    |
| Kiểm tra giờ sai ở đâu?                                     | [ticket_store.c dòng 81](../src/server/ticket_store.c#L81)       | Giờ từ 0 đến 23, phút từ 0 đến 59.                                                           |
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

**Nói trước khi gõ**

> Phim Avatar có movie ID 2 từ kết quả tìm kiếm. Em dùng ID đó để tra các suất chiếu của riêng Avatar.

**Message gửi trên socket**

```json
{"id":12,"action":"GET_SHOWINGS","data":{"movie_id":2}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=12 action=GET_SHOWINGS user_id=7 data={"movie_id":2}
[T] SEND fd=4 id=12 action=GET_SHOWINGS status=OK code=- response={"id":12,"status":"OK","data":{"showings":[{"id":3,"movie_id":2,"title":"Avatar","genre":"vien tuong","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30"}]}}
```

**Nói khi log xuất hiện**

> Payload là movie_id=2. Response trả showings, trong đó showing ID 3 nối phim Avatar với phòng Phong2 của CGV2 và giờ 19:30. Tiếp theo em dùng showing ID 3 để xem ghế.

Kết quả là suất #3 của Avatar, tại CGV2, Phong2, HCM, ngày 2030-01-15 lúc 19:30. Movie ID 2 và showing ID 3 là hai ID khác nhau.

**Mở code khi được hỏi** [ticket_catalog.c dòng 169](../src/server/ticket_catalog.c#L169). `ticket_showings()` kiểm tra movie ID tồn tại rồi gọi lại `showing_page()` với điều kiện `.movie_id = movie_id`. Cùng hàm duyệt suất phục vụ cả `browse` và `showings`.

#### Đoạn code trực tiếp cho GET_SHOWINGS

**Khi nói movie ID được kiểm tra và chuyển thành điều kiện lọc**

[src/server/ticket_catalog.c, dòng 169](../src/server/ticket_catalog.c#L169)

```c
TicketResult ticket_showings(TicketSession *session, struct json_object *data)
{
    int movie_id = ticket_number(data, "movie_id");
    int after = page_cursor(data);
    if (!movie_id || after < 0)
        return ticket_invalid("Expected a positive movie_id and an optional positive after_id.");
    if (!ticket_find(session->store, "movies", movie_id))
        return ticket_error("NOT_FOUND", "Movie not found.");
    return showing_page(session->store, after, (ShowingFilter){.movie_id = movie_id});
}
```

ticket_showings đọc movie_id, kiểm tra ID dương và movie tồn tại, rồi dùng showing_page với ShowingFilter.movie_id. Điều kiện bỏ qua phim khác nằm ở [ticket_catalog.c dòng 116](../src/server/ticket_catalog.c#L116). Do đó showings 2 chỉ lấy suất của Avatar, trả showing ID 3.

### Bước 6 — Xem sơ đồ ghế trống

```text
seats 3
```

**Nói trước khi gõ**

> Em chọn suất chiếu số 3 và yêu cầu server trả sơ đồ ghế hiện tại trước khi quyết định đặt.

**Message gửi trên socket**

```json
{"id":13,"action":"GET_SEATS","data":{"showing_id":3}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=13 action=GET_SEATS user_id=7 data={"showing_id":3}
[T] SEND fd=4 id=13 action=GET_SEATS status=OK code=- response={"id":13,"status":"OK","data":{"layout":"4x8","booked":[],"showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Nói khi log xuất hiện**

> GET_SEATS gửi showing_id=3. Response chứa layout 4x8, booked là mảng rỗng và showing chứa phòng 2 cùng giờ chiếu. Client dựng sơ đồ 32 ghế từ kích thước phòng và danh sách ghế đã đặt. Showing trong response còn được client lưu lại để kiểm tra lịch có đổi khi gửi BOOK_TICKETS.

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
- [ticket_cli.c dòng 417](../src/client/ticket_cli.c#L417) — `show_seat_map()` dựng mảng ghế trên client, dùng `XX` cho vị trí đã đặt.

#### Đoạn code trực tiếp cho GET_SEATS

**Khi nói layout lấy từ phòng của suất chiếu**

[src/server/ticket_booking.c, dòng 56](../src/server/ticket_booking.c#L56)

```c
TicketResult ticket_get_seats(TicketSession *session, struct json_object *data)
{
    int showing_id = ticket_id(ticket_field(data, "showing_id"));
    if (!showing_id)
        return ticket_invalid("Expected a positive showing_id.");

    TicketStore *store = session->store;
    struct json_object *showing = ticket_find(store, "showings", showing_id);
    if (!showing)
        return ticket_error("NOT_FOUND", "Showing not found.");

    int theater_id = ticket_number(showing, "theater_id");
    struct json_object *theater = ticket_find(store, "theaters", theater_id);
    int rows = ticket_number(theater, "rows"), columns = ticket_number(theater, "columns");
    if (rows < 1 || rows > 26 || columns < 1 || columns > 20)
        return ticket_store_error();

    struct json_object *booked = booked_for(store, showing_id);
    if (!booked)
        return ticket_store_error();
    json_object_array_sort(booked, compare_seats);

    char layout[16];
    snprintf(layout, sizeof(layout), "%dx%d", rows, columns);
    struct json_object *snapshot = json_object_new_object();
    ticket_put_number(snapshot, "theater_id", theater_id);
    ticket_put_text(snapshot, "starts_at", ticket_string(showing, "starts_at"));

    TicketResult result = ticket_ok(NULL);
    ticket_put_text(result.data, "layout", layout);
    json_object_object_add(result.data, "booked", booked);
    json_object_object_add(result.data, "showing", snapshot);
    return result;
}
```

ticket_get_seats tìm showing bằng showing_id, tra theater_id của suất, lấy rows và columns từ theaters. booked_for trả các ghế đang bị chiếm. Dòng 79 tạo layout dạng 4x8; dòng 80–87 gắn snapshot phòng/giờ và danh sách booked vào response.

**Khi nói danh sách ghế đã đặt chỉ thuộc đúng suất**

[src/server/ticket_booking.c, dòng 19](../src/server/ticket_booking.c#L19)

```c
bool ticket_booking_cancelled(struct json_object *booking)
{
    return !strcmp(ticket_string(booking, "status"), "CANCELLED");
}

static struct json_object *booked_for(TicketStore *store, int showing_id)
{
    struct json_object *booked = json_object_new_array();
    struct json_object *bookings = ticket_rows(store, "bookings");
    size_t count = json_object_array_length(bookings);
    for (size_t i = 0; i < count; i++) {
        struct json_object *booking = json_object_array_get_idx(bookings, i);
        if (ticket_number(booking, "showing_id") != showing_id || ticket_booking_cancelled(booking))
            continue;
        struct json_object *seats = ticket_field(booking, "seats");
        if (!json_object_is_type(seats, json_type_array)) {
            json_object_put(booked);
            return NULL;
        }
        for (size_t j = 0; j < json_object_array_length(seats); j++) {
            struct json_object *seat = json_object_array_get_idx(seats, j);
            if (!seat_column(ticket_text(seat))) {
                json_object_put(booked);
                return NULL;
            }
            json_object_array_add(booked, json_object_get(seat));
        }
    }
    return booked;
}
```

booked_for duyệt bookings.json; bỏ qua record có showing_id khác hoặc status CANCELLED. Với record còn hiệu lực, thêm từng mã ghế trong seats vào mảng booked. Booking ID 1 của suất 1 không ảnh hưởng ghế suất 3.

**Khi nói client vẽ từng vị trí ghế**

[src/client/ticket_cli.c, dòng 417](../src/client/ticket_cli.c#L417)

```c
static void show_seat_map(struct json_object *data)
{
    const char *layout = text_field(data, "layout");
    int rows, columns;
    if (sscanf(layout, "%dx%d", &rows, &columns) != 2 ||
        rows < 1 || rows > 26 || columns < 1 || columns > 20) {
        puts("Invalid seat map received.");
        return;
    }

    int taken[26][20] = {{0}};
    int available = rows * columns;
    struct json_object *booked = ticket_field(data, "booked");
    if (!json_object_is_type(booked, json_type_array))
        return;
    for (size_t i = 0; i < json_object_array_length(booked); i++) {
        const char *label = ticket_text(json_object_array_get_idx(booked, i));
        if (label && label[0] >= 'A' && label[0] < 'A' + rows) {
            int column = atoi(label + 1);
            if (column >= 1 && column <= columns && !taken[label[0] - 'A'][column - 1]) {
                taken[label[0] - 'A'][column - 1] = 1;
                available--;
            }
        }
    }
```

show_seat_map parse layout để xác định kích thước. Mảng taken[26][20] ban đầu bằng 0, rồi các ghế trong booked được chuyển thành chỉ số hàng/cột và đặt bằng 1.

**Khi nói XX là ghế đã đặt**

[src/client/ticket_cli.c, dòng 448](../src/client/ticket_cli.c#L448)

```c
    puts("Screen");
    const char *bold = ui_style("\033[1m");
    const char *reset = ui_style("\033[0m");
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < columns; col++) {
            char label[4];
            snprintf(label, sizeof(label), "%c%d", 'A' + row, col + 1);
            if (taken[row][col])
                printf(" %s%-3s%s", bold, "XX", reset);
            else
                printf(" %-3s", label);
        }
        putchar('\n');
    }
    puts(available ? "XX = booked. Choose available labels with the book command."
                   : "XX = booked. This showing is sold out.");
}
```

Hai vòng for tạo từng mã ghế bằng chữ A + row và số col + 1. Vị trí có taken bằng 1 in XX in đậm, các vị trí khác in mã ghế. Khi booked rỗng, toàn bộ 32 vị trí còn trống.

### Bước 7 — Đặt nhiều ghế trong một request

```text
book 3 A1 A2 A3
```

**Nói trước khi gõ**

> Em chọn ba ghế A1, A2, A3 của cùng suất chiếu, rồi gửi chúng trong một request đặt vé.

**Message gửi trên socket**

```json
{"id":14,"action":"BOOK_TICKETS","data":{"showing_id":3,"seats":["A1","A2","A3"],"expected_showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=14 action=BOOK_TICKETS user_id=7 data={"showing_id":3,"seats":["A1","A2","A3"],"expected_showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}
[T] SEND fd=4 id=14 action=BOOK_TICKETS status=OK code=- response={"id":14,"status":"OK","data":{"booking_id":2}}
```

**Nói khi log xuất hiện**

> Payload chứa showing_id và mảng seats có ba mã ghế. expected_showing được client tự bổ sung từ GET_SEATS trước đó. Server kiểm tra toàn bộ ghế, xác định tài khoản đặt từ session user_id=7, lưu một booking và trả booking_id=2. Một booking chứa cả ba ghế.

- Server kiểm tra suất chiếu, sơ đồ, từng ghế và tình trạng ghế đã được đặt.
- Toàn bộ ba ghế được lưu trong cùng một booking.
- Client in `Booking #2 confirmed.` nếu booking #1 vẫn là lượt đặt duy nhất trước demo. Ghi nhớ booking ID thực tế.

**Mở code khi được hỏi**

Tại [ticket_booking.c dòng 111](../src/server/ticket_booking.c#L111), `ticket_book()` thực hiện theo thứ tự sau.

1. Dòng 113 — kiểm tra showing ID và mảng `seats`.
2. Dòng 128 — kiểm tra số ghế trong giới hạn 1–10.
3. Dòng 133 — kiểm tra định dạng mã ghế và ghế bị lặp.
4. Dòng 144 — tìm suất chiếu, kiểm tra snapshot tại dòng 148.
5. Dòng 156 — kiểm tra từng ghế nằm trong kích thước phòng.
6. Dòng 161 — gọi `check_seats()` để kiểm tra ghế đã được đặt hay chưa.
7. Dòng 172 — tạo JSON booking chỉ sau khi mọi kiểm tra thành công.
8. [ticket_store.c dòng 407](../src/server/ticket_store.c#L407) — `ticket_store_finish()` ghi dữ liệu trước khi handler trả response.

Khi thầy hỏi vì sao một ghế đã có người đặt làm cả lượt thất bại, mở dòng 161–163. Nếu `availability.code` tồn tại, hàm trả lỗi ngay. Dòng tạo booking 172 chưa được thực hiện.

#### Đoạn code trực tiếp cho BOOK_TICKETS

**Khi nói client tạo mảng seats từ lệnh**

[src/client/ticket_cli.c, dòng 322](../src/client/ticket_cli.c#L322)

```c
static int put_seats(struct json_object *data, char **words, int count)
{
    if (count < 2 || count > 1 + TICKET_BATCH_MAX || !put_id(data, "showing_id", words[0]))
        return 0;

    struct json_object *seats = json_object_new_array();
    json_object_object_add(data, "seats", seats);
    for (int i = 1; i < count; i++) {
        if (words[i][0])
            words[i][0] = (char)toupper((unsigned char)words[i][0]);
        json_object_array_add(seats, json_object_new_string(words[i]));
    }
    return 1;
}
```

put_seats kiểm tra số tham số, chuyển showing_id thành số nguyên, tạo JSON array seats và thêm từng ghế. Dòng 331 chuyển chữ cái đầu mỗi mã sang chữ hoa, nên a1 được gửi dưới dạng A1.

**Khi nói expected_showing tự được client thêm vào request**

[src/client/ticket_cli.c, dòng 561](../src/client/ticket_cli.c#L561)

```c
    int showing_id = int_field(data, "showing_id");
    char showing_key[16];
    snprintf(showing_key, sizeof(showing_key), "%d", showing_id);
    if (!strcmp(command->command, "book")) {
        struct json_object *snapshot = ticket_field(seat_maps, showing_key);
        if (snapshot)
            json_object_object_add(data, "expected_showing", json_object_get(snapshot));
    }
```

exchange lấy showing ID từ payload, dùng nó làm khóa tìm snapshot đã lưu từ GET_SEATS. Nếu có snapshot, thêm expected_showing. Dòng 619–622 của exchange lưu snapshot mỗi lần xem ghế thành công.

**Khi nói server kiểm tra định dạng, số lượng và ghế trùng**

[src/server/ticket_booking.c, dòng 111](../src/server/ticket_booking.c#L111)

```c
TicketResult ticket_book(TicketSession *session, struct json_object *data)
{
    int showing_id = ticket_id(ticket_field(data, "showing_id"));
    struct json_object *selection = ticket_field(data, "seats");
    if (!showing_id || !json_object_is_type(selection, json_type_array))
        return ticket_invalid("Expected showing_id and a seat array.");

    int expected_theater = 0;
    const char *expected_start = NULL;
    struct json_object *snapshot;
    if (json_object_object_get_ex(data, "expected_showing", &snapshot)) {
        expected_theater = ticket_number(snapshot, "theater_id");
        expected_start = ticket_text(ticket_field(snapshot, "starts_at"));
        if (!expected_theater || !ticket_valid_start(expected_start))
            return ticket_invalid("Expected a theater_id and starts_at in expected_showing.");
    }

    size_t count = json_object_array_length(selection);
    if (count < 1 || count > TICKET_BATCH_MAX)
        return ticket_invalid("Choose 1–10 distinct seats, for example A1, A2.");

    const char *seats[TICKET_BATCH_MAX];
    for (size_t i = 0; i < count; i++) {
        seats[i] = ticket_text(json_object_array_get_idx(selection, i));
        if (!seat_column(seats[i]))
            return ticket_invalid("Seat labels must start with a row letter followed by a seat number.");
        for (size_t j = 0; j < i; j++) {
            if (!strcmp(seats[i], seats[j]))
                return ticket_invalid("Select each seat only once.");
        }
    }
```

Server đọc showing_id và seats, kiểm tra kiểu dữ liệu, xác thực expected_showing nếu có, giới hạn 1–10 ghế. Vòng lặp kiểm tra mã ghế bằng seat_column, sau đó so với các ghế đã duyệt để phát hiện mã bị lặp.

**Khi nói server kiểm tra suất chiếu và giới hạn phòng**

[src/server/ticket_booking.c, dòng 143](../src/server/ticket_booking.c#L143)

```c
    TicketStore *store = session->store;
    struct json_object *showing = ticket_find(store, "showings", showing_id);
    if (!showing)
        return ticket_error("NOT_FOUND", "Showing not found.");
    int theater_id = ticket_number(showing, "theater_id");
    if (expected_theater &&
        (expected_theater != theater_id || strcmp(expected_start, ticket_string(showing, "starts_at"))))
        return ticket_error("SHOWING_CHANGED", "The showing changed. Open the seat map again before booking.");

    struct json_object *theater = ticket_find(store, "theaters", theater_id);
    int rows = ticket_number(theater, "rows"), columns = ticket_number(theater, "columns");
    if (rows < 1 || rows > 26 || columns < 1 || columns > 20)
        return ticket_store_error();
    for (size_t i = 0; i < count; i++) {
        if (seats[i][0] - 'A' >= rows || seat_column(seats[i]) > columns)
            return ticket_invalid("At least one seat is outside the theater layout.");
    }
```

Nếu showing không tồn tại, trả NOT_FOUND. Nếu snapshot khác phòng hoặc giờ hiện tại, trả SHOWING_CHANGED. Sau đó lấy kích thước phòng, kiểm tra từng mã ghế nằm trong số hàng và cột của phòng.

**Khi nói server kiểm tra ghế đã có người đặt**

[src/server/ticket_booking.c, dòng 91](../src/server/ticket_booking.c#L91)

```c
static TicketResult check_seats(TicketStore *store, int showing_id, const char **seats, size_t count)
{
    struct json_object *booked = booked_for(store, showing_id);
    if (!booked)
        return ticket_store_error();

    for (size_t i = 0; i < count; i++) {
        for (size_t j = 0; j < json_object_array_length(booked); j++) {
            if (!strcmp(seats[i], ticket_text(json_object_array_get_idx(booked, j)))) {
                char message[64];
                snprintf(message, sizeof(message), "Seat %s is already booked.", seats[i]);
                json_object_put(booked);
                return ticket_error("SEAT_UNAVAILABLE", message);
            }
        }
    }
    json_object_put(booked);
    return (TicketResult){0};
}
```

check_seats lấy danh sách ghế đã đặt bằng booked_for rồi so sánh từng ghế yêu cầu với từng ghế cũ. Nếu trùng, lập thông báo Seat ... is already booked. và trả SEAT_UNAVAILABLE ngay.

**Khi nói đặt nhiều ghế là một lượt và không ghi nếu có ghế lỗi**

[src/server/ticket_booking.c, dòng 161](../src/server/ticket_booking.c#L161)

```c
    TicketResult availability = check_seats(store, showing_id, seats, count);
    if (availability.code)
        return availability;

    time_t now = time(NULL);
    struct tm utc;
    char created_at[32];
    if (now == (time_t)-1 || !gmtime_r(&now, &utc) ||
        !strftime(created_at, sizeof(created_at), "%Y-%m-%d %H:%M:%S", &utc))
        return ticket_store_error();

    struct json_object *booking = json_object_new_object();
    ticket_put_number(booking, "user_id", session->user_id);
    ticket_put_number(booking, "showing_id", showing_id);
    ticket_put_text(booking, "created_at", created_at);
    ticket_put_text(booking, "status", "CONFIRMED");
    json_object_object_add(booking, "seats", json_object_get(selection));
    int booking_id = ticket_append(store, "bookings", booking);
    return booking_id ? ticket_created("booking_id", booking_id) : ticket_store_error();
}
```

Dòng 161 gọi check_seats; availability.code có giá trị thì return trước khi tạo booking. Nếu thành công, tạo một JSON object có user_id lấy từ session, showing_id, created_at, status CONFIRMED và toàn bộ mảng seats. ticket_append cấp một booking ID cho cả lượt. ticket_store_finish đã được giải thích ở bước đăng ký sẽ ghi collection bookings.

### Bước 8 — Xem lại sơ đồ

```text
seats 3
```

**Nói trước khi gõ**

> Em xem lại đúng suất đã đặt để kiểm chứng trạng thái các ghế thay đổi sau khi server lưu booking.

**Message gửi trên socket**

```json
{"id":15,"action":"GET_SEATS","data":{"showing_id":3}}
```

**Log trên server** (trường `response=` chứa toàn bộ message phản hồi)

```text
[T] RECV fd=4 id=15 action=GET_SEATS user_id=7 data={"showing_id":3}
[T] SEND fd=4 id=15 action=GET_SEATS status=OK code=- response={"id":15,"status":"OK","data":{"layout":"4x8","booked":["A1","A2","A3"],"showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Nói khi log xuất hiện**

> Request GET_SEATS có cùng showing_id=3 nhưng request ID mới là 15. Response bây giờ chứa booked gồm A1, A2, A3. Client đọc mảng này và đánh dấu XX tại ba vị trí tương ứng. Điều này chứng minh dữ liệu đã được cập nhật trên server và được đọc lại ở request tiếp theo.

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

**Mở code khi được hỏi** [ticket_store.c dòng 379](../src/server/ticket_store.c#L379). `ticket_store_open()` khóa dữ liệu và gọi `load_store()` tại dòng 400; lần GET_SEATS sau đó đọc phiên bản bookings.json mới nhất. [ticket_booking.c dòng 73](../src/server/ticket_booking.c#L73) lấy ghế đã đặt từ store vừa mở.

Đến đây đã hoàn thành các chức năng Buyer được tính điểm trong rubric.

#### Đoạn code trực tiếp chứng minh sơ đồ đọc dữ liệu mới

**Khi nói mỗi action nghiệp vụ server đọc lại dữ liệu**

[src/server/request_handler.c, dòng 159](../src/server/request_handler.c#L159)

```c
        TicketStore store;
        if (ticket_store_open(&store, false) != 0) {
            result = ticket_store_error();
        } else {
            session->store = &store;
            result = authorize(session, action);
            if (!result.code)
                result = action->handle(session, data);
            result = ticket_store_finish(&store, result);
            session->store = NULL;
        }
```

Mỗi message hợp lệ mở một TicketStore mới bằng ticket_store_open(..., false), rồi authorize, gọi handler và ticket_store_finish. ticket_store_open gọi load_store đọc các file JSON. Vì BOOK_TICKETS trước đó đã ghi thành công bookings.json, GET_SEATS tiếp theo nhận danh sách ghế mới.

**Khi nói vì sao A1–A3 chuyển thành XX sau khi đặt**

[src/client/ticket_cli.c, dòng 432](../src/client/ticket_cli.c#L432)

```c
    for (size_t i = 0; i < json_object_array_length(booked); i++) {
        const char *label = ticket_text(json_object_array_get_idx(booked, i));
        if (label && label[0] >= 'A' && label[0] < 'A' + rows) {
            int column = atoi(label + 1);
            if (column >= 1 && column <= columns && !taken[label[0] - 'A'][column - 1]) {
                taken[label[0] - 'A'][column - 1] = 1;
                available--;
            }
        }
    }
```

Mảng booked trong response vừa nhận chứa A1, A2, A3. Vòng lặp đánh dấu taken[0][0], taken[0][1], taken[0][2] = 1. Vòng vẽ tại dòng 455 in XX cho các vị trí đã đánh dấu.

## 5. Demo mở rộng và ngoại lệ theo cùng kết nối

Sau bước 8, phần Buyer được tính điểm đã hoàn thành. Nếu giáo viên muốn biết Buyer còn thao tác được gì, tiếp tục theo đúng thứ tự dưới đây. Kịch bản này minh họa xem rạp/phòng, lịch sử, lỗi đặt nhiều ghế, bảo vệ booking của người khác, hủy vé và đóng kết nối. Các request ID nối tiếp phần 4, bắt đầu từ id=16.

```text
cinemas
theaters
theaters cinema_id=2
bookings
book 3 A4 A2
seats 3
cancel-booking 1
cancel-booking 2
bookings
seats 3
logout
exit
```

Booking ID 2 là giá trị của lượt thử. Nếu lượt đặt ở bước 7 nhận ID khác, dùng ID thực tế đó khi hủy booking của mình.

### Bước 9.1 — Xem danh sách rạp

**Nói trước khi gõ**

> Em xem danh mục rạp và địa điểm hiện có của hệ thống.

**Lệnh gõ**

```text
cinemas
```

**Message gửi trên socket**

```json
{"id":16,"action":"LIST_CINEMAS","data":{}}
```

**Log trên server**

```text
[T] RECV fd=4 id=16 action=LIST_CINEMAS user_id=7 data={}
[T] SEND fd=4 id=16 action=LIST_CINEMAS status=OK code=- response={"id":16,"status":"OK","data":{"cinemas":[{"id":1,"name":"CGV1","location":"Hanoi"},{"id":2,"name":"CGV2","location":"HCM"},{"id":3,"name":"CGV Vincom","location":"Hanoi"},{"id":4,"name":"Lotte Cinema Da Nang","location":"Da Nang"},{"id":5,"name":"Galaxy Hai Phong","location":"Hai Phong"},{"id":6,"name":"CGV Can Tho","location":"Can Tho"}]}}
```

**Nói khi log xuất hiện**

> LIST_CINEMAS không cần tham số nên data rỗng. Response trả sáu rạp cùng ID, tên, địa điểm. Buyer có thể lấy cinema ID để lọc phòng ở bước tiếp theo.

**Mở code khi được hỏi**

[ticket_catalog.c dòng 180](../src/server/ticket_catalog.c#L180) — `ticket_cinemas()` duyệt cinemas.json theo cursor; [ticket_cli.c dòng 466](../src/client/ticket_cli.c#L466) hiển thị danh sách.

**Code thực tế trả danh sách cinema**

[src/server/ticket_catalog.c, dòng 180](../src/server/ticket_catalog.c#L180)

```c
TicketResult ticket_cinemas(TicketSession *session, struct json_object *data)
{
    int after = page_cursor(data);
    if (after < 0)
        return ticket_invalid("Expected a positive after_id.");

    Page page = {.items = json_object_new_array()};
    struct json_object *cinemas = ticket_rows(session->store, "cinemas");
    for (size_t i = 0; i < json_object_array_length(cinemas); i++) {
        struct json_object *cinema = json_object_array_get_idx(cinemas, i);
        if (ticket_number(cinema, "id") <= after)
            continue;
        struct json_object *row = json_object_new_object();
        copy_field(row, "id", cinema, "id");
        copy_field(row, "name", cinema, "name");
        copy_field(row, "location", cinema, "location");
        if (!page_add(&page, row))
            break;
    }
    return page_result(page, "cinemas");
}
```

ticket_cinemas lấy cursor, duyệt cinemas từ store, bỏ qua các ID <= after_id, copy id/name/location và thêm vào page. page_result trả mảng cinemas. Nếu gọi `cinemas` thì after=0, lấy các rạp có ID dương.

### Bước 9.2 — Xem danh sách phòng chiếu

**Nói trước khi gõ**

> Em xem tất cả phòng của các rạp, bao gồm kích thước sơ đồ ghế.

**Lệnh gõ**

```text
theaters
```

**Message gửi trên socket**

```json
{"id":17,"action":"LIST_THEATERS","data":{}}
```

**Log trên server**

```text
[T] RECV fd=4 id=17 action=LIST_THEATERS user_id=7 data={}
[T] SEND fd=4 id=17 action=LIST_THEATERS status=OK code=- response={"id":17,"status":"OK","data":{"theaters":[{"id":1,"cinema":"CGV1","location":"Hanoi","theater":"Phong1","rows":20,"columns":20},{"id":2,"cinema":"CGV2","location":"HCM","theater":"Phong2","rows":4,"columns":8},{"id":3,"cinema":"CGV Vincom","location":"Hanoi","theater":"Phong VIP","rows":5,"columns":8},{"id":4,"cinema":"Lotte Cinema Da Nang","location":"Da Nang","theater":"Phong1","rows":6,"columns":10},{"id":5,"cinema":"Galaxy Hai Phong","location":"Hai Phong","theater":"Phong1","rows":4,"columns":6},{"id":6,"cinema":"CGV Can Tho","location":"Can Tho","theater":"Phong1","rows":5,"columns":10}]}}
```

**Nói khi log xuất hiện**

> LIST_THEATERS trả danh sách phòng, ID, tên rạp, địa điểm, tên phòng, rows và columns. Server nối theater với cinema theo cinema_id. Hiện có sáu phòng.

**Mở code khi được hỏi**

[ticket_catalog.c dòng 202](../src/server/ticket_catalog.c#L202) — `ticket_theaters()` duyệt phòng, tra bản ghi cinema và ghép các trường trả về.

**Code thực tế nối theater với cinema**

[src/server/ticket_catalog.c, dòng 215](../src/server/ticket_catalog.c#L215)

```c
    struct json_object *theaters = ticket_rows(store, "theaters");
    for (size_t i = 0; i < json_object_array_length(theaters); i++) {
        struct json_object *theater = json_object_array_get_idx(theaters, i);
        if (ticket_number(theater, "id") <= after ||
            (has_cinema && ticket_number(theater, "cinema_id") != cinema_id))
            continue;
        struct json_object *cinema = ticket_find(store, "cinemas", ticket_number(theater, "cinema_id"));
        if (!cinema) {
            json_object_put(page.items);
            return ticket_store_error();
        }

        struct json_object *row = json_object_new_object();
        copy_field(row, "id", theater, "id");
        copy_field(row, "cinema", cinema, "name");
        copy_field(row, "location", cinema, "location");
        copy_field(row, "theater", theater, "name");
        copy_field(row, "rows", theater, "rows");
        copy_field(row, "columns", theater, "columns");
        if (!page_add(&page, row))
            break;
    }
    return page_result(page, "theaters");
}
```

ticket_theaters duyệt mảng theaters, đọc cinema_id của mỗi phòng rồi dùng ticket_find tra rạp. Server copy name/location từ cinema và name/rows/columns từ theater để tạo response.

### Bước 9.3 — Chỉ xem phòng thuộc rạp số 2

**Nói trước khi gõ**

> Em muốn biết riêng CGV2 có những phòng nào nên truyền thêm cinema_id=2.

**Lệnh gõ**

```text
theaters cinema_id=2
```

**Message gửi trên socket**

```json
{"id":18,"action":"LIST_THEATERS","data":{"cinema_id":2}}
```

**Log trên server**

```text
[T] RECV fd=4 id=18 action=LIST_THEATERS user_id=7 data={"cinema_id":2}
[T] SEND fd=4 id=18 action=LIST_THEATERS status=OK code=- response={"id":18,"status":"OK","data":{"theaters":[{"id":2,"cinema":"CGV2","location":"HCM","theater":"Phong2","rows":4,"columns":8}]}}
```

**Nói khi log xuất hiện**

> Response chỉ còn Phong2 của CGV2 tại HCM, bố cục 4x8. Đây là lọc theo quan hệ ID giữa phòng và rạp.

**Mở code khi được hỏi**

[ticket_catalog.c dòng 204](../src/server/ticket_catalog.c#L204) — kiểm tra tham số cinema_id; [dòng 218](../src/server/ticket_catalog.c#L218) bỏ qua phòng thuộc rạp khác.

**Code thực tế lọc theater theo cinema_id**

[src/server/ticket_catalog.c, dòng 202](../src/server/ticket_catalog.c#L202)

```c
TicketResult ticket_theaters(TicketSession *session, struct json_object *data)
{
    int after = page_cursor(data);
    struct json_object *cinema_value;
    int has_cinema = json_object_object_get_ex(data, "cinema_id", &cinema_value);
    int cinema_id = has_cinema ? ticket_id(cinema_value) : 0;
    if (after < 0 || (has_cinema && !cinema_id))
        return ticket_invalid("Expected positive cinema_id and/or after_id.");

    TicketStore *store = session->store;
    if (has_cinema && !ticket_find(store, "cinemas", cinema_id))
        return ticket_error("NOT_FOUND", "Cinema not found.");
    Page page = {.items = json_object_new_array()};
    struct json_object *theaters = ticket_rows(store, "theaters");
    for (size_t i = 0; i < json_object_array_length(theaters); i++) {
        struct json_object *theater = json_object_array_get_idx(theaters, i);
        if (ticket_number(theater, "id") <= after ||
            (has_cinema && ticket_number(theater, "cinema_id") != cinema_id))
            continue;
```

Khi data có cinema_id, has_cinema là true. Server kiểm tra ID dương, tra rạp tồn tại rồi chỉ giữ các phòng có cinema_id trùng. Có after_id thì áp dụng đồng thời điều kiện phân trang.

### Bước 10 — Xem lịch sử vé của tôi

**Nói trước khi gõ**

> Vừa rồi em đã đặt ba ghế, em kiểm tra lại lượt đặt của tài khoản đang đăng nhập.

**Lệnh gõ**

```text
bookings
```

**Message gửi trên socket**

```json
{"id":19,"action":"LIST_BOOKINGS","data":{}}
```

**Log trên server**

```text
[T] RECV fd=4 id=19 action=LIST_BOOKINGS user_id=7 data={}
[T] SEND fd=4 id=19 action=LIST_BOOKINGS status=OK code=- response={"id":19,"status":"OK","data":{"bookings":[{"id":2,"showing_id":3,"title":"Avatar","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30","created_at":"2026-12-21 15:26:09","seats":["A1","A2","A3"],"status":"CONFIRMED"}]}}
```

**Nói khi log xuất hiện**

> LIST_BOOKINGS có data rỗng vì server lấy user_id=7 từ session. Response chứa booking ID 2, suất 3, phim Avatar, ghế A1–A3 và status CONFIRMED. Booking ID 1 của user khác không xuất hiện.

**Mở code khi được hỏi**

[ticket_catalog.c dòng 249](../src/server/ticket_catalog.c#L249) — duyệt bookings.json và lọc theo session.user_id; dòng 266 ghép thông tin phim, phòng, giờ, ghế và trạng thái.

**Code thực tế lọc và ghép thông tin booking của mình**

[src/server/ticket_catalog.c, dòng 240](../src/server/ticket_catalog.c#L240)

```c
TicketResult ticket_bookings(TicketSession *session, struct json_object *data)
{
    int after = page_cursor(data);
    if (after < 0)
        return ticket_invalid("Expected a positive after_id.");

    TicketStore *store = session->store;
    Page page = {.items = json_object_new_array()};
    struct json_object *bookings = ticket_rows(store, "bookings");
    for (size_t i = 0; i < json_object_array_length(bookings); i++) {
        struct json_object *booking = json_object_array_get_idx(bookings, i);
        if (ticket_number(booking, "id") <= after ||
            ticket_number(booking, "user_id") != session->user_id)
            continue;

        bool cancelled = ticket_booking_cancelled(booking);
        struct json_object *showing = ticket_find(store, "showings", ticket_number(booking, "showing_id"));
        struct json_object *movie = ticket_find(store, "movies", ticket_number(showing, "movie_id"));
        struct json_object *schedule = cancelled ? booking : showing;
        struct json_object *theater = ticket_find(store, "theaters", ticket_number(schedule, "theater_id"));
        struct json_object *cinema = ticket_find(store, "cinemas", ticket_number(theater, "cinema_id"));
        if (!showing || !movie || !theater || !cinema) {
            json_object_put(page.items);
            return ticket_store_error();
        }

        struct json_object *row = json_object_new_object();
        copy_field(row, "id", booking, "id");
        copy_field(row, "showing_id", booking, "showing_id");
        copy_field(row, "title", movie, "title");
        copy_field(row, "cinema", cinema, "name");
        copy_field(row, "theater", theater, "name");
        copy_field(row, "location", cinema, "location");
        copy_field(row, "starts_at", schedule, "starts_at");
        copy_field(row, "created_at", booking, "created_at");
        copy_field(row, "seats", booking, "seats");
        ticket_put_text(row, "status", cancelled ? "CANCELLED" : "CONFIRMED");
        if (!page_add(&page, row))
            break;
    }
    return page_result(page, "bookings");
}
```

Vòng lặp dùng ticket_number(booking,"user_id") != session->user_id để bỏ qua booking của tài khoản khác. Từ showing_id tra suất, phim, phòng, rạp, sau đó copy các trường cần hiển thị. Dòng 258 chọn booking snapshot cho lượt đã hủy và showing hiện tại cho lượt còn xác nhận; dòng 276 đưa status vào response.

### Bước 11.1 — Thử đặt một ghế trống và một ghế đã đặt

**Nói trước khi gõ**

> Em cố tình đặt ghế A4 đang trống cùng A2 đã được đặt để chứng minh kiểm tra ngoại lệ.

**Lệnh gõ**

```text
book 3 A4 A2
```

**Message gửi trên socket**

```json
{"id":20,"action":"BOOK_TICKETS","data":{"showing_id":3,"seats":["A4","A2"],"expected_showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Log trên server**

```text
[T] RECV fd=4 id=20 action=BOOK_TICKETS user_id=7 data={"showing_id":3,"seats":["A4","A2"],"expected_showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}
[T] SEND fd=4 id=20 action=BOOK_TICKETS status=ERROR code=SEAT_UNAVAILABLE response={"id":20,"status":"ERROR","error":{"code":"SEAT_UNAVAILABLE","message":"Seat A2 is already booked."}}
```

**Nói khi log xuất hiện**

> Server nhận hai mã ghế, A2 đã có booking còn hiệu lực. SEND có status ERROR, code SEAT_UNAVAILABLE và message Seat A2 is already booked. Yêu cầu mới thất bại toàn bộ. UI hiện đúng mã lỗi và thông báo đó.

**Mở code khi được hỏi**

[ticket_booking.c dòng 97](../src/server/ticket_booking.c#L97) — `check_seats()` tìm ghế trùng; [dòng 161](../src/server/ticket_booking.c#L161) trả lỗi trước bước tạo booking ở dòng 172.

**Code trực tiếp phát hiện ghế A2 bị chiếm**

[src/server/ticket_booking.c, dòng 97](../src/server/ticket_booking.c#L97)

```c
    for (size_t i = 0; i < count; i++) {
        for (size_t j = 0; j < json_object_array_length(booked); j++) {
            if (!strcmp(seats[i], ticket_text(json_object_array_get_idx(booked, j)))) {
                char message[64];
                snprintf(message, sizeof(message), "Seat %s is already booked.", seats[i]);
                json_object_put(booked);
                return ticket_error("SEAT_UNAVAILABLE", message);
            }
```

Server duyệt từng ghế yêu cầu và đối chiếu với danh sách booked. Khi gặp A2, tạo message Seat A2 is already booked. và trả code SEAT_UNAVAILABLE.

**Code trực tiếp bảo đảm A4 không bị đặt nhầm**

[src/server/ticket_booking.c, dòng 161](../src/server/ticket_booking.c#L161)

```c
    TicketResult availability = check_seats(store, showing_id, seats, count);
    if (availability.code)
        return availability;
```

Nếu check_seats trả lỗi, ticket_book thoát ngay bằng return availability. Đoạn tạo booking ở dòng 172 chưa chạy, vì thế A4 vẫn trống.

### Bước 11.2 — Chứng minh ghế A4 vẫn trống

**Nói trước khi gõ**

> Em xem lại sơ đồ để kiểm tra yêu cầu thất bại có chiếm nhầm A4 hay không.

**Lệnh gõ**

```text
seats 3
```

**Message gửi trên socket**

```json
{"id":21,"action":"GET_SEATS","data":{"showing_id":3}}
```

**Log trên server**

```text
[T] RECV fd=4 id=21 action=GET_SEATS user_id=7 data={"showing_id":3}
[T] SEND fd=4 id=21 action=GET_SEATS status=OK code=- response={"id":21,"status":"OK","data":{"layout":"4x8","booked":["A1","A2","A3"],"showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Nói khi log xuất hiện**

> Response booked vẫn chỉ có A1, A2, A3. A4 không xuất hiện trong mảng, nghĩa là lượt đặt lỗi không làm thay đổi dữ liệu.

**Mở code khi được hỏi**

[ticket_booking.c dòng 73](../src/server/ticket_booking.c#L73) lấy các ghế đã đặt thực tế từ store; [ticket_cli.c dòng 417](../src/client/ticket_cli.c#L417) dựng lại sơ đồ.

**Code đọc trạng thái ghế thật từ dữ liệu đã lưu**

[src/server/ticket_booking.c, dòng 29](../src/server/ticket_booking.c#L29)

```c
    for (size_t i = 0; i < count; i++) {
        struct json_object *booking = json_object_array_get_idx(bookings, i);
        if (ticket_number(booking, "showing_id") != showing_id || ticket_booking_cancelled(booking))
            continue;
        struct json_object *seats = ticket_field(booking, "seats");
        if (!json_object_is_type(seats, json_type_array)) {
            json_object_put(booked);
            return NULL;
        }
        for (size_t j = 0; j < json_object_array_length(seats); j++) {
            struct json_object *seat = json_object_array_get_idx(seats, j);
            if (!seat_column(ticket_text(seat))) {
                json_object_put(booked);
                return NULL;
            }
            json_object_array_add(booked, json_object_get(seat));
        }
    }
```

booked_for chỉ tạo danh sách từ những booking đã lưu còn hiệu lực. Yêu cầu lỗi ở bước trước không thêm booking, nên mảng booked vẫn là A1, A2, A3.

### Bước 12.1 — Thử hủy vé của người khác

**Nói trước khi gõ**

> Em thử hủy booking số 1 đang thuộc một tài khoản khác để kiểm tra quyền sở hữu.

**Lệnh gõ**

```text
cancel-booking 1
```

**Message gửi trên socket**

```json
{"id":22,"action":"CANCEL_BOOKING","data":{"booking_id":1}}
```

**Log trên server**

```text
[T] RECV fd=4 id=22 action=CANCEL_BOOKING user_id=7 data={"booking_id":1}
[T] SEND fd=4 id=22 action=CANCEL_BOOKING status=ERROR code=NOT_FOUND response={"id":22,"status":"ERROR","error":{"code":"NOT_FOUND","message":"Booking not found."}}
```

**Nói khi log xuất hiện**

> Request chỉ chứa booking_id=1. Server đối chiếu owner của lượt đặt với user_id=7, thấy không thuộc phiên hiện tại nên trả NOT_FOUND. Thông báo trên client là NOT_FOUND: Booking not found.

**Mở code khi được hỏi**

[ticket_booking.c dòng 189](../src/server/ticket_booking.c#L189) — tìm booking và so sánh user_id với session.user_id trước khi sửa.

**Code trực tiếp chặn hủy booking không thuộc tài khoản**

[src/server/ticket_booking.c, dòng 188](../src/server/ticket_booking.c#L188)

```c
    TicketStore *store = session->store;
    struct json_object *booking = ticket_find(store, "bookings", booking_id);
    if (!booking || ticket_number(booking, "user_id") != session->user_id)
        return ticket_error("NOT_FOUND", "Booking not found.");
    if (ticket_booking_cancelled(booking))
        return ticket_created("booking_id", booking_id);
```

ticket_find tìm theo booking_id. Điều kiện OR trả NOT_FOUND nếu không tìm thấy hoặc user_id của booking khác session.user_id. Kiểm tra này nằm trước phần cập nhật status, vì vậy Buyer không thể hủy lượt của người khác.

### Bước 12.2 — Hủy lượt đặt của mình

**Nói trước khi gõ**

> Tiếp theo em hủy chính booking 2 vừa tạo để mở lại các ghế của lượt này.

**Lệnh gõ**

```text
cancel-booking 2
```

**Message gửi trên socket**

```json
{"id":23,"action":"CANCEL_BOOKING","data":{"booking_id":2}}
```

**Log trên server**

```text
[T] RECV fd=4 id=23 action=CANCEL_BOOKING user_id=7 data={"booking_id":2}
[T] SEND fd=4 id=23 action=CANCEL_BOOKING status=OK code=- response={"id":23,"status":"OK","data":{"booking_id":2}}
```

**Nói khi log xuất hiện**

> Server trả OK với booking_id=2. Lượt đặt chuyển thành CANCELLED, giữ ID và thông tin lịch sử. Các ghế của lượt đã hủy được bỏ qua khi kiểm tra tình trạng ghế.

**Mở code khi được hỏi**

[ticket_booking.c dòng 199](../src/server/ticket_booking.c#L199) — lưu snapshot lịch, đặt status CANCELLED, đánh dấu cần lưu bookings.json; [ticket_store.c dòng 407](../src/server/ticket_store.c#L407) ghi dữ liệu trước response.

**Code trực tiếp chuyển booking sang CANCELLED**

[src/server/ticket_booking.c, dòng 195](../src/server/ticket_booking.c#L195)

```c
    struct json_object *showing = ticket_find(store, "showings", ticket_number(booking, "showing_id"));
    if (!showing)
        return ticket_store_error();

    /* Keep the canceled booking's original room and time even if the showing is edited later. */
    ticket_put_number(booking, "theater_id", ticket_number(showing, "theater_id"));
    ticket_put_text(booking, "starts_at", ticket_string(showing, "starts_at"));
    ticket_put_text(booking, "status", "CANCELLED");
    store->dirty_collection = "bookings";
    return ticket_created("booking_id", booking_id);
}
```

Nếu showing tồn tại, lưu theater_id và starts_at vào booking để bảo toàn lịch sử, đặt status CANCELLED và dirty_collection bookings. Chỉ file bookings.json được cập nhật lúc ticket_store_finish; bản ghi và ID vẫn còn.

### Bước 12.3 — Xem trạng thái lịch sử sau khi hủy

**Nói trước khi gõ**

> Em mở lịch sử lần nữa để kiểm tra trạng thái của lượt đặt sau khi hủy.

**Lệnh gõ**

```text
bookings
```

**Message gửi trên socket**

```json
{"id":24,"action":"LIST_BOOKINGS","data":{}}
```

**Log trên server**

```text
[T] RECV fd=4 id=24 action=LIST_BOOKINGS user_id=7 data={}
[T] SEND fd=4 id=24 action=LIST_BOOKINGS status=OK code=- response={"id":24,"status":"OK","data":{"bookings":[{"id":2,"showing_id":3,"title":"Avatar","cinema":"CGV2","theater":"Phong2","location":"HCM","starts_at":"2030-01-15 19:30","created_at":"2026-12-21 15:26:09","seats":["A1","A2","A3"],"status":"CANCELLED"}]}}
```

**Nói khi log xuất hiện**

> Mảng bookings vẫn chứa ID 2 và thông tin ba ghế ban đầu. Trạng thái đổi từ CONFIRMED sang CANCELLED. Đây là lịch sử của lượt đặt đã hủy.

**Mở code khi được hỏi**

[ticket_catalog.c dòng 255](../src/server/ticket_catalog.c#L255) — đọc trạng thái và lấy thông tin lịch đã lưu cho booking CANCELLED.

**Code chọn thông tin lịch ban đầu của booking CANCELLED**

[src/server/ticket_catalog.c, dòng 255](../src/server/ticket_catalog.c#L255)

```c
        bool cancelled = ticket_booking_cancelled(booking);
        struct json_object *showing = ticket_find(store, "showings", ticket_number(booking, "showing_id"));
        struct json_object *movie = ticket_find(store, "movies", ticket_number(showing, "movie_id"));
        struct json_object *schedule = cancelled ? booking : showing;
        struct json_object *theater = ticket_find(store, "theaters", ticket_number(schedule, "theater_id"));
        struct json_object *cinema = ticket_find(store, "cinemas", ticket_number(theater, "cinema_id"));
        if (!showing || !movie || !theater || !cinema) {
            json_object_put(page.items);
            return ticket_store_error();
        }
```

ticket_booking_cancelled đọc status; nếu true, schedule trỏ tới booking đã lưu snapshot. Các trường lịch sử được copy từ schedule; status CANCELLED được đưa vào row tại dòng 276.

### Bước 12.4 — Xác nhận các ghế được giải phóng

**Nói trước khi gõ**

> Em kiểm tra lại sơ đồ ghế của suất 3 sau khi hủy vé.

**Lệnh gõ**

```text
seats 3
```

**Message gửi trên socket**

```json
{"id":25,"action":"GET_SEATS","data":{"showing_id":3}}
```

**Log trên server**

```text
[T] RECV fd=4 id=25 action=GET_SEATS user_id=7 data={"showing_id":3}
[T] SEND fd=4 id=25 action=GET_SEATS status=OK code=- response={"id":25,"status":"OK","data":{"layout":"4x8","booked":[],"showing":{"theater_id":2,"starts_at":"2030-01-15 19:30"}}}
```

**Nói khi log xuất hiện**

> Response booked trở lại mảng rỗng. Ba ghế A1, A2, A3 hiển thị mã ghế và có thể được đặt lại.

**Mở code khi được hỏi**

[ticket_booking.c dòng 31](../src/server/ticket_booking.c#L31) — `booked_for()` bỏ qua booking đã CANCELLED.

**Code bỏ qua các lượt đã hủy khi lấy ghế đã đặt**

[src/server/ticket_booking.c, dòng 19](../src/server/ticket_booking.c#L19)

```c
bool ticket_booking_cancelled(struct json_object *booking)
{
    return !strcmp(ticket_string(booking, "status"), "CANCELLED");
}

static struct json_object *booked_for(TicketStore *store, int showing_id)
{
    struct json_object *booked = json_object_new_array();
    struct json_object *bookings = ticket_rows(store, "bookings");
    size_t count = json_object_array_length(bookings);
    for (size_t i = 0; i < count; i++) {
        struct json_object *booking = json_object_array_get_idx(bookings, i);
        if (ticket_number(booking, "showing_id") != showing_id || ticket_booking_cancelled(booking))
            continue;
```

ticket_booking_cancelled xác định status bằng strcmp. booked_for tiếp tục vòng lặp nếu booking thuộc suất khác hoặc đã hủy, nên các ghế của booking CANCELLED có thể được chọn lại trong lần đặt sau.

### Bước 13.1 — Đăng xuất

**Nói trước khi gõ**

> Em kết thúc phiên đăng nhập trong client.

**Lệnh gõ**

```text
logout
```

**Message gửi trên socket**

```json
{"id":26,"action":"LOGOUT","data":{}}
```

**Log trên server**

```text
[T] RECV fd=4 id=26 action=LOGOUT user_id=7 data={}
[T] SEND fd=4 id=26 action=LOGOUT status=OK code=- response={"id":26,"status":"OK","data":{}}
```

**Nói khi log xuất hiện**

> LOGOUT trả OK và data rỗng. Client chuyển về Guest, socket vẫn được duy trì.

**Mở code khi được hỏi**

[ticket_auth.c dòng 127](../src/server/ticket_auth.c#L127) đặt session.user_id bằng 0; [ticket_cli.c dòng 613](../src/client/ticket_cli.c#L613) cập nhật menu Guest.

**Code trả session server về Guest**

[src/server/ticket_auth.c, dòng 127](../src/server/ticket_auth.c#L127)

```c
TicketResult ticket_logout(TicketSession *session, struct json_object *data)
{
    (void)data;
    session->user_id = 0;
    return ticket_ok(NULL);
}
```

Logout xảy ra ở tầng nghiệp vụ, user_id bằng 0 và trả OK với data rỗng. Client vẫn giữ socket và dựng menu Guest như phần LOGIN/LOGOUT đã giải thích.

### Bước 13.2 — Đóng client

**Nói trước khi gõ**

> Cuối cùng em thoát chương trình client để giải phóng kết nối TCP.

**Lệnh gõ**

```text
exit
```

**Log trên server**

```text
[T] DISCONNECT fd=4
```

**Nói khi log xuất hiện**

> `exit` xử lý cục bộ, không tạo thêm JSON nghiệp vụ. Client đóng socket. Server phát hiện kết nối kết thúc, ghi DISCONNECT với fd=4 và kết thúc worker.

**Mở code khi được hỏi**

[ticket_cli.c dòng 671](../src/client/ticket_cli.c#L671) thoát vòng lặp; [client/main.c dòng 73](../src/client/main.c#L73) đóng socket; [server/main.c dòng 39](../src/server/main.c#L39) ghi DISCONNECT.

**Code lệnh exit được xử lý tại client**

[src/client/ticket_cli.c, dòng 671](../src/client/ticket_cli.c#L671)

```c
        if (!strcasecmp(words[0], "exit") || !strcasecmp(words[0], "quit"))
            break;
        if (!strcasecmp(words[0], "clear")) {
            refresh_screen(session);
            continue;
```

Vòng lặp break khi words[0] là exit hoặc quit. Không đến phần tạo JSON và gọi exchange.

**Code đóng socket phía client**

[src/client/main.c, dòng 72](../src/client/main.c#L72)

```c
    int status = client_main_loop(sockfd);
    close(sockfd);
    if (status != 0)
        return EXIT_FAILURE;

    printf("\nConnection closed. Goodbye!\n");

    return EXIT_SUCCESS;
```

Sau khi client_main_loop kết thúc, main gọi close(sockfd). Nếu không có lỗi, in Connection closed. Goodbye! và trả EXIT_SUCCESS.

**Code server ghi DISCONNECT**

[src/server/main.c, dòng 39](../src/server/main.c#L39)

```c
    char message[64];
    snprintf(message, sizeof(message), "DISCONNECT fd=%d", fd);
    log_activity(message);
    close(fd);
    atomic_fetch_sub(&active_clients, 1);
    return NULL;
```

Khi vòng đọc message kết thúc, worker tạo log DISCONNECT chứa fd, đóng fd, giảm active_clients và trả về.

### Các lệnh bổ sung về phân trang và UI

| Lệnh                               | Kết quả hoặc ý nghĩa                                         |
| ----------------------------------- | ----------------------------------------------------------------- |
| `cinemas after_id=3`              | Rạp #4, #5, #6.                                                  |
| `theaters after_id=3`             | Phòng #4, #5, #6.                                                |
| `theaters cinema_id=2 after_id=2` | Danh sách rỗng.                                                 |
| `bookings after_id=1`             | Các lượt đặt của tài khoản hiện tại có ID lớn hơn 1. |
| `help`                            | Hiển thị cú pháp toàn bộ lệnh theo vai trò.               |
| `clear`                           | Làm mới màn hình và menu hiện tại.                         |
| `logout`                          | Trở về Guest trên cùng kết nối, gửi action LOGOUT.         |
| `exit` hoặc `quit`             | Kết thúc client, server ghi DISCONNECT.                         |

Phân trang được xử lý trong [ticket_catalog.c dòng 15](../src/server/ticket_catalog.c#L15), chứa tối đa 30 dòng trên một trang và giới hạn kích thước message. Các lệnh `help`, `clear`, `exit`, `quit` được xử lý tại client.

## 6. Kịch bản kiểm tra đầu vào sai và ngoại lệ

Các bảng này dùng khi giáo viên muốn thử ngoài kịch bản chính. Phần ghi chú chỉ rõ điều kiện để kết quả có thể lặp lại.

### 6.1. Tài khoản và session

Thử từ menu Guest. Nếu đang đăng nhập, chạy `logout` trước.

| ID      | Lệnh                                                             | Kết quả mong đợi                                               | Vị trí code và nguyên nhân                                                                                                                                                                               |
| ------- | ----------------------------------------------------------------- | ------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| AUTH-01 | `cinemas`                                                       | `NOT_LOGGED_IN` vì chưa đăng nhập.                          | [authorize():68](../src/server/request_handler.c#L68) phát hiện `session->user_id == 0` và action không cho Guest. In `NOT_LOGGED_IN: Log in to use this action.`                                      |
| AUTH-02 | `register ab Buyer1234`                                         | `INVALID_REQUEST`, username quá ngắn.                          | [valid_username():7](../src/server/ticket_auth.c#L7) kiểm tra độ dài 3–20. [insert_user():74](../src/server/ticket_auth.c#L74) trả INVALID_REQUEST trước khi thêm user.                                |
| AUTH-03 | `register bad-name Buyer1234`                                   | `INVALID_REQUEST`, username chứa ký tự ngoài tập cho phép. | [valid_username():11](../src/server/ticket_auth.c#L11) dùng `strspn()` để kiểm tra từng ký tự thuộc tập chữ, số, gạch dưới. Dấu `-` không thuộc tập đó.                                |
| AUTH-04 | `register final_bad 123`                                        | `INVALID_REQUEST`, mật khẩu quá ngắn.                        | [valid_password():14](../src/server/ticket_auth.c#L14) gọi `ticket_valid_text(password, 6, 32)`. Mật khẩu `123` chỉ có ba ký tự nên bị từ chối.                                                 |
| AUTH-05 | `register final_bad "123 456"`                                  | `INVALID_REQUEST`, mật khẩu có khoảng trắng.                | [valid_password():26](../src/server/ticket_auth.c#L26) dùng `iswspace()` và một số mã khoảng trắng Unicode. Chuỗi có dấu cách bị từ chối.                                                      |
| AUTH-06 | `register buyer_demo21 Buyer1234`                               | `USERNAME_TAKEN` nếu đã đăng ký ở BUYER-01.               | [insert_user():76](../src/server/ticket_auth.c#L76) gọi `find_username()`, thấy bản ghi đã tồn tại nên trả `USERNAME_TAKEN: That username already exists.`                                        |
| AUTH-07 | `login buyer_demo21 Wrong123`                                   | `INVALID_CREDENTIALS`.                                           | [ticket_login():120](../src/server/ticket_auth.c#L120) dùng `strcmp()` so sánh mật khẩu nhập với trường `password` đã lưu. In `INVALID_CREDENTIALS: Invalid username or password.`            |
| AUTH-08 | `login nobody_test Buyer1234`                                   | `INVALID_CREDENTIALS`, tài khoản chưa tồn tại.              | [ticket_login():114](../src/server/ticket_auth.c#L114) tra username và nhận NULL. Trả cùng mã lỗi với sai mật khẩu.                                                                                   |
| AUTH-09 | `login buyer_demo21 Buyer1234`                                  | `OK`, chuyển sang Buyer.                                        | [ticket_login():123](../src/server/ticket_auth.c#L123) gán user ID vào session. [exchange():609](../src/client/ticket_cli.c#L609) cập nhật vai trò và dựng menu Buyer từ response.                      |
| AUTH-10 | `login buyer_demo21 Buyer1234` lần nữa khi đang đăng nhập | `PERMISSION_DENIED`, LOGIN dành cho Guest.                      | [actions[]:23](../src/server/request_handler.c#L23) chỉ cấp LOGIN cho Guest. [authorize():80](../src/server/request_handler.c#L80) so sánh quyền thực tế với bitmask của action.                        |
| AUTH-11 | `add-movie "Test" "Action" 120 "Test"` khi là Buyer            | `PERMISSION_DENIED`.                                             | [actions[]:34](../src/server/request_handler.c#L34) quy định ADD_MOVIE dành cho Manager. [authorize():80](../src/server/request_handler.c#L80) trả `PERMISSION_DENIED: Your role cannot use this action.` |
| AUTH-12 | `create-user another_user ADMIN Buyer1234` khi là Buyer        | `PERMISSION_DENIED`.                                             | [actions[]:37](../src/server/request_handler.c#L37) quy định CREATE_USER dành cho Admin. Handler từ chối trước khi gọi hàm nghiệp vụ.                                                               |

Username dài 3–20 ký tự, gồm chữ cái ASCII, chữ số và dấu gạch dưới. Mật khẩu dài 6–32 ký tự, không chứa khoảng trắng hoặc ký tự điều khiển. Khi tự đăng ký, role được server gán là `BUYER`.

### 6.2. Tìm kiếm, lọc và danh sách

Tiếp tục trong phiên Buyer.

| ID      | Lệnh                                           | Kết quả mong đợi                                                                | Vị trí code và nguyên nhân                                                                                                                                                                                                                         |
| ------- | ----------------------------------------------- | ----------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| FIND-01 | `search "avatar"`                             | Tìm thấy Avatar, so khớp không phân biệt hoa thường.                        | [ticket_search():65](../src/server/ticket_catalog.c#L65) gọi [ticket_case_match():108](../src/server/ticket_store.c#L108) để chuyển các ký tự về chữ thường trước khi so khớp.                                                              |
| FIND-02 | `search "Ava"`                                | Tìm thấy Avatar, so khớp chuỗi con.                                             | [ticket_search():65](../src/server/ticket_catalog.c#L65) truyền `exact=false`. [ticket_case_match():113](../src/server/ticket_store.c#L113) dùng `wcsstr()` tìm chuỗi con.                                                                        |
| FIND-03 | `search "khong ton tai"`                      | `No movies found.` với status `OK`.                                            | [ticket_search():63](../src/server/ticket_catalog.c#L63) bỏ qua các tên không khớp. [ticket_search():76](../src/server/ticket_catalog.c#L76) trả mảng rỗng với OK. [show_list():468](../src/client/ticket_cli.c#L468) in `No movies found.`     |
| FIND-04 | `search ""`                                   | `INVALID_REQUEST`.                                                                | [ticket_search():58](../src/server/ticket_catalog.c#L58) yêu cầu độ dài tiêu đề 1–100. In `INVALID_REQUEST: Expected a title of 1–100 characters and an optional positive after_id.`                                                         |
| FIND-05 | `search "Avatar" after_id=2`                  | Danh sách rỗng vì Avatar có ID 2.                                               | [ticket_search():65](../src/server/ticket_catalog.c#L65) bỏ qua bản ghi có `id <= after`. Avatar có ID 2 nên trang sau rỗng.                                                                                                                     |
| FIND-06 | `browse`                                      | Tất cả sáu suất chiếu.                                                         | [optional_filter():79](../src/server/ticket_catalog.c#L79) cho phép trường tùy chọn bị bỏ qua; [showing_page():127](../src/server/ticket_catalog.c#L127) chỉ kiểm tra điều kiện đã nhập.                                                   |
| FIND-07 | `browse genre="HANH DONG"`                    | Kết quả tương đương `genre="hanh dong"`.                                   | [showing_page():127](../src/server/ticket_catalog.c#L127) dùng `ticket_case_match(..., true)` đối với genre. [ticket_case_match():108](../src/server/ticket_store.c#L108) chuẩn hóa hoa/thường.                                                 |
| FIND-08 | `browse genre="hanh dong" location="HCM"`     | `No showings found.` vì điều kiện hợp lệ nhưng không có suất phù hợp. | [ticket_browse():163](../src/server/ticket_catalog.c#L163) xác nhận genre và location đều tồn tại. [showing_page():127](../src/server/ticket_catalog.c#L127) bỏ qua suất không thỏa mọi điều kiện; mảng kết quả rỗng có status OK.    |
| FIND-09 | `browse genre="abc"`                          | `INVALID_FILTER`, thể loại chưa có trong danh mục.                           | [known_filter():89](../src/server/ticket_catalog.c#L89) duyệt các thể loại trong movies.json. [ticket_browse():163](../src/server/ticket_catalog.c#L163) trả `INVALID_FILTER: Unknown genre or cinema location.`                                   |
| FIND-10 | `browse location="Unknown"`                   | `INVALID_FILTER`, địa điểm chưa có trong danh mục.                         | [ticket_browse():164](../src/server/ticket_catalog.c#L164) tìm location trong cinemas.json, không có bản ghi phù hợp nên trả cùng mã lỗi.                                                                                                     |
| FIND-11 | `browse time=25:00`                           | `INVALID_FILTER`, giờ sai phạm vi.                                              | [ticket_valid_time():87](../src/server/ticket_store.c#L87) yêu cầu giờ nhỏ hơn 24 và phút nhỏ hơn 60. [ticket_browse():159](../src/server/ticket_catalog.c#L159) trả INVALID_FILTER.                                                            |
| FIND-12 | `browse time=9:30`                            | `INVALID_FILTER`, phải đúng định dạng HH:MM.                                | [ticket_valid_time():83](../src/server/ticket_store.c#L83) yêu cầu đúng năm ký tự và dấu hai chấm tại vị trí 2. `9:30` có bốn ký tự.                                                                                                  |
| FIND-13 | `browse date=2030-02-30`                      | `INVALID_FILTER`, ngày không tồn tại.                                         | [ticket_valid_date():67](../src/server/ticket_store.c#L67) kiểm tra tháng, số ngày và năm nhuận. Tháng 2 năm 2030 có 28 ngày nên ngày 30 bị loại.                                                                                         |
| FIND-14 | `browse date=2030-01-16`                      | Suất #5 và #6.                                                                    | [showing_page():129](../src/server/ticket_catalog.c#L129) so sánh 10 ký tự đầu của starts_at với ngày cần lọc.                                                                                                                                 |
| FIND-15 | `browse genre="hành động"`                 | `INVALID_FILTER` với dữ liệu hiện tại do thể loại lưu là `hanh dong`.  | [ticket_case_match():113](../src/server/ticket_store.c#L113) chỉ chuẩn hóa hoa/thường rồi so khớp `wcscmp()`. `hành động` và `hanh dong` khác dấu nên [ticket_browse():163](../src/server/ticket_catalog.c#L163) trả INVALID_FILTER. |
| FIND-16 | `browse genre="hanh dong" genre="vien tuong"` | `Usage: ...` tại client do lặp trường.                                        | [put_options():259](../src/client/ticket_cli.c#L259) kiểm tra `ticket_field(data,key)` để ngăn trùng tham số. [client_main_loop():692](../src/client/ticket_cli.c#L692) in Usage tại client.                                                     |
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
| BOOK-02 | `book 3 A4 A2`                            | `SEAT_UNAVAILABLE`, A4 vẫn trống.                  | [ticket_book():161](../src/server/ticket_booking.c#L161) kiểm tra toàn bộ danh sách trước bước [tạo booking:172](../src/server/ticket_booking.c#L172). In lỗi `SEAT_UNAVAILABLE: Seat A2 is already booked.`; A4 chưa được ghi.     |
| BOOK-03 | `seats 3`                                 | Chỉ A1, A2, A3 là `XX`; A4 còn trống.            | [booked_for():25](../src/server/ticket_booking.c#L25) chỉ thu thập ghế từ booking còn hiệu lực. [show_seat_map():417](../src/client/ticket_cli.c#L417) dựng lại sơ đồ nên A4 vẫn hiển thị trống.                                   |
| BOOK-04 | `book 3 B1 B1`                            | `INVALID_REQUEST`, lặp ghế.                        | [ticket_book():137](../src/server/ticket_booking.c#L137) so sánh ghế mới với những ghế trước đó của cùng lượt. In `INVALID_REQUEST: Select each seat only once.`                                                                   |
| BOOK-05 | `book 3 E1`                               | `INVALID_REQUEST`, phòng chỉ có bốn hàng A–D.  | [ticket_book():156](../src/server/ticket_booking.c#L156) kiểm tra `seats[i][0] - 'A' >= rows`. E nằm ngoài bốn hàng. In `INVALID_REQUEST: At least one seat is outside the theater layout.`                                               |
| BOOK-06 | `book 3 A99`                              | `INVALID_REQUEST`, phòng chỉ có tám cột.        | [ticket_book():157](../src/server/ticket_booking.c#L157) kiểm tra số cột 99 lớn hơn 8. In cùng thông báo ghế nằm ngoài sơ đồ.                                                                                                        |
| BOOK-07 | `book 3 A0`                               | `INVALID_REQUEST`, mã ghế sai.                     | [seat_column():7](../src/server/ticket_booking.c#L7) yêu cầu chữ số đầu từ 1 đến 9. [ticket_book():135](../src/server/ticket_booking.c#L135) trả `INVALID_REQUEST: Seat labels must start with a row letter followed by a seat number.` |
| BOOK-08 | `book 3 AA`                               | `INVALID_REQUEST`, mã ghế sai.                     | [seat_column():7](../src/server/ticket_booking.c#L7) kiểm tra ký tự thứ hai phải là số. `AA` sai mã ghế và trả INVALID_REQUEST.                                                                                                       |
| BOOK-09 | `book 999 A1`                             | `NOT_FOUND`, suất không tồn tại.                 | [ticket_book():144](../src/server/ticket_booking.c#L144) tra showing ID 999 và không tìm thấy. In `NOT_FOUND: Showing not found.`                                                                                                            |
| BOOK-10 | `seats 999`                               | `NOT_FOUND`.                                         | [ticket_get_seats():63](../src/server/ticket_booking.c#L63) kiểm tra sự tồn tại của suất. In `NOT_FOUND: Showing not found.`                                                                                                               |
| BOOK-11 | `book 0 A1`                               | `Usage: ...` tại client, ID không hợp lệ.        | [put_id():247](../src/client/ticket_cli.c#L247) từ chối ID bằng 0. Client in Usage, chưa gọi `exchange()`.                                                                                                                                  |
| BOOK-12 | `book 3`                                  | `Usage: ...` tại client, thiếu ghế.               | [put_seats():322](../src/client/ticket_cli.c#L322) yêu cầu ít nhất hai tham số (showing ID và một ghế). Thiếu ghế nên client in Usage.                                                                                                  |
| BOOK-13 | `book 3 A1 A2 A3 A4 A5 A6 A7 A8 B1 B2 B3` | `Usage: ...` tại client, vượt giới hạn 10 ghế. | [put_seats():322](../src/client/ticket_cli.c#L322) giới hạn 10 ghế. Server còn kiểm tra riêng tại [ticket_book():128](../src/server/ticket_booking.c#L128) nếu nhận request JSON trực tiếp.                                              |
| BOOK-14 | `book 2 B5`                               | Đặt một ghế của suất #2 nếu B5 còn trống.     | [ticket_book():172](../src/server/ticket_booking.c#L172) tạo một record chứa ghế B5 nếu kiểm tra hợp lệ. Mã booking được cấp qua `ticket_append()`.                                                                                 |

Ở BOOK-02, A4 đứng trước ghế A2 trong danh sách yêu cầu nhưng vẫn không bị chiếm. Đây là ca quan trọng để chứng minh tính toàn vẹn của lượt đặt nhiều ghế.

### 6.4. Lịch sử và hủy vé

| ID        | Lệnh hoặc thao tác                            | Kết quả mong đợi                                          | Vị trí code và nguyên nhân                                                                                                                                                                                                                          |
| --------- | ------------------------------------------------ | ------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| CANCEL-01 | `bookings` ở tài khoản mới chưa đặt vé | `No bookings found.`                                        | [ticket_bookings():249](../src/server/ticket_catalog.c#L249) bỏ qua booking có user_id khác session. Mảng rỗng dẫn đến [show_list():468](../src/client/ticket_cli.c#L468) in `No bookings found.`                                                |
| CANCEL-02 | `bookings` sau BUYER-01                        | Lượt đặt của tài khoản có trạng thái `CONFIRMED`. | [ticket_bookings():266](../src/server/ticket_catalog.c#L266) kết hợp dữ liệu booking với tên phim, phòng, giờ và ghế. UI hiển thị status `CONFIRMED`.                                                                                       |
| CANCEL-03 | `cancel-booking 1` từ `buyer_demo21`        | `NOT_FOUND`, lượt đặt thuộc tài khoản khác.         | [ticket_cancel_booking():189](../src/server/ticket_booking.c#L189) đối chiếu `booking.user_id` với `session.user_id`. In `NOT_FOUND: Booking not found.`                                                                                        |
| CANCEL-04 | `cancel-booking 999`                           | `NOT_FOUND`, lượt đặt không tồn tại.                 | [ticket_cancel_booking():189](../src/server/ticket_booking.c#L189) tra booking #999 và nhận NULL, trả cùng mã lỗi.                                                                                                                                  |
| CANCEL-05 | `cancel-booking 0`                             | `Usage: ...` tại client.                                   | [put_id():247](../src/client/ticket_cli.c#L247) từ chối booking ID bằng 0; client in Usage.                                                                                                                                                            |
| CANCEL-06 | Hủy booking của mình bằng ID thực tế       | `Booking #... cancelled.`                                   | [ticket_cancel_booking():199](../src/server/ticket_booking.c#L199) lưu snapshot lịch, đặt status `CANCELLED`, đánh dấu collection bookings cần ghi. [ticket_store_finish():407](../src/server/ticket_store.c#L407) ghi file trước response OK. |
| CANCEL-07 | `bookings` sau khi hủy                        | Trạng thái `CANCELLED`.                                   | [ticket_bookings():255](../src/server/ticket_catalog.c#L255) đọc trạng thái hủy, lấy thông tin phòng/giờ đã lưu và trả status CANCELLED.                                                                                                    |
| CANCEL-08 | `seats 3` sau khi hủy lượt ở suất #3      | Các ghế của lượt hủy được giải phóng.              | [booked_for():31](../src/server/ticket_booking.c#L31) bỏ qua booking đã hủy, nên các ghế đó còn trống nếu chưa được đặt lại.                                                                                                           |
| CANCEL-09 | Gửi lại lệnh hủy cùng booking ID            | Thành công, thao tác idempotent.                           | [ticket_cancel_booking():192](../src/server/ticket_booking.c#L192) gặp booking đã hủy thì trả OK và booking ID ngay, không thay đổi trạng thái lần nữa.                                                                                     |
| CANCEL-10 | Buyer khác đặt lại ghế vừa được hủy    | Thành công nếu ghế còn trống, tạo booking ID mới.     | [booked_for():31](../src/server/ticket_booking.c#L31) không tính lượt đã hủy vào danh sách ghế đã đặt. [ticket_append():194](../src/server/ticket_store.c#L194) cấp ID mới cho lượt đặt lại.                                          |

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
- [ticket_cli.c dòng 200](../src/client/ticket_cli.c#L200) — `find_command()` dùng `strcasecmp()` để tìm lệnh theo tên.
- [ticket_cli.c dòng 683](../src/client/ticket_cli.c#L683) — nếu không tìm thấy lệnh thì `puts("Unknown command. Type help for usage.")`, sau đó `continue` quay lại vòng nhập lệnh.
- [ticket_cli.c dòng 690](../src/client/ticket_cli.c#L690) — `fill_data()` thất bại thì client hiển thị `Usage`, giải phóng object data và tiếp tục nhập lệnh.
- [ticket_cli.c dòng 700](../src/client/ticket_cli.c#L700) — chỉ gọi `exchange()` sau khi tìm thấy lệnh và tham số hợp lệ ở phía client.

> Khi em nhập `book 3 A1 A2`, words[0] là book, words[1] là 3, words[2] và words[3] là danh sách ghế. Client ánh xạ book thành BOOK_TICKETS. Nếu words[0] là lệnh không có trong bảng, chương trình báo lỗi ngay và vòng lặp chưa đến đoạn gửi socket.

### 6.6. Ngoại lệ ở tầng giao thức và kết nối TCP

Các ca sau giúp trả lời khi thầy hỏi server có xử lý được request sai trực tiếp hay sự cố mạng hay không. Chúng được kiểm tra bằng các ca tích hợp trong `tests/ticket_booking_test.py`.

| Ca                                                                               | Kết quả                                                                         | Đoạn code cần mở và lý do                                                                                                                                                                                                                                                       |
| -------------------------------------------------------------------------------- | --------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| JSON hỏng, trường `id` thiếu hoặc sai kiểu, `data` không phải object | `INVALID_REQUEST`; `id: null` nếu không có ID hợp lệ.                    | [ticket_protocol.c dòng 62](../src/common/ticket_protocol.c#L62) kiểm tra JSON object UTF-8; [request_handler.c dòng 154](../src/server/request_handler.c#L154) kiểm tra envelope.                                                                                                  |
| JSON hợp lệ nhưng action lạ                                                  | `UNKNOWN_ACTION: Unknown action.`                                               | [request_handler.c dòng 44](../src/server/request_handler.c#L44) tra bảng action, dòng 156–157 trả lỗi khi không tìm thấy.                                                                                                                                                    |
| Dòng JSON dài hơn 4096 byte gồm LF                                           | `MESSAGE_TOO_LARGE`.                                                            | [ticket_protocol.c dòng 33](../src/common/ticket_protocol.c#L33) phát hiện vượt bộ đệm, tiếp tục đọc đến LF; [main.c dòng 32](../src/server/main.c#L32) chọn `ticket_reject_large_request()` tại [request_handler.c dòng 175](../src/server/request_handler.c#L175). |
| JSON bị TCP chia ra nhiều lần recv                                            | Server đợi đủ dòng rồi xử lý đúng một request.                         | [ticket_protocol.c dòng 16](../src/common/ticket_protocol.c#L16) nạp byte vào `pending`, dòng 29 tìm LF, giữ offset và length để tiếp tục đọc.                                                                                                                          |
| Hai JSON cùng đến trong một lần recv                                        | Hai response có đúng ID và thứ tự.                                          | `ticket_read_line()` giữ phần byte dư sau LF. Vòng `client_worker()` tại [main.c dòng 30](../src/server/main.c#L30) đọc message tiếp theo.                                                                                                                                |
| Client gửi một phần message rồi đóng kết nối                             | Worker kết thúc, log DISCONNECT.                                                | [ticket_protocol.c dòng 22](../src/common/ticket_protocol.c#L22) nhận `recv() == 0`; [main.c dòng 39](../src/server/main.c#L39) ghi log và đóng socket.                                                                                                                         |
| Server không đọc được hoặc không ghi được dữ liệu                   | `INTERNAL_ERROR`.                                                               | [ticket_store.c dòng 400](../src/server/ticket_store.c#L400) kiểm tra `load_store()`; dòng 417–419 đổi kết quả sang lỗi nếu ghi thất bại.                                                                                                                                |
| Client gửi yêu cầu đặt ghế rồi mất kết nối trước response            | Lượt đặt có thể đã lưu; khi kết nối lại dùng `bookings` kiểm tra. | [request_handler.c dòng 167](../src/server/request_handler.c#L167) hoàn tất lưu trữ trước `send_result()` dòng 172.                                                                                                                                                          |
| Client nhận response sai ID, status hoặc schema                                | `Invalid reply from the server.` và kết thúc CLI với mã lỗi.              | [ticket_cli.c dòng 600](../src/client/ticket_cli.c#L600) kiểm tra response; [ticket_cli.c dòng 712](../src/client/ticket_cli.c#L712) dừng vòng lặp nếu exchange thất bại.                                                                                                      |
| Kết nối đến port chưa có server                                            | `Connection failed`, tiến trình client thoát lỗi.                           | [client/main.c dòng 60](../src/client/main.c#L60) kiểm tra kết quả `connect()`.                                                                                                                                                                                                  |

Nếu cần thử trực tiếp một message lỗi mà CLI thông thường không tạo được, mở terminal riêng trong khi server đang chạy và nhập `nc 127.0.0.1 123`. Gửi từng dòng rồi nhấn Enter.

```json
{"id":1,"action":"UNKNOWN_TEST","data":{}}
{"id":2,"action":"LIST_CINEMAS","data":{}}
{"id":3,"action":"LOGIN","data":"wrong-type"}
```

Các response lần lượt có code `UNKNOWN_ACTION`, `NOT_LOGGED_IN` và `INVALID_REQUEST`. Sau khi kiểm tra, nhấn Ctrl+C để đóng kết nối thử.

### 6.7. Câu trả lời khi thầy hỏi về mã lỗi

> Em chia kiểm tra thành hai bước. Client kiểm tra cú pháp câu lệnh trước khi gửi. Server kiểm tra JSON, quyền, dữ liệu đầu vào và tính hợp lệ nghiệp vụ. Lỗi được tạo bởi `ticket_error()` hoặc `ticket_invalid()`, sau đó `send_result()` đóng gói mã lỗi và nội dung lỗi vào response JSON. CLI nhận response và hiển thị mã lỗi kèm thông điệp.

Mở [ticket_store.c dòng 22](../src/server/ticket_store.c#L22) (hàm tạo error), [request_handler.c dòng 85](../src/server/request_handler.c#L85) (tạo JSON response có status ERROR) và [ticket_cli.c dòng 630](../src/client/ticket_cli.c#L630) (in `CODE: Message`). Đây là điểm nối giữa lỗi nghiệp vụ trong từng module và thông báo người dùng nhìn thấy.

## 7. Test đồng thời giữa nhiều Buyer

### RACE-01 — Hai người tranh cùng ghế

Mở hai client. Client A đăng nhập `buyer_demo21`. Client B đăng ký `buyer_demo22` hoặc đăng nhập Buyer khác.

```text
register buyer_demo22 Buyer1234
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

Mở [ticket_store.c dòng 382](../src/server/ticket_store.c#L382) và chỉ `pthread_mutex_lock(&store_mutex)`. Sau đó mở [request_handler.c dòng 159](../src/server/request_handler.c#L159), lần theo `ticket_store_open()` → `authorize()` → `action->handle()` → `ticket_store_finish()`. Cuối cùng mở [ticket_store.c dòng 407](../src/server/ticket_store.c#L407), chỉ bước ghi và `close_store()`.

```c
pthread_mutex_lock(&store_mutex);
```

Một worker giữ mutex trong toàn bộ giao dịch. Worker khác phải chờ và chỉ đọc dữ liệu sau khi lượt trước hoàn tất. Nếu thầy hỏi có khóa riêng khi ghi log không, mở [utils.c dòng 11](../src/common/utils.c#L11), đây là mutex khác dùng để bảo vệ các dòng log.

### RACE-02 — Hai người đặt hai ghế khác nhau

Trên cùng suất #4, chọn hai ghế còn trống.

| Client A      | Client B      |
| ------------- | ------------- |
| `book 4 C1` | `book 4 C2` |

Cả hai được xác nhận. Mutex tuần tự hóa các giao dịch, mỗi người vẫn đặt được ghế khác nhau.

### RACE-03 — Manager đổi lịch sau khi Buyer mở sơ đồ

Sử dụng suất #5 (Inside Out) khi chưa có booking `CONFIRMED`.

1. Buyer chạy `seats 5`, ghi nhận giờ 2030-01-16 16:00.
2. Manager mở client riêng, đăng nhập `user1` và chạy `update-showing 5 starts_at="2030-01-16 17:00"`.
3. Buyer chạy `book 5 A1`, nhận `SHOWING_CHANGED`.
4. Buyer chạy `seats 5` lần nữa, nhìn thấy giờ mới.
5. Buyer chạy `book 5 A1`, nhận mã đặt chỗ nếu ghế trống.

CLI giữ `theater_id` và `starts_at` từ `GET_SEATS`. Khi đặt ghế, CLI gửi kèm `expected_showing`. Server so sánh với lịch hiện tại để phát hiện sơ đồ cũ.

**Mở code khi được hỏi**

- [ticket_booking.c dòng 80](../src/server/ticket_booking.c#L80) — server đưa snapshot phòng và giờ vào response GET_SEATS.
- [ticket_cli.c dòng 620](../src/client/ticket_cli.c#L620) — client ghi nhớ snapshot theo showing ID.
- [ticket_cli.c dòng 564](../src/client/ticket_cli.c#L564) — khi `book`, client lấy snapshot đã lưu và gửi `expected_showing`.
- [ticket_booking.c dòng 148](../src/server/ticket_booking.c#L148) — server phát hiện phòng hoặc giờ khác, trả `SHOWING_CHANGED`.
- [ticket_catalog.c dòng 437](../src/server/ticket_catalog.c#L437) — Manager sửa suất mà còn booking đã xác nhận sẽ bị từ chối với `SHOWING_HAS_BOOKINGS`.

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
{"id":1,"action":"REGISTER","data":{"username":"buyer_demo21","password":"Buyer1234"}}
{"id":1,"status":"OK","data":{"user_id":7}}
```

**LOGIN**

```json
{"id":2,"action":"LOGIN","data":{"username":"buyer_demo21","password":"Buyer1234"}}
{"id":2,"status":"OK","data":{"user_id":7,"role":"BUYER"}}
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

Ví dụ cặp log thực tế từng xuất hiện trong dự án khi Buyer `user2` chọn ghế A5 và A3.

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
| `Ticket server listening on TCP port 123` | [server/main.c dòng 99](../src/server/main.c#L99)                                          | Server đã bind/listen thành công, dùng cổng mặc định trong [common.h dòng 4](../include/common.h#L4).                 |
| `CONNECT fd=4 peer=...`                   | [server/main.c dòng 105](../src/server/main.c#L105), [dòng 126](../src/server/main.c#L126) | `accept()` trả file descriptor của socket mới. Server ghi số descriptor và địa chỉ IPv4 của client.                 |
| `RECV fd=4 id=... action=... user_id=...` | [request_handler.c dòng 132](../src/server/request_handler.c#L132)                         | Sau khi đọc đủ message, handler lấy request ID, action, user ID của session và data để tạo log.                      |
| `SEND fd=4 id=... status=OK code=-`       | [request_handler.c dòng 85](../src/server/request_handler.c#L85)                           | `send_result()` tạo response JSON. Khi `result.code` rỗng, status là OK và log hiển thị dấu `-` ở trường code. |
| `SEND ... status=ERROR code=...`          | [request_handler.c dòng 91](../src/server/request_handler.c#L91)                           | Có mã lỗi thì response chứa object `error` gồm code và message.                                                       |
| `SEND_FAILED`                             | [request_handler.c dòng 100](../src/server/request_handler.c#L100)                         | `ticket_send_json()` báo gửi thất bại. Đây là lỗi gửi ở tầng mạng.                                               |
| `DISCONNECT fd=4`                         | [server/main.c dòng 39](../src/server/main.c#L39)                                          | Worker kết thúc, ghi log, đóng fd và giảm số client đang hoạt động.                                                 |
| Timestamp `[2026-12-20 ...]`              | [common/utils.c dòng 20](../src/common/utils.c#L20)                                        | Hàm `log_activity()` lấy thời gian, dùng `localtime_r()` và `strftime()` rồi in vào file và console.             |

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

- Server phục vụ tối đa 100 kết nối đang hoạt động, mỗi kết nối dùng một thread.
- Một message tối đa 4096 byte gồm LF, các danh sách dài sử dụng phân trang.
- Mật khẩu demo lưu trực tiếp trong users.json; log che trường password. Giao thức sử dụng TCP và JSON Lines.
- Ngày giờ được kiểm tra tính hợp lệ theo lịch. Phiên bản hiện tại chưa kiểm tra thời điểm hiện tại với giờ chiếu, nên suất #1 có ngày trong quá khứ vẫn có thể tra cứu và đặt ghế.
- Sơ đồ sử dụng snapshot phòng và giờ chiếu để phát hiện lịch đổi; thao tác đặt nhiều ghế và hủy sử dụng vùng khóa chung.
- Worker đọc socket kiểu blocking. Kết nối rảnh hoặc gửi dở vẫn giữ một worker do chưa có timeout đọc.
- Hệ thống xác nhận đặt vé bằng booking ID trong phạm vi demo. Chức năng thanh toán trực tuyến nằm ngoài nghiệp vụ hiện thực.

## 12. Đối chiếu test tự động

```bash
make test
```

Bộ test tích hợp hiện có 51 ca qua TCP localhost, gồm cả chuẩn bị dữ liệu riêng, xác thực, phân quyền, giao thức, đặt vé đồng thời và CLI thật.

| Nhóm test liên quan             | Nội dung                                                                                                                       |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| `NetworkTests` (01–06)         | Kết nối, TCP framing, JSON sai, ID, kích thước message và log.                                                            |
| `AuthTests` (07–14, 45)        | Tài khoản, đăng nhập, session, phân quyền và đăng ký trùng đồng thời.                                            |
| `CatalogTests` (17–21)         | Tìm kiếm, bộ lọc, phân trang và xem rạp/phòng.                                                                          |
| `BookingTests` (29–37, 50–51) | Sơ đồ, ghế sai, đặt nhiều ghế, rollback, race condition, lịch đổi, lỗi ghi file, lưu trữ, lịch sử và hủy vé. |
| `CliTests` (38–44, 47, 49)     | Demo qua CLI, nhập sai, UI, kết nối và phản hồi, ghế đã hết, rạp mới.                                               |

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
  BookingTests.test_50_booking_history_and_cancellation \
  BookingTests.test_51_legacy_booking_concurrent_cancel_and_rebook
```

Toàn bộ spec giao thức của ứng dụng, bao gồm cả Manager và Admin, nằm trong [PROTOCOL.md](PROTOCOL.md). Bảng test đầy đủ và các mục chấm điểm nằm trong [TEST_CASES.md](../tests/TEST_CASES.md). Các bảo đảm đồng thời và tình huống biên được giải thích trong [RELIABILITY.md](RELIABILITY.md).
