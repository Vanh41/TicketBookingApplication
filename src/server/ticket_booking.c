#include "ticket_server.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static int seat_column(const char *seat)
{
    if (!seat || seat[0] < 'A' || seat[0] > 'Z' || seat[1] < '1' || seat[1] > '9')
        return 0;
    int column = seat[1] - '0';
    if (seat[2] == '\0')
        return column;
    if (seat[2] < '0' || seat[2] > '9' || seat[3] != '\0')
        return 0;
    return column * 10 + seat[2] - '0';
}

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

static int compare_seats(const void *left, const void *right)
{
    return strcmp(ticket_text(*(struct json_object *const *)left),
                  ticket_text(*(struct json_object *const *)right));
}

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

    TicketStore *store = session->store;
    struct json_object *showing = ticket_find(store, "showings", showing_id);
    if (!showing)
        return ticket_error("NOT_FOUND", "Showing not found.");
    int theater_id = ticket_number(showing, "theater_id");
    if (expected_theater &&
        (expected_theater != theater_id || strcmp(expected_start, ticket_string(showing, "starts_at"))))
        return ticket_error("SHOWING_CHANGED", "The showing changed. Open the seat map again before booking.");

    if (ticket_start_passed(ticket_string(showing, "starts_at")))
        return ticket_error("SHOWING_STARTED", "This showing has already started. Choose a later showing.");

    struct json_object *theater = ticket_find(store, "theaters", theater_id);
    int rows = ticket_number(theater, "rows"), columns = ticket_number(theater, "columns");
    if (rows < 1 || rows > 26 || columns < 1 || columns > 20)
        return ticket_store_error();
    for (size_t i = 0; i < count; i++) {
        if (seats[i][0] - 'A' >= rows || seat_column(seats[i]) > columns)
            return ticket_invalid("At least one seat is outside the theater layout.");
    }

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

TicketResult ticket_cancel_booking(TicketSession *session, struct json_object *data)
{
    int booking_id = ticket_number(data, "booking_id");
    if (!booking_id)
        return ticket_invalid("Expected a positive booking_id.");

    TicketStore *store = session->store;
    struct json_object *booking = ticket_find(store, "bookings", booking_id);
    if (!booking || ticket_number(booking, "user_id") != session->user_id)
        return ticket_error("NOT_FOUND", "Booking not found.");
    if (ticket_booking_cancelled(booking))
        return ticket_created("booking_id", booking_id);

    struct json_object *showing = ticket_find(store, "showings", ticket_number(booking, "showing_id"));
    if (!showing)
        return ticket_store_error();

    if (ticket_start_passed(ticket_string(showing, "starts_at")))
        return ticket_error("SHOWING_STARTED", "This showing has already started, so its booking can no longer be cancelled.");

    /* Keep the canceled booking's original room and time even if the showing is edited later. */
    ticket_put_number(booking, "theater_id", ticket_number(showing, "theater_id"));
    ticket_put_text(booking, "starts_at", ticket_string(showing, "starts_at"));
    ticket_put_text(booking, "status", "CANCELLED");
    store->dirty_collection = "bookings";
    return ticket_created("booking_id", booking_id);
}
