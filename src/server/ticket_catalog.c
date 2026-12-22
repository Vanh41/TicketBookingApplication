#include "ticket_server.h"

#include <string.h>

#define PAGE_MAX_ROWS 30
#define PAGE_MAX_BYTES 3600

typedef struct {
    struct json_object *items;
    size_t bytes;
    int last_id;
    bool more;
} Page;

static bool page_add(Page *page, struct json_object *row)
{
    size_t length;
    json_object_to_json_string_length(row, JSON_C_TO_STRING_PLAIN, &length);
    if (json_object_array_length(page->items) >= PAGE_MAX_ROWS ||
        page->bytes + length + 1 > PAGE_MAX_BYTES) {
        page->more = true;
        json_object_put(row);
        return false;
    }
    json_object_array_add(page->items, row);
    page->bytes += length + 1;
    page->last_id = ticket_number(row, "id");
    return true;
}

static TicketResult page_result(Page page, const char *key)
{
    TicketResult result = ticket_ok(NULL);
    json_object_object_add(result.data, key, page.items);
    if (page.more)
        ticket_put_number(result.data, "next_after_id", page.last_id);
    return result;
}

static int page_cursor(struct json_object *data)
{
    struct json_object *value;
    if (!json_object_object_get_ex(data, "after_id", &value))
        return 0;
    int id = ticket_id(value);
    return id ? id : -1;
}

static void copy_field(struct json_object *to, const char *key, struct json_object *from, const char *field)
{
    json_object_object_add(to, key, json_object_get(ticket_field(from, field)));
}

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

static int optional_filter(struct json_object *data, const char *key, const char **out)
{
    struct json_object *value;
    *out = NULL;
    if (!json_object_object_get_ex(data, key, &value))
        return 1;
    *out = ticket_text(value);
    return *out != NULL;
}

static bool known_filter(struct json_object *rows, const char *key, const char *filter)
{
    if (!filter)
        return true;
    for (size_t i = 0; i < json_object_array_length(rows); i++) {
        struct json_object *row = json_object_array_get_idx(rows, i);
        if (ticket_case_match(ticket_string(row, key), filter, true))
            return true;
    }
    return false;
}

typedef struct {
    int movie_id;
    const char *genre;
    const char *location;
    const char *date;
    const char *time;
} ShowingFilter;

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
        if ((filter.genre && !ticket_case_match(ticket_string(movie, "genre"), filter.genre, true)) ||
            (filter.location && !ticket_case_match(ticket_string(cinema, "location"), filter.location, true)) ||
            (filter.date && strncmp(start, filter.date, 10)) ||
            (filter.time && strcmp(start + 11, filter.time)))
            continue;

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

TicketResult ticket_add_cinema(TicketSession *session, struct json_object *data)
{
    const char *name = ticket_text(ticket_field(data, "name"));
    const char *location = ticket_text(ticket_field(data, "location"));
    if (!ticket_valid_text(name, 1, 100) || !ticket_valid_text(location, 1, 30))
        return ticket_invalid("Expected a cinema name (1–100 characters) and location (1–30 characters).");

    struct json_object *cinema = json_object_new_object();
    ticket_put_text(cinema, "name", name);
    ticket_put_text(cinema, "location", location);
    int id = ticket_append(session->store, "cinemas", cinema);
    return id ? ticket_created("cinema_id", id) : ticket_store_error();
}

TicketResult ticket_add_theater(TicketSession *session, struct json_object *data)
{
    int cinema_id = ticket_number(data, "cinema_id");
    const char *name = ticket_text(ticket_field(data, "name"));
    int rows = ticket_number(data, "rows"), columns = ticket_number(data, "columns");
    if (!cinema_id || !ticket_valid_text(name, 1, 100) ||
        rows < 1 || rows > 26 || columns < 1 || columns > 20)
        return ticket_invalid("Expected cinema_id, theater name (1–100 characters), 1–26 rows and 1–20 columns.");
    if (!ticket_find(session->store, "cinemas", cinema_id))
        return ticket_error("NOT_FOUND", "Cinema not found.");

    struct json_object *theater = json_object_new_object();
    ticket_put_number(theater, "cinema_id", cinema_id);
    ticket_put_text(theater, "name", name);
    ticket_put_number(theater, "rows", rows);
    ticket_put_number(theater, "columns", columns);
    int id = ticket_append(session->store, "theaters", theater);
    return id ? ticket_created("theater_id", id) : ticket_store_error();
}

TicketResult ticket_add_movie(TicketSession *session, struct json_object *data)
{
    const char *title = ticket_text(ticket_field(data, "title"));
    const char *genre = ticket_text(ticket_field(data, "genre"));
    const char *description = ticket_text(ticket_field(data, "description"));
    int duration = ticket_number(data, "duration");
    if (!ticket_valid_text(title, 1, 100) || !ticket_valid_text(genre, 1, 30) ||
        !ticket_valid_text(description, 0, 500) || duration < 1 || duration > 500)
        return ticket_invalid("Expected title, genre, description, and duration (1–500 minutes).");

    struct json_object *movie = json_object_new_object();
    ticket_put_text(movie, "title", title);
    ticket_put_text(movie, "genre", genre);
    ticket_put_text(movie, "description", description);
    ticket_put_number(movie, "duration", duration);
    int id = ticket_append(session->store, "movies", movie);
    return id ? ticket_created("movie_id", id) : ticket_store_error();
}

static TicketResult check_slot(TicketStore *store, int id, int theater_id, const char *start, int duration)
{
    if (!ticket_find(store, "theaters", theater_id))
        return ticket_error("NOT_FOUND", "Theater not found.");
    int64_t starts = ticket_start_minutes(start);
    if (starts < 0 || duration < 1 || duration > 500)
        return ticket_store_error();

    struct json_object *showings = ticket_rows(store, "showings");
    for (size_t i = 0; i < json_object_array_length(showings); i++) {
        struct json_object *showing = json_object_array_get_idx(showings, i);
        if (ticket_number(showing, "theater_id") != theater_id || ticket_number(showing, "id") == id)
            continue;

        int64_t other_start = ticket_start_minutes(ticket_string(showing, "starts_at"));
        struct json_object *other_movie = ticket_find(store, "movies", ticket_number(showing, "movie_id"));
        int other_duration = ticket_number(other_movie, "duration");
        if (other_start < 0 || other_duration < 1 || other_duration > 500)
            return ticket_store_error();
        if (starts < other_start + other_duration && other_start < starts + duration)
            return ticket_error("SHOWING_CONFLICT", "The theater already has an overlapping showing.");
    }
    return (TicketResult){0};
}

typedef struct {
    int theater_id;
    const char *starts_at;
} ShowingSlot;

TicketResult ticket_add_showing(TicketSession *session, struct json_object *data)
{
    int movie_id = ticket_number(data, "movie_id");
    struct json_object *slots = ticket_field(data, "slots");
    if (!movie_id || !json_object_is_type(slots, json_type_array))
        return ticket_invalid("Expected movie_id and an array of showing slots.");

    size_t count = json_object_array_length(slots);
    if (count < 1 || count > TICKET_BATCH_MAX)
        return ticket_invalid("Supply 1–10 showing slots.");

    ShowingSlot requests[TICKET_BATCH_MAX];
    for (size_t i = 0; i < count; i++) {
        struct json_object *slot = json_object_array_get_idx(slots, i);
        int theater_id = ticket_number(slot, "theater_id");
        const char *start = ticket_text(ticket_field(slot, "starts_at"));
        if (!theater_id || !ticket_valid_start(start))
            return ticket_invalid("Each slot needs theater_id and starts_at (YYYY-MM-DD HH:MM).");
        if (ticket_start_passed(start))
            return ticket_invalid("A showing must start in the future.");
        requests[i] = (ShowingSlot){theater_id, start};
    }

    TicketStore *store = session->store;
    struct json_object *movie = ticket_find(store, "movies", movie_id);
    if (!movie)
        return ticket_error("NOT_FOUND", "Movie not found.");
    int duration = ticket_number(movie, "duration");

    struct json_object *ids = json_object_new_array();
    for (size_t i = 0; i < count; i++) {
        ShowingSlot slot = requests[i];
        TicketResult conflict = check_slot(store, 0, slot.theater_id, slot.starts_at, duration);
        if (conflict.code) {
            json_object_put(ids);
            return conflict;
        }

        struct json_object *showing = json_object_new_object();
        ticket_put_number(showing, "movie_id", movie_id);
        ticket_put_number(showing, "theater_id", slot.theater_id);
        ticket_put_text(showing, "starts_at", slot.starts_at);
        int id = ticket_append(store, "showings", showing);
        if (!id) {
            json_object_put(ids);
            return ticket_store_error();
        }
        json_object_array_add(ids, json_object_new_int(id));
    }

    TicketResult result = ticket_ok(NULL);
    json_object_object_add(result.data, "showing_ids", ids);
    return result;
}

TicketResult ticket_update_showing(TicketSession *session, struct json_object *data)
{
    int id = ticket_number(data, "showing_id");
    struct json_object *theater_value, *start_value;
    int has_theater = json_object_object_get_ex(data, "theater_id", &theater_value);
    int has_start = json_object_object_get_ex(data, "starts_at", &start_value);
    int theater_id = has_theater ? ticket_id(theater_value) : 0;
    const char *start = has_start ? ticket_text(start_value) : NULL;
    if (!id || (!has_theater && !has_start) || (has_theater && !theater_id) ||
        (has_start && !ticket_valid_start(start)))
        return ticket_invalid("Expected showing_id and a new theater_id and/or starts_at.");

    TicketStore *store = session->store;
    struct json_object *showing = ticket_find(store, "showings", id);
    if (!showing)
        return ticket_error("NOT_FOUND", "Showing not found.");

    struct json_object *bookings = ticket_rows(store, "bookings");
    for (size_t i = 0; i < json_object_array_length(bookings); i++) {
        struct json_object *booking = json_object_array_get_idx(bookings, i);
        if (ticket_number(booking, "showing_id") == id && !ticket_booking_cancelled(booking))
            return ticket_error("SHOWING_HAS_BOOKINGS", "A showing with bookings cannot be changed.");
    }

    if (!has_theater)
        theater_id = ticket_number(showing, "theater_id");
    if (!has_start)
        start = ticket_string(showing, "starts_at");
    if (ticket_start_passed(start))
        return ticket_invalid("A showing must start in the future.");
    struct json_object *movie = ticket_find(store, "movies", ticket_number(showing, "movie_id"));
    TicketResult conflict = check_slot(store, id, theater_id, start, ticket_number(movie, "duration"));
    if (conflict.code)
        return conflict;

    if (has_theater)
        ticket_put_number(showing, "theater_id", theater_id);
    if (has_start)
        ticket_put_text(showing, "starts_at", start);
    store->dirty_collection = "showings";

    struct json_object *row = json_object_new_object();
    copy_field(row, "id", showing, "id");
    copy_field(row, "theater_id", showing, "theater_id");
    copy_field(row, "starts_at", showing, "starts_at");
    TicketResult result = ticket_ok(NULL);
    json_object_object_add(result.data, "showing", row);
    return result;
}
