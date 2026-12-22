#include "client.h"
#include "ticket_protocol.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define MAX_WORDS (3 + TICKET_BATCH_MAX * 2)

typedef enum {
    GUEST = 1 << 0,
    BUYER = 1 << 1,
    MANAGER = 1 << 2,
    ADMIN = 1 << 3
} Role;

typedef struct {
    Role role;
    int user_id;
} ClientSession;

typedef enum {
    ACCESS,
    ACCOUNTS,
    VENUES,
    MOVIES,
    SHOWINGS,
    BOOKING,
    SESSION
} CommandGroup;

typedef struct {
    const char *command;
    const char *action;
    const char *usage;
    unsigned roles;
    CommandGroup group;
} Command;

static const Command commands[] = {
    {"register", "REGISTER", "register USER [PASSWORD]", GUEST, ACCESS},
    {"login", "LOGIN", "login USER [PASSWORD]", GUEST, ACCESS},
    {"logout", "LOGOUT", "logout", BUYER | MANAGER | ADMIN, SESSION},
    {"search", "SEARCH_MOVIES", "search \"TITLE\" [after_id=ID]", BUYER | MANAGER, MOVIES},
    {"browse", "BROWSE_MOVIES", "browse [genre=GENRE] [location=\"CITY\"] [date=YYYY-MM-DD] [time=HH:MM] [after_id=ID]", BUYER | MANAGER, MOVIES},
    {"showings", "GET_SHOWINGS", "showings MOVIE_ID [after_id=ID]", BUYER | MANAGER, SHOWINGS},
    {"seats", "GET_SEATS", "seats SHOWING_ID", BUYER, BOOKING},
    {"book", "BOOK_TICKETS", "book SHOWING_ID SEAT [SEAT ...]", BUYER, BOOKING},
    {"bookings", "LIST_BOOKINGS", "bookings [after_id=ID]", BUYER, BOOKING},
    {"cancel-booking", "CANCEL_BOOKING", "cancel-booking BOOKING_ID", BUYER, BOOKING},
    {"theaters", "LIST_THEATERS", "theaters [cinema_id=ID] [after_id=ID]", BUYER | MANAGER | ADMIN, VENUES},
    {"add-movie", "ADD_MOVIE", "add-movie \"TITLE\" \"GENRE\" MINUTES \"DESCRIPTION\"", MANAGER, MOVIES},
    {"add-showing", "ADD_SHOWING", "add-showing MOVIE_ID THEATER_ID \"YYYY-MM-DD HH:MM\" [THEATER_ID \"YYYY-MM-DD HH:MM\" ...]", MANAGER, SHOWINGS},
    {"update-showing", "UPDATE_SHOWING", "update-showing SHOWING_ID [theater_id=ID] [starts_at=\"YYYY-MM-DD HH:MM\"]", MANAGER, SHOWINGS},
    {"create-user", "CREATE_USER", "create-user USER ROLE [PASSWORD]", ADMIN, ACCOUNTS},
    {"set-role", "SET_ROLE", "set-role USER_ID ROLE", ADMIN, ACCOUNTS},
    {"cinemas", "LIST_CINEMAS", "cinemas [after_id=ID]", BUYER | MANAGER | ADMIN, VENUES},
    {"add-cinema", "ADD_CINEMA", "add-cinema \"NAME\" \"LOCATION\"", ADMIN, VENUES},
    {"add-theater", "ADD_THEATER", "add-theater CINEMA_ID \"NAME\" ROWS COLUMNS", ADMIN, VENUES},
};

static void show_commands(Role role)
{
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        if (commands[i].roles & role)
            printf("  %s\n", commands[i].usage);
    }
}

static const char *role_name(Role role)
{
    switch (role) {
    case BUYER: return "Buyer";
    case MANAGER: return "Sales manager";
    case ADMIN: return "Admin";
    default: return "Guest";
    }
}

static const char *ui_style(const char *code)
{
    return isatty(STDIN_FILENO) && isatty(STDOUT_FILENO) ? code : "";
}

static int menu_width(void)
{
    struct winsize size = {0};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 16)
        return size.ws_col < 88 ? size.ws_col : 88;
    return 76;
}

static void horizontal_rule(int width)
{
    for (int i = 0; i < width; i++)
        fputs("─", stdout);
    putchar('\n');
}

static void show_menu_usage(const char *usage, int width)
{
    fputs("  › ", stdout);
    while (strlen(usage) > (size_t)(width - 4)) {
        int length = width - 4;
        while (length > 0 && usage[length] != ' ')
            length--;
        if (!length)
            break;
        printf("%.*s\n    ", length, usage);
        usage += length + 1;
    }
    puts(usage);
}

static void show_menu(ClientSession session)
{
    static const char *const headings[] = {
        [ACCESS] = "GET STARTED",
        [ACCOUNTS] = "ACCOUNTS & PERMISSIONS",
        [VENUES] = "CINEMAS & THEATERS",
        [MOVIES] = "MOVIES",
        [SHOWINGS] = "SHOWTIMES",
        [BOOKING] = "SEATS & BOOKING",
    };
    int width = menu_width();
    const char *bold = ui_style("\033[1m");
    const char *reset = ui_style("\033[0m");
    fputs(bold, stdout);
    horizontal_rule(width);
    printf("  Movie tickets | %s", role_name(session.role));
    if (session.user_id)
        printf(" (user #%d)", session.user_id);
    putchar('\n');
    horizontal_rule(width);
    fputs(reset, stdout);

    for (CommandGroup group = ACCESS; group < SESSION; group++) {
        int has_heading = 0;
        for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
            if (commands[i].group != group || !(commands[i].roles & session.role))
                continue;
            if (!has_heading) {
                printf("\n  %s%s%s\n", bold, headings[group], reset);
                has_heading = 1;
            }
            show_menu_usage(commands[i].usage, width);
        }
    }
    if (session.role == ADMIN)
        puts("    Roles: BUYER, MANAGER, ADMIN");
    printf("\n  %s%shelp | clear | exit%s\n", bold, session.user_id ? "logout | " : "", reset);
    horizontal_rule(width);
    putchar('\n');
}

static void clear_screen(void)
{
    if (isatty(STDIN_FILENO) && isatty(STDOUT_FILENO))
        fputs("\033[2J\033[H", stdout);
}

static void refresh_screen(ClientSession session)
{
    if (isatty(STDIN_FILENO)) {
        clear_screen();
        show_menu(session);
    }
}

static void show_help(void)
{
    puts("Guest and session");
    show_commands(GUEST);
    puts("Buyer");
    show_commands(BUYER);
    puts("Sales manager");
    show_commands(MANAGER);
    puts("Admin");
    show_commands(ADMIN);
    puts("  Roles: BUYER, MANAGER, ADMIN\n  help | clear | exit");
}

static Role role_from_text(const char *role)
{
    if (!strcmp(role, "BUYER"))
        return BUYER;
    if (!strcmp(role, "MANAGER"))
        return MANAGER;
    if (!strcmp(role, "ADMIN"))
        return ADMIN;
    return GUEST;
}

static const Command *find_command(const char *word)
{
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        if (!strcasecmp(commands[i].command, word))
            return &commands[i];
    }
    return NULL;
}

static int split_words(char *line, char **words)
{
    char *read = line, *write = line;
    int count = 0;
    while (*read) {
        while (isspace((unsigned char)*read))
            read++;
        if (!*read)
            break;
        if (count == MAX_WORDS)
            return -1;

        words[count++] = write;
        int quoted = 0;
        while (*read && (quoted || !isspace((unsigned char)*read))) {
            char ch = *read++;
            if (ch == '"') {
                quoted = !quoted;
            } else {
                if (quoted && ch == '\\' && (*read == '"' || *read == '\\'))
                    ch = *read++;
                *write++ = ch;
            }
        }
        if (quoted)
            return -1;
        while (isspace((unsigned char)*read))
            read++;
        *write++ = '\0';
    }
    return count;
}

static void put_text(struct json_object *object, const char *key, const char *value)
{
    json_object_object_add(object, key, json_object_new_string(value));
}

static int put_id(struct json_object *object, const char *key, const char *value)
{
    if (!*value || value[strspn(value, "0123456789")])
        return 0;
    errno = 0;
    long number = strtol(value, NULL, 10);
    if (errno == ERANGE || number < 1 || number > INT_MAX)
        return 0;
    json_object_object_add(object, key, json_object_new_int((int)number));
    return 1;
}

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
}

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

static int put_slots(struct json_object *data, char **words, int count)
{
    if (count < 3 || count > 1 + 2 * TICKET_BATCH_MAX || count % 2 == 0 ||
        !put_id(data, "movie_id", words[0]))
        return 0;

    struct json_object *slots = json_object_new_array();
    json_object_object_add(data, "slots", slots);
    for (int i = 1; i < count; i += 2) {
        struct json_object *slot = json_object_new_object();
        json_object_array_add(slots, slot);
        if (!put_id(slot, "theater_id", words[i]))
            return 0;
        put_text(slot, "starts_at", words[i + 1]);
    }
    return 1;
}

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

static int fill_data(const Command *command, char **words, int count,
                     struct json_object *data, int interactive)
{
    static const char *const page[] = {"after_id"};
    static const char *const theater_filters[] = {"cinema_id", "after_id"};
    static const char *const filters[] = {"genre", "location", "date", "time", "after_id"};
    static const char *const changes[] = {"theater_id", "starts_at"};
    const char *name = command->command;
    if (!strcmp(name, "login") || !strcmp(name, "register") || !strcmp(name, "create-user"))
        return put_credentials(data, words, count, !strcmp(name, "create-user"), interactive);
    if (!strcmp(name, "logout"))
        return count == 0;
    if (!strcmp(name, "theaters"))
        return put_options(data, words, count, theater_filters, sizeof(theater_filters) / sizeof(theater_filters[0]));
    if (!strcmp(name, "cinemas") || !strcmp(name, "bookings"))
        return put_options(data, words, count, page, 1);
    if (!strcmp(name, "search")) {
        if (count < 1)
            return 0;
        put_text(data, "title", words[0]);
        return put_options(data, words + 1, count - 1, page, 1);
    }
    if (!strcmp(name, "browse"))
        return put_options(data, words, count, filters, sizeof(filters) / sizeof(filters[0]));
    if (!strcmp(name, "showings"))
        return count >= 1 && put_id(data, "movie_id", words[0]) &&
               put_options(data, words + 1, count - 1, page, 1);
    if (!strcmp(name, "seats"))
        return count == 1 && put_id(data, "showing_id", words[0]);
    if (!strcmp(name, "book"))
        return put_seats(data, words, count);
    if (!strcmp(name, "cancel-booking"))
        return count == 1 && put_id(data, "booking_id", words[0]);
    if (!strcmp(name, "add-movie")) {
        if (count != 4 || !put_id(data, "duration", words[2]))
            return 0;
        put_text(data, "title", words[0]);
        put_text(data, "genre", words[1]);
        put_text(data, "description", words[3]);
        return 1;
    }
    if (!strcmp(name, "add-showing"))
        return put_slots(data, words, count);
    if (!strcmp(name, "update-showing"))
        return count >= 2 && put_id(data, "showing_id", words[0]) &&
               put_options(data, words + 1, count - 1, changes, sizeof(changes) / sizeof(changes[0]));
    if (!strcmp(name, "set-role")) {
        if (count != 2 || !put_id(data, "user_id", words[0]))
            return 0;
        put_text(data, "new_role", words[1]);
        return 1;
    }
    if (!strcmp(name, "add-cinema")) {
        if (count != 2)
            return 0;
        put_text(data, "name", words[0]);
        put_text(data, "location", words[1]);
        return 1;
    }
    if (!strcmp(name, "add-theater")) {
        if (count != 4 || !put_id(data, "cinema_id", words[0]) ||
            !put_id(data, "rows", words[2]) || !put_id(data, "columns", words[3]))
            return 0;
        put_text(data, "name", words[1]);
        return 1;
    }
    return 0;
}

static const char *text_field(struct json_object *object, const char *name)
{
    const char *text = ticket_text(ticket_field(object, name));
    return text ? text : "";
}

static int int_field(struct json_object *object, const char *name)
{
    return ticket_id(ticket_field(object, name));
}

static int has_text(struct json_object *object, const char *name)
{
    return *text_field(object, name) != '\0';
}

static int valid_role_reply(struct json_object *data)
{
    const char *role = text_field(data, "role");
    return int_field(data, "user_id") &&
        (!strcmp(role, "BUYER") || !strcmp(role, "MANAGER") || !strcmp(role, "ADMIN"));
}

static int valid_layout(const char *layout, int *rows, int *columns)
{
    char *end;
    if (!isdigit((unsigned char)layout[0]))
        return 0;
    long row_count = strtol(layout, &end, 10);
    if (*end != 'x' || row_count < 1 || row_count > 26)
        return 0;
    const char *column_text = end + 1;
    if (!isdigit((unsigned char)column_text[0]))
        return 0;
    long column_count = strtol(column_text, &end, 10);
    if (*end || column_count < 1 || column_count > 20)
        return 0;
    *rows = (int)row_count;
    *columns = (int)column_count;
    return 1;
}

static int show_seat_map(struct json_object *data)
{
    int rows, columns;
    struct json_object *booked = ticket_field(data, "booked");
    struct json_object *showing = ticket_field(data, "showing");
    if (!valid_layout(text_field(data, "layout"), &rows, &columns) ||
        !json_object_is_type(booked, json_type_array) ||
        !int_field(showing, "theater_id") || !has_text(showing, "starts_at"))
        return 0;

    int taken[26][20] = {{0}};
    int available = rows * columns;
    for (size_t i = 0; i < json_object_array_length(booked); i++) {
        const char *label = ticket_text(json_object_array_get_idx(booked, i));
        if (!label || label[0] < 'A' || label[0] >= 'A' + rows ||
            label[1] < '1' || label[1] > '9')
            return 0;
        char *end;
        long column = strtol(label + 1, &end, 10);
        int row = label[0] - 'A';
        if (*end || column < 1 || column > columns || taken[row][column - 1])
            return 0;
        taken[row][column - 1] = 1;
        available--;
    }

    printf("Theater #%d, %s\n", int_field(showing, "theater_id"), text_field(showing, "starts_at"));

    puts("Screen");
    const char *bold = ui_style("\033[1m");
    const char *reset = ui_style("\033[0m");
    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < columns; col++) {
            if (taken[row][col])
                printf(" %s%-3s%s", bold, "XX", reset);
            else
                printf(" %c%-2d", 'A' + row, col + 1);
        }
        putchar('\n');
    }
    puts(available ? "XX = booked. Choose available labels with the book command."
                   : "XX = booked. This showing is sold out.");
    return 1;
}

static int valid_list_item(struct json_object *item, const char *key)
{
    if (!int_field(item, "id"))
        return 0;
    if (!strcmp(key, "movies"))
        return has_text(item, "title") && has_text(item, "genre") && int_field(item, "duration");
    if (!strcmp(key, "cinemas"))
        return has_text(item, "name") && has_text(item, "location");
    if (!has_text(item, "cinema") || !has_text(item, "theater") || !has_text(item, "location"))
        return 0;
    if (!strcmp(key, "showings"))
        return int_field(item, "movie_id") && has_text(item, "title") &&
            has_text(item, "genre") && has_text(item, "starts_at");
    if (!strcmp(key, "bookings"))
        return int_field(item, "showing_id") && has_text(item, "title") && has_text(item, "starts_at") &&
            has_text(item, "created_at") && has_text(item, "status") &&
            json_object_is_type(ticket_field(item, "seats"), json_type_array);
    return int_field(item, "rows") && int_field(item, "columns");
}

static int show_list(struct json_object *data, const char *key)
{
    struct json_object *items = ticket_field(data, key);
    struct json_object *cursor;
    if (!json_object_is_type(items, json_type_array) ||
        (json_object_object_get_ex(data, "next_after_id", &cursor) && !ticket_id(cursor)))
        return 0;

    size_t count = json_object_array_length(items);
    for (size_t i = 0; i < count; i++) {
        if (!valid_list_item(json_object_array_get_idx(items, i), key))
            return 0;
    }
    if (count == 0)
        printf("No %s found.\n", key);
    for (size_t i = 0; i < count; i++) {
        struct json_object *item = json_object_array_get_idx(items, i);
        int id = int_field(item, "id");
        if (!strcmp(key, "movies")) {
            printf("#%d %s | %s | %d min\n", id, text_field(item, "title"),
                   text_field(item, "genre"), int_field(item, "duration"));
        } else if (!strcmp(key, "showings")) {
            printf("#%d %s | %s | %s / %s | %s | %s\n", id, text_field(item, "title"),
                   text_field(item, "genre"), text_field(item, "cinema"), text_field(item, "theater"),
                   text_field(item, "location"), text_field(item, "starts_at"));
        } else if (!strcmp(key, "cinemas")) {
            printf("#%d %s | %s\n", id, text_field(item, "name"), text_field(item, "location"));
        } else if (!strcmp(key, "bookings")) {
            printf("Booking #%d | %s | %s\n", id, text_field(item, "title"), text_field(item, "status"));
            printf("  Showing #%d | %s / %s | %s | %s\n", int_field(item, "showing_id"),
                   text_field(item, "cinema"), text_field(item, "theater"),
                   text_field(item, "location"), text_field(item, "starts_at"));
            struct json_object *seats = ticket_field(item, "seats");
            fputs("  Seats:", stdout);
            if (json_object_is_type(seats, json_type_array)) {
                for (size_t j = 0; j < json_object_array_length(seats); j++) {
                    const char *seat = ticket_text(json_object_array_get_idx(seats, j));
                    if (seat)
                        printf(" %s", seat);
                }
            }
            printf(" | Booked at %s\n", text_field(item, "created_at"));
        } else {
            printf("#%d %s / %s | %s | %dx%d seats\n", id, text_field(item, "cinema"),
                   text_field(item, "theater"), text_field(item, "location"),
                   int_field(item, "rows"), int_field(item, "columns"));
        }
    }
    int next = int_field(data, "next_after_id");
    if (next)
        printf("More results available. Repeat the command with after_id=%d.\n", next);
    return 1;
}

static int show_success(const Command *command, struct json_object *data)
{
    const char *name = command->command;
    if (!strcmp(name, "search"))
        return show_list(data, "movies");
    if (!strcmp(name, "browse") || !strcmp(name, "showings"))
        return show_list(data, "showings");
    if (!strcmp(name, "theaters"))
        return show_list(data, "theaters");
    if (!strcmp(name, "cinemas"))
        return show_list(data, "cinemas");
    if (!strcmp(name, "bookings"))
        return show_list(data, "bookings");
    if (!strcmp(name, "seats"))
        return show_seat_map(data);

    if (!strcmp(name, "login")) {
        if (!valid_role_reply(data))
            return 0;
        printf("Logged in as %s (user #%d).\n", text_field(data, "role"), int_field(data, "user_id"));
    } else if (!strcmp(name, "logout")) {
        puts("Logged out.");
    } else if (!strcmp(name, "register") || !strcmp(name, "create-user")) {
        if (!int_field(data, "user_id"))
            return 0;
        printf("Created user #%d.\n", int_field(data, "user_id"));
    } else if (!strcmp(name, "set-role")) {
        if (!valid_role_reply(data))
            return 0;
        printf("User #%d now has the %s role.\n",
               int_field(data, "user_id"), text_field(data, "role"));
    } else if (!strcmp(name, "add-movie")) {
        if (!int_field(data, "movie_id"))
            return 0;
        printf("Created movie #%d.\n", int_field(data, "movie_id"));
    } else if (!strcmp(name, "add-cinema")) {
        if (!int_field(data, "cinema_id"))
            return 0;
        printf("Created cinema #%d.\n", int_field(data, "cinema_id"));
    } else if (!strcmp(name, "add-theater")) {
        if (!int_field(data, "theater_id"))
            return 0;
        printf("Created theater #%d.\n", int_field(data, "theater_id"));
    } else if (!strcmp(name, "add-showing")) {
        struct json_object *ids = ticket_field(data, "showing_ids");
        if (!json_object_is_type(ids, json_type_array))
            return 0;
        size_t count = json_object_array_length(ids);
        if (count < 1 || count > TICKET_BATCH_MAX)
            return 0;
        for (size_t i = 0; i < count; i++) {
            if (!ticket_id(json_object_array_get_idx(ids, i)))
                return 0;
        }
        printf("Created showings");
        for (size_t i = 0; i < count; i++)
            printf(" #%d", ticket_id(json_object_array_get_idx(ids, i)));
        puts(".");
    } else if (!strcmp(name, "update-showing")) {
        struct json_object *showing = ticket_field(data, "showing");
        if (!int_field(showing, "id") || !int_field(showing, "theater_id") ||
            !has_text(showing, "starts_at"))
            return 0;
        printf("Showing #%d updated to theater #%d at %s.\n", int_field(showing, "id"),
               int_field(showing, "theater_id"), text_field(showing, "starts_at"));
    } else if (!strcmp(name, "book")) {
        if (!int_field(data, "booking_id"))
            return 0;
        printf("Booking #%d confirmed.\n", int_field(data, "booking_id"));
    } else if (!strcmp(name, "cancel-booking")) {
        if (!int_field(data, "booking_id"))
            return 0;
        printf("Booking #%d cancelled.\n", int_field(data, "booking_id"));
    }
    return 1;
}

static int exchange(TicketStream *stream, int id, const Command *command,
                    struct json_object *data, struct json_object **seat_maps,
                    ClientSession *session, int redraw)
{
    int showing_id = int_field(data, "showing_id");
    char showing_key[16];
    snprintf(showing_key, sizeof(showing_key), "%d", showing_id);
    if (!strcmp(command->command, "book")) {
        struct json_object *snapshot = ticket_field(*seat_maps, showing_key);
        if (snapshot)
            json_object_object_add(data, "expected_showing", json_object_get(snapshot));
    }

    struct json_object *request = json_object_new_object();
    json_object_object_add(request, "id", json_object_new_int(id));
    put_text(request, "action", command->action);
    json_object_object_add(request, "data", data);

    /* Redraw the menu before sending, so the SEND/RECV trace and the result
       stay on screen below it. */
    ClientSession before = *session;
    if (redraw)
        refresh_screen(*session);
    size_t length;
    json_object_to_json_string_length(request, JSON_C_TO_STRING_PLAIN, &length);
    if (length >= TICKET_MESSAGE_MAX) {
        puts("Command is too large.");
        json_object_put(request);
        return 0;
    }
    int sent = ticket_send_json(stream->fd, request);
    json_object_put(request);
    if (sent != 0) {
        fputs("Could not send the command.\n", stderr);
        return -1;
    }

    char line[TICKET_MESSAGE_MAX];
    if (ticket_read_line(stream, line, &length) != TICKET_READ_OK) {
        fputs("Connection closed or invalid reply.\n", stderr);
        return -1;
    }

    struct json_object *response = ticket_parse_json(line, length);
    const char *status = text_field(response, "status");
    int ok = !strcmp(status, "OK");
    struct json_object *reply = ticket_field(response, ok ? "data" : "error");
    const char *code = ticket_text(ticket_field(reply, "code"));
    const char *message = ticket_text(ticket_field(reply, "message"));
    if (!ok && code && message && !strcmp(code, "SERVER_BUSY")) {
        fprintf(stderr, "%s: %s\n", code, message);
        json_object_put(response);
        return -1;
    }
    if (int_field(response, "id") != id || !json_object_is_type(reply, json_type_object) ||
        (!ok && (strcmp(status, "ERROR") || !code || !*code || !message || !*message))) {
        json_object_put(response);
        fputs("Invalid reply from the server.\n", stderr);
        return -1;
    }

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
            json_object_object_add(*seat_maps, showing_key, json_object_get(snapshot));
        } else if (!strcmp(command->command, "login") || !strcmp(command->command, "logout")) {
            json_object_put(*seat_maps);
            *seat_maps = json_object_new_object();
        }
        if (!show_success(command, reply)) {
            json_object_put(response);
            fputs("Invalid reply from the server.\n", stderr);
            return -1;
        }
    } else {
        if (!strcmp(code, "NOT_LOGGED_IN"))
            *session = (ClientSession){.role = GUEST};
        printf("%s%s%s: %s\n", ui_style("\033[1m"), code, ui_style("\033[0m"), message);
    }
    json_object_put(response);
    /* A new role has other commands: show its menu below the result. */
    if (isatty(STDIN_FILENO) && (session->role != before.role || session->user_id != before.user_id)) {
        putchar('\n');
        show_menu(*session);
    }
    return ok;
}

int client_main_loop(int sockfd)
{
    TicketStream stream = {.fd = sockfd};
    int interactive = isatty(STDIN_FILENO);
    int id = 1;
    int status = 0;
    ClientSession session = {.role = GUEST};
    struct json_object *seat_maps = json_object_new_object();
    char *line = NULL;
    size_t capacity = 0;
    refresh_screen(session);
    for (;;) {
        if (interactive) {
            fputs("tickets> ", stdout);
            fflush(stdout);
        }
        if (getline(&line, &capacity, stdin) < 0) {
            if (ferror(stdin)) {
                perror("Could not read command");
                status = -1;
            }
            break;
        }

        char *words[MAX_WORDS];
        int count = split_words(line, words);
        if (count < 0) {
            refresh_screen(session);
            puts("Invalid quoting or too many arguments. Type help for usage.");
            continue;
        }
        if (count == 0) {
            refresh_screen(session);
            continue;
        }
        if (!strcasecmp(words[0], "exit") || !strcasecmp(words[0], "quit"))
            break;
        if (!strcasecmp(words[0], "clear")) {
            refresh_screen(session);
            continue;
        }
        if (!strcasecmp(words[0], "help")) {
            clear_screen();
            show_help();
            continue;
        }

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

        int outcome = exchange(&stream, id, command, data, &seat_maps, &session, 1);
        id = id == INT_MAX ? 1 : id + 1;
        if (outcome > 0 && login_data) {
            outcome = exchange(&stream, id, find_command("login"), login_data, &seat_maps, &session, 0);
            login_data = NULL;
            id = id == INT_MAX ? 1 : id + 1;
            if (outcome > 0)
                puts("Account created successfully.");
            else if (outcome == 0)
                puts("Account created. Use login to sign in.");
        }
        json_object_put(login_data);
        if (outcome < 0) {
            status = -1;
            break;
        }
    }
    free(line);
    json_object_put(seat_maps);
    return status;
}
