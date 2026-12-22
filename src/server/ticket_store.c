#include "ticket_server.h"
#include "common.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>
#include <wctype.h>

TicketResult ticket_ok(struct json_object *data)
{
    return (TicketResult){.data = data ? data : json_object_new_object()};
}

TicketResult ticket_error(const char *code, const char *message)
{
    TicketResult result = {.code = code};
    snprintf(result.message, sizeof(result.message), "%s", message);
    return result;
}

TicketResult ticket_invalid(const char *message)
{
    return ticket_error("INVALID_REQUEST", message);
}

TicketResult ticket_created(const char *key, int id)
{
    struct json_object *data = json_object_new_object();
    json_object_object_add(data, key, json_object_new_int(id));
    return ticket_ok(data);
}

/* C1 controls (U+0080–U+009F) and the bidirectional overrides can change how a terminal
   shows the rest of a line, so stored text must not contain them. */
static bool hidden_control(const unsigned char *p)
{
    if (p[0] == 0xc2)
        return p[1] >= 0x80 && p[1] <= 0x9f;
    if (p[0] != 0xe2)
        return false;
    return (p[1] == 0x80 && p[2] >= 0xaa && p[2] <= 0xae) ||  /* U+202A–U+202E */
           (p[1] == 0x81 && p[2] >= 0xa6 && p[2] <= 0xa9);    /* U+2066–U+2069 */
}

int ticket_valid_text(const char *text, size_t min, size_t max)
{
    if (!text)
        return 0;
    size_t count = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        if (*p < 32 || *p == 127 || hidden_control(p))
            return 0;
        if ((*p & 0xc0) != 0x80)
            count++;
    }
    return count >= min && count <= max;
}

static int digits(const char *s, int length)
{
    int value = 0;
    for (int i = 0; i < length; i++) {
        if (s[i] < '0' || s[i] > '9')
            return -1;
        value = value * 10 + s[i] - '0';
    }
    return value;
}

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

int ticket_valid_time(const char *time)
{
    if (!time || strlen(time) != 5 || time[2] != ':')
        return 0;
    int hour = digits(time, 2);
    int minute = digits(time + 3, 2);
    return hour >= 0 && hour < 24 && minute >= 0 && minute < 60;
}

int ticket_valid_start(const char *start)
{
    if (!start || strlen(start) != 16 || start[10] != ' ')
        return 0;
    char date[11];
    memcpy(date, start, 10);
    date[10] = '\0';
    return ticket_valid_date(date) && ticket_valid_time(start + 11);
}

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

int64_t ticket_start_minutes(const char *start)
{
    if (!ticket_valid_start(start))
        return -1;

    static const int days_before_month[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    int year = digits(start, 4);
    int month = digits(start + 5, 2);
    int completed_years = year - 1;
    int leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    int days = completed_years * 365 + completed_years / 4 - completed_years / 100 + completed_years / 400
        + days_before_month[month - 1] + (leap && month > 2) + digits(start + 8, 2) - 1;
    return (int64_t)days * 1440 + digits(start + 11, 2) * 60 + digits(start + 14, 2);
}

/* Showtimes are written in the local time of the server. */
bool ticket_start_passed(const char *start)
{
    time_t now = time(NULL);
    struct tm local;
    char text[32];
    if (now == (time_t)-1 || !localtime_r(&now, &local) ||
        !strftime(text, sizeof(text), "%Y-%m-%d %H:%M", &local))
        return true;
    return ticket_start_minutes(start) <= ticket_start_minutes(text);
}

#define TICKET_LOCK_FILE DATA_DIR "/.tickets.lock"

static pthread_mutex_t store_mutex = PTHREAD_MUTEX_INITIALIZER;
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

int ticket_number(struct json_object *object, const char *key)
{
    return ticket_id(ticket_field(object, key));
}

const char *ticket_string(struct json_object *object, const char *key)
{
    const char *value = ticket_text(ticket_field(object, key));
    return value ? value : "";
}

void ticket_put_number(struct json_object *object, const char *key, int number)
{
    json_object_object_add(object, key, json_object_new_int(number));
}

void ticket_put_text(struct json_object *object, const char *key, const char *text)
{
    json_object_object_add(object, key, json_object_new_string(text));
}

struct json_object *ticket_rows(TicketStore *store, const char *collection)
{
    return ticket_field(store->root, collection);
}

struct json_object *ticket_find(TicketStore *store, const char *collection, int id)
{
    struct json_object *rows = ticket_rows(store, collection);
    size_t low = 0, high = json_object_array_length(rows);
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        struct json_object *row = json_object_array_get_idx(rows, middle);
        int current = ticket_number(row, "id");
        if (current == id)
            return row;
        if (current < id)
            low = middle + 1;
        else
            high = middle;
    }
    return NULL;
}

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

TicketResult ticket_store_error(void)
{
    return ticket_error("INTERNAL_ERROR", "The server could not complete this request.");
}

static struct json_object *empty_store(void)
{
    static const char initial[] =
        "{\"users\":[],\"movies\":[],\"showings\":[],\"bookings\":[],"
        "\"cinemas\":[],\"theaters\":[]}";
    return ticket_parse_json(initial, sizeof(initial) - 1);
}

static int compare_ids(const void *left, const void *right)
{
    return ticket_number(*(struct json_object *const *)left, "id") -
           ticket_number(*(struct json_object *const *)right, "id");
}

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

static struct json_object *read_rows(FILE *file, const char *path)
{
    char *buffer = NULL;
    size_t capacity = 0;
    ssize_t length = getdelim(&buffer, &capacity, '\0', file);
    struct json_object *rows = NULL;
    if (!ferror(file) && length > 0 && length <= INT_MAX && !memchr(buffer, '\0', (size_t)length))
        rows = ticket_parse_json_text(buffer, (size_t)length);
    free(buffer);

    if (!validate_rows(rows)) {
        fprintf(stderr, "Invalid ticket data in %s\n", path);
        json_object_put(rows);
        return NULL;
    }
    return rows;
}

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

static int seed_store(TicketStore *store)
{
    json_object_put(store->root);
    store->root = empty_store();
    if (!store->root)
        return -1;

    for (size_t i = 0; i < COLLECTION_COUNT; i++) {
        struct json_object *rows = ticket_rows(store, collections[i].key);
        if (write_rows(collections[i].path, rows) != 0) {
            for (size_t written = 0; written < i; written++)
                unlink(collections[written].path);
            return -1;
        }
    }
    return 0;
}

static bool has_earlier_data(void)
{
    if (access(DATA_DIR "/tickets.json", F_OK) == 0 || access(DATA_DIR "/tickets.sqlite3", F_OK) == 0)
        return true;
    for (size_t i = 0; i < COLLECTION_COUNT; i++) {
        if (access(collections[i].previous_path, F_OK) == 0)
            return true;
    }
    return false;
}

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

static void close_store(TicketStore *store)
{
    json_object_put(store->root);
    if (store->lock_fd >= 0)
        close(store->lock_fd);
    pthread_mutex_unlock(&store_mutex);
}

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
