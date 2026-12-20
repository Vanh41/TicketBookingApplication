#include "ticket_server.h"

#include <string.h>
#include <wchar.h>
#include <wctype.h>

static int valid_username(const char *username)
{
    if (!username || strlen(username) < 3 || strlen(username) > 20)
        return 0;
    return username[strspn(username, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")] == '\0';
}

static int valid_password(const char *password)
{
    if (!ticket_valid_text(password, 6, 32))
        return 0;
    mbstate_t state = {0};
    size_t remaining = strlen(password);
    while (remaining) {
        wchar_t character;
        size_t length = mbrtowc(&character, password, remaining, &state);
        if (length == (size_t)-1 || length == (size_t)-2 || !length)
            return 0;
        /* Locale whitespace classes can omit these Unicode whitespace characters. */
        if (iswspace(character) || character == 0x0085 || character == 0x00a0 ||
            character == 0x2007 || character == 0x202f)
            return 0;
        password += length;
        remaining -= length;
    }
    return 1;
}

static int valid_role(const char *role)
{
    return role && (!strcmp(role, "BUYER") || !strcmp(role, "MANAGER") || !strcmp(role, "ADMIN"));
}

static TicketResult user_with_role(int user_id, const char *role)
{
    TicketResult result = ticket_created("user_id", user_id);
    json_object_object_add(result.data, "role", json_object_new_string(role));
    return result;
}

static struct json_object *find_username(TicketStore *store, const char *username)
{
    struct json_object *users = ticket_rows(store, "users");
    size_t count = json_object_array_length(users);
    for (size_t i = 0; i < count; i++) {
        struct json_object *user = json_object_array_get_idx(users, i);
        if (!strcmp(username, ticket_string(user, "username")))
            return user;
    }
    return NULL;
}

static int count_admins(TicketStore *store)
{
    int admins = 0;
    struct json_object *users = ticket_rows(store, "users");
    size_t count = json_object_array_length(users);
    for (size_t i = 0; i < count; i++) {
        if (!strcmp(ticket_string(json_object_array_get_idx(users, i), "role"), "ADMIN"))
            admins++;
    }
    return admins;
}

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

TicketResult ticket_bootstrap_admin(TicketStore *store, const char *username, const char *password)
{
    if (count_admins(store))
        return ticket_ok(NULL);
    return insert_user(store, username, password, "ADMIN");
}

TicketResult ticket_register(TicketSession *session, struct json_object *data)
{
    return insert_user(session->store, ticket_text(ticket_field(data, "username")),
                       ticket_text(ticket_field(data, "password")), "BUYER");
}

TicketResult ticket_create_user(TicketSession *session, struct json_object *data)
{
    return insert_user(session->store, ticket_text(ticket_field(data, "username")),
                       ticket_text(ticket_field(data, "password")),
                       ticket_text(ticket_field(data, "role")));
}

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

TicketResult ticket_logout(TicketSession *session, struct json_object *data)
{
    (void)data;
    session->user_id = 0;
    return ticket_ok(NULL);
}

TicketResult ticket_set_role(TicketSession *session, struct json_object *data)
{
    int id = ticket_id(ticket_field(data, "user_id"));
    const char *role = ticket_text(ticket_field(data, "new_role"));
    if (!id || !valid_role(role))
        return ticket_invalid("Expected user_id and new_role (BUYER, MANAGER, or ADMIN).");

    TicketStore *store = session->store;
    struct json_object *user = ticket_find(store, "users", id);
    if (!user)
        return ticket_error("NOT_FOUND", "User not found.");
    const char *current_role = ticket_string(user, "role");
    if (!strcmp(current_role, "ADMIN") && strcmp(role, "ADMIN") && count_admins(store) == 1)
        return ticket_error("PERMISSION_DENIED", "At least one admin account must remain.");

    if (strcmp(current_role, role)) {
        ticket_put_text(user, "role", role);
        store->dirty_collection = "users";
    }
    return user_with_role(id, role);
}
