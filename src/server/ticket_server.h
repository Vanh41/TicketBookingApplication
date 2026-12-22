#ifndef TICKET_SERVER_H
#define TICKET_SERVER_H

#include "ticket_protocol.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    struct json_object *root;
    int lock_fd;
    const char *dirty_collection;
} TicketStore;

typedef struct {
    TicketStore *store;
    int user_id;
    uint32_t peer;  /* IPv4 address of the client, used to slow down password guessing. */
} TicketSession;

typedef struct {
    struct json_object *data;
    const char *code;
    char message[160];
} TicketResult;

int ticket_handle_request(TicketSession *session, int fd, const char *line, size_t length);
int ticket_reject_large_request(int fd);
void ticket_reject_busy(int fd);

int ticket_store_open(TicketStore *store, bool create);
TicketResult ticket_store_finish(TicketStore *store, TicketResult result);
TicketResult ticket_store_error(void);
struct json_object *ticket_rows(TicketStore *store, const char *collection);
struct json_object *ticket_find(TicketStore *store, const char *collection, int id);
int ticket_append(TicketStore *store, const char *collection, struct json_object *row);
int ticket_number(struct json_object *object, const char *key);
const char *ticket_string(struct json_object *object, const char *key);
void ticket_put_number(struct json_object *object, const char *key, int number);
void ticket_put_text(struct json_object *object, const char *key, const char *text);

TicketResult ticket_bootstrap_admin(TicketStore *store, const char *username, const char *password);

TicketResult ticket_ok(struct json_object *data);
TicketResult ticket_error(const char *code, const char *message);
TicketResult ticket_invalid(const char *message);
TicketResult ticket_created(const char *key, int id);
bool ticket_case_match(const char *text, const char *query, bool exact);
int ticket_valid_text(const char *text, size_t min, size_t max);
int ticket_valid_date(const char *date);
int ticket_valid_time(const char *time);
int ticket_valid_start(const char *start);
int64_t ticket_start_minutes(const char *start);
bool ticket_start_passed(const char *start);

TicketResult ticket_register(TicketSession *, struct json_object *);
TicketResult ticket_login(TicketSession *, struct json_object *);
TicketResult ticket_logout(TicketSession *, struct json_object *);
TicketResult ticket_create_user(TicketSession *, struct json_object *);
TicketResult ticket_set_role(TicketSession *, struct json_object *);

TicketResult ticket_search(TicketSession *, struct json_object *);
TicketResult ticket_browse(TicketSession *, struct json_object *);
TicketResult ticket_showings(TicketSession *, struct json_object *);
TicketResult ticket_cinemas(TicketSession *, struct json_object *);
TicketResult ticket_theaters(TicketSession *, struct json_object *);
TicketResult ticket_add_cinema(TicketSession *, struct json_object *);
TicketResult ticket_add_theater(TicketSession *, struct json_object *);
TicketResult ticket_add_movie(TicketSession *, struct json_object *);
TicketResult ticket_add_showing(TicketSession *, struct json_object *);
TicketResult ticket_update_showing(TicketSession *, struct json_object *);

TicketResult ticket_get_seats(TicketSession *, struct json_object *);
TicketResult ticket_book(TicketSession *, struct json_object *);
TicketResult ticket_bookings(TicketSession *, struct json_object *);
TicketResult ticket_cancel_booking(TicketSession *, struct json_object *);
bool ticket_booking_cancelled(struct json_object *booking);

void log_activity(const char *message);
void log_record(const char *message);

#endif
