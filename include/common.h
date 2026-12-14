#ifndef COMMON_H
#define COMMON_H

#define SERVER_PORT 3636
#define MAX_CLIENTS 100

/* Read deadlines of a client connection, in seconds. TICKET_IDLE_TIMEOUT and
   TICKET_FRAME_TIMEOUT override them; 0 turns a deadline off. */
#define IDLE_TIMEOUT_SECONDS 1800  /* No new request for 30 minutes. */
#define FRAME_TIMEOUT_SECONDS 30   /* A started request without its LF after 30 s. */

#define DATA_DIR "./data"
#define LOG_FILE DATA_DIR "/server.log"

#endif
