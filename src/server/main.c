#include "ticket_server.h"

#include "common.h"

#include <arpa/inet.h>
#include <errno.h>
#include <locale.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static atomic_int active_clients;
static int idle_timeout_ms = IDLE_TIMEOUT_SECONDS * 1000;
static int frame_timeout_ms = FRAME_TIMEOUT_SECONDS * 1000;

static void *client_worker(void *argument)
{
    TicketStream stream = {
        .fd = *(int *)argument,
        .idle_timeout_ms = idle_timeout_ms,
        .frame_timeout_ms = frame_timeout_ms,
    };
    free(argument);

    TicketSession session = {0};
    int fd = stream.fd;
    struct sockaddr_in peer = {0};
    socklen_t peer_length = sizeof(peer);
    if (getpeername(fd, (struct sockaddr *)&peer, &peer_length) == 0)
        session.peer = peer.sin_addr.s_addr;

    /* A client that stops reading fills the socket buffer; give up on it instead of
       blocking this worker in send() forever. */
    struct timeval send_timeout = {.tv_sec = frame_timeout_ms / 1000};
    if (setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout)) != 0)
        perror("setsockopt SO_SNDTIMEO");

    char line[TICKET_MESSAGE_MAX];
    size_t length;
    for (;;) {
        int status = ticket_read_line(&stream, line, &length);
        if (status == TICKET_READ_IDLE_TIMEOUT || status == TICKET_READ_FRAME_TIMEOUT) {
            /* The protocol has no server-initiated message, so the server only
               records the reason and closes the connection. */
            char message[96];
            snprintf(message, sizeof(message), "TIMEOUT fd=%d %s", fd,
                     status == TICKET_READ_IDLE_TIMEOUT ? "idle session" : "incomplete request");
            log_activity(message);
            break;
        }
        if (status == TICKET_READ_CLOSED || status == TICKET_READ_FAILED)
            break;
        int sent = status == TICKET_READ_TOO_LARGE
            ? ticket_reject_large_request(fd)
            : ticket_handle_request(&session, fd, line, length);
        if (sent != 0)
            break;
    }

    char message[64];
    snprintf(message, sizeof(message), "DISCONNECT fd=%d", fd);
    log_activity(message);
    close(fd);
    atomic_fetch_sub(&active_clients, 1);
    return NULL;
}

static int initialize_admin(const char *username)
{
    log_activity("INIT_ADMIN status=STARTED");
    const char *password = getenv("TICKET_ADMIN_PASSWORD");
    if (!password)
        password = getpass("Initial admin password: ");

    TicketStore store;
    TicketResult result = ticket_store_error();
    if (ticket_store_open(&store, true) == 0)
        result = ticket_store_finish(&store, ticket_bootstrap_admin(&store, username, password));
    int user_id = ticket_id(ticket_field(result.data, "user_id"));
    char message[128];
    if (result.code) {
        snprintf(message, sizeof(message), "INIT_ADMIN status=ERROR code=%s", result.code);
        fprintf(stderr, "Admin setup: %s\n", result.message);
    } else if (user_id) {
        snprintf(message, sizeof(message), "INIT_ADMIN status=CREATED user_id=%d username=%s", user_id, username);
    } else {
        snprintf(message, sizeof(message), "INIT_ADMIN status=ALREADY_CONFIGURED");
    }
    log_activity(message);
    json_object_put(result.data);
    if (result.code)
        return -1;

    puts("An admin account is configured.");
    return 0;
}

static int serve(int port)
{
    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        perror("socket");
        return 1;
    }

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

    char message[96];
    snprintf(message, sizeof(message), "Ticket server listening on TCP port %d", port);
    log_activity(message);
    for (;;) {
        struct sockaddr_in peer;
        socklen_t peer_length = sizeof(peer);
        int fd = accept(listener, (struct sockaddr *)&peer, &peer_length);
        if (fd < 0) {
            int error = errno;
            if (error == EINTR)
                continue;
            /* Only a broken listening socket stops the server. accept(2) can also fail
               for one client (ECONNABORTED, EPROTO, network errors) or while the process
               is out of descriptors or memory; the next connection may still succeed. */
            if (error == EBADF || error == EINVAL || error == ENOTSOCK || error == EFAULT) {
                perror("accept");
                break;
            }
            /* Out of descriptors the log file cannot be opened either, so also use stderr. */
            fprintf(stderr, "accept: %s\n", strerror(error));
            snprintf(message, sizeof(message), "ACCEPT_FAILED %s", strerror(error));
            log_activity(message);
            if (error == EMFILE || error == ENFILE || error == ENOBUFS || error == ENOMEM) {
                /* The pending connection stays queued; wait for a worker to free a
                   descriptor instead of retrying in a busy loop. */
                struct timespec pause = {.tv_sec = 0, .tv_nsec = 100 * 1000 * 1000};
                nanosleep(&pause, NULL);
            }
            continue;
        }

        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        if (atomic_load(&active_clients) >= MAX_CLIENTS) {
            snprintf(message, sizeof(message), "REFUSED fd=%d peer=%s limit=%d", fd, ip, MAX_CLIENTS);
            log_activity(message);
            /* The send buffer of a new socket is empty, so this short frame cannot block accept(). */
            ticket_reject_busy(fd);
            shutdown(fd, SHUT_WR);
            close(fd);
            continue;
        }

        int *argument = malloc(sizeof(*argument));
        if (!argument) {
            close(fd);
            continue;
        }
        *argument = fd;
        snprintf(message, sizeof(message), "CONNECT fd=%d peer=%s", fd, ip);
        log_activity(message);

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
    }

    close(listener);
    return 1;
}

/* Reads a timeout in whole seconds (0–86400) from the environment into *milliseconds.
   Keeps the default when the variable is unset. Returns -1 for an invalid value. */
static int read_timeout(const char *name, int *milliseconds)
{
    const char *value = getenv(name);
    if (!value)
        return 0;
    char *end;
    errno = 0;
    long seconds = strtol(value, &end, 10);
    if (!*value || *end || errno || seconds < 0 || seconds > 86400) {
        fprintf(stderr, "%s must be a number of seconds from 0 to 86400.\n", name);
        return -1;
    }
    *milliseconds = (int)seconds * 1000;
    return 0;
}

int main(int argc, char **argv)
{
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
    if (read_timeout("TICKET_IDLE_TIMEOUT", &idle_timeout_ms) != 0 ||
        read_timeout("TICKET_FRAME_TIMEOUT", &frame_timeout_ms) != 0)
        return 1;

    if (!setlocale(LC_CTYPE, "C.UTF-8") && !setlocale(LC_CTYPE, "en_US.UTF-8"))
        setlocale(LC_CTYPE, "");
    signal(SIGPIPE, SIG_IGN);
    umask(0077);
    setvbuf(stdout, NULL, _IOLBF, 0);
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
}
