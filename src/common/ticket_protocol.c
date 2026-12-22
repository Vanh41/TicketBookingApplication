#include "ticket_protocol.h"

#include "network.h"

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>

/* Prints one frame on stdout exactly as it travels on the socket. Only the prefix
   "[time] SEND|RECV fd=N | " is added; the bytes after it are the frame itself and the
   line ends with the frame's LF. Control characters are shown as \xNN, so a frame cannot
   move the cursor or fake a line. Our own frames never contain them.
   Set TICKET_TRACE=0 to turn the trace off. */
static void trace_frame(const char *direction, int fd, const char *bytes, size_t length)
{
    const char *setting = getenv("TICKET_TRACE");
    if (setting && !strcmp(setting, "0"))
        return;

    struct timespec now;
    struct tm local;
    char stamp[16];
    clock_gettime(CLOCK_REALTIME, &now);
    localtime_r(&now.tv_sec, &local);
    strftime(stamp, sizeof(stamp), "%H:%M:%S", &local);

    flockfile(stdout);
    printf("[%s.%03ld] %s fd=%d | ", stamp, now.tv_nsec / 1000000, direction, fd);
    size_t shown = 0;
    for (size_t i = 0; i < length; i++) {
        unsigned char byte = (unsigned char)bytes[i];
        unsigned char next = i + 1 < length ? (unsigned char)bytes[i + 1] : 0;
        int c1 = byte == 0xc2 && next >= 0x80 && next <= 0x9f;
        if (byte >= 32 && byte != 127 && !c1)
            continue;
        fwrite(bytes + shown, 1, i - shown, stdout);
        printf("\\x%02X", byte);
        if (c1)
            printf("\\x%02X", (unsigned char)bytes[++i]);
        shown = i + 1;
    }
    fwrite(bytes + shown, 1, length - shown, stdout);
    putchar('\n');
    fflush(stdout);
    funlockfile(stdout);
}

static long long monotonic_ms(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (long long)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}

/* Waits until the socket has bytes to read, at most timeout_ms (0 waits forever).
   Returns 1 when readable, 0 on timeout and -1 on error. poll() is used instead of
   select() so that descriptors above FD_SETSIZE also work. */
static int wait_readable(int fd, int timeout_ms)
{
    if (timeout_ms <= 0)
        return 1;
    struct pollfd watch = {.fd = fd, .events = POLLIN};
    int ready = poll(&watch, 1, timeout_ms);
    if (ready < 0)
        return errno == EINTR ? 1 : -1;  /* recv() below sees EINTR or data and retries. */
    return ready > 0;
}

int ticket_read_line(TicketStream *stream, char line[TICKET_MESSAGE_MAX], size_t *length)
{
    *length = 0;
    int too_large = 0;
    size_t total = 0;
    long long frame_deadline = 0;  /* Set once the first byte of this frame is seen. */

    for (;;) {
        if (stream->offset == stream->length) {
            int started = total > 0 || too_large;
            int timeout = stream->idle_timeout_ms;
            if (started && stream->frame_timeout_ms > 0) {
                long long left = frame_deadline - monotonic_ms();
                if (left <= 0)
                    return TICKET_READ_FRAME_TIMEOUT;
                timeout = (int)left;
            } else if (started) {
                timeout = 0;
            }
            int ready = wait_readable(stream->fd, timeout);
            if (ready < 0)
                return TICKET_READ_FAILED;
            if (ready == 0)
                return started ? TICKET_READ_FRAME_TIMEOUT : TICKET_READ_IDLE_TIMEOUT;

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
        if (total == 0 && chunk > 0 && stream->frame_timeout_ms > 0)
            frame_deadline = monotonic_ms() + stream->frame_timeout_ms;
        total += chunk;

        if (!too_large && chunk < TICKET_MESSAGE_MAX - *length) {
            memcpy(line + *length, start, chunk);
            *length += chunk;
        } else {
            too_large = 1;
        }

        if (lf) {
            line[*length] = '\0';
            if (too_large) {
                char note[96];
                int used = snprintf(note, sizeof(note),
                                    "<frame of %zu bytes discarded: larger than %d bytes>",
                                    total + 1, TICKET_MESSAGE_MAX);
                trace_frame("RECV", stream->fd, note, (size_t)used);
                return TICKET_READ_TOO_LARGE;
            }
            /* Trace as soon as the LF arrives, before the frame is parsed. */
            trace_frame("RECV", stream->fd, line, *length);
            return TICKET_READ_OK;
        }
    }
}

int ticket_send_json(int fd, struct json_object *object)
{
    size_t length;
    const char *json = json_object_to_json_string_length(object, JSON_C_TO_STRING_PLAIN, &length);
    if (!json || length >= TICKET_MESSAGE_MAX)
        return -1;

    char line[TICKET_MESSAGE_MAX];
    memcpy(line, json, length);
    line[length] = '\n';
    /* Trace the exact bytes before they leave this process. */
    trace_frame("SEND", fd, line, length);
    return send_all(fd, line, length + 1);
}

static void write_json_escape(char *out, unsigned int value)
{
    static const char hex[] = "0123456789abcdef";
    out[0] = '\\';
    out[1] = 'u';
    for (int i = 5; i >= 2; i--) {
        out[i] = hex[value & 0xf];
        value >>= 4;
    }
}

static int escape_json_utf8(const unsigned char *bytes, size_t length, char *out)
{
    int in_string = 0;
    int escaped = 0;
    int used = 0;

    while (length > 0) {
        unsigned char lead = *bytes++;
        length--;
        if (!lead)
            return -1;
        if (lead < 0x80) {
            if (escaped)
                escaped = 0;
            else if (lead == '"')
                in_string = !in_string;
            else if (in_string && lead == '\\')
                escaped = 1;
            out[used++] = (char)lead;
            continue;
        }
        if (!in_string || escaped || lead < 0xc2 || lead > 0xf4)
            return -1;

        size_t continuation = 1;
        if (lead >= 0xe0)
            continuation = lead < 0xf0 ? 2 : 3;
        if (length < continuation)
            return -1;

        /* These second-byte bounds exclude overlongs, surrogates and values above U+10FFFF. */
        unsigned char second = bytes[0];
        if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second > 0x9f) ||
            (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second > 0x8f))
            return -1;

        unsigned int value = lead & (0x7fu >> (continuation + 1));
        for (size_t i = 0; i < continuation; i++) {
            if ((bytes[i] & 0xc0) != 0x80)
                return -1;
            value = (value << 6) | (bytes[i] & 0x3f);
        }
        bytes += continuation;
        length -= continuation;

        if (value > 0xffff) {
            value -= 0x10000;
            write_json_escape(out + used, 0xd800 + (value >> 10));
            used += 6;
            value = 0xdc00 + (value & 0x3ff);
        }
        write_json_escape(out + used, value);
        used += 6;
    }
    out[used] = '\0';
    return used;
}

struct json_object *ticket_parse_json_text(const char *text, size_t length)
{
    /* json-c 0.18 rejects raw non-ASCII bytes in strict mode (issue #875), so UTF-8 inside
       strings is first rewritten as \u escapes. An escape takes at most three output bytes
       per input byte. */
    if (length > (size_t)INT_MAX / 3)
        return NULL;
    char *escaped = malloc(3 * length + 1);
    if (!escaped)
        return NULL;
    int escaped_length = escape_json_utf8((const unsigned char *)text, length, escaped);
    struct json_object *object = NULL;
    struct json_tokener *parser = escaped_length < 0 ? NULL : json_tokener_new();
    if (parser) {
        json_tokener_set_flags(parser, JSON_TOKENER_STRICT);
        object = json_tokener_parse_ex(parser, escaped, escaped_length);
        if (json_tokener_get_error(parser) != json_tokener_success) {
            json_object_put(object);
            object = NULL;
        }
        json_tokener_free(parser);
    }
    free(escaped);
    return object;
}

struct json_object *ticket_parse_json(const char *line, size_t length)
{
    if (length >= TICKET_MESSAGE_MAX)
        return NULL;
    struct json_object *object = ticket_parse_json_text(line, length);
    if (!json_object_is_type(object, json_type_object)) {
        json_object_put(object);
        object = NULL;
    }
    return object;
}

struct json_object *ticket_field(struct json_object *object, const char *name)
{
    struct json_object *value = NULL;
    if (json_object_is_type(object, json_type_object))
        json_object_object_get_ex(object, name, &value);
    return value;
}

const char *ticket_text(struct json_object *value)
{
    if (!json_object_is_type(value, json_type_string))
        return NULL;

    const char *text = json_object_get_string(value);
    return strlen(text) == (size_t)json_object_get_string_len(value) ? text : NULL;
}

int ticket_id(struct json_object *value)
{
    if (!json_object_is_type(value, json_type_int))
        return 0;

    int64_t id = json_object_get_int64(value);
    return id > 0 && id <= INT_MAX ? (int)id : 0;
}
