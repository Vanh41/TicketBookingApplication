#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include "common.h"

static void write_log(const char *msg, int console)
{
    static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&log_mutex);
    FILE *f = fopen(LOG_FILE, "a");
    if (f == NULL) {
        perror("Cannot open log file");
        pthread_mutex_unlock(&log_mutex);
        return;
    }

    // Format: YYYY-MM-DD HH:MM:SS
    time_t now = time(NULL);
    struct tm local;
    localtime_r(&now, &local);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &local);

    fprintf(f, "[%s] %s\n", time_str, msg);
    if (console)
        printf("[%s] %s\n", time_str, msg);

    fclose(f);
    pthread_mutex_unlock(&log_mutex);
}

/**
 * @brief Logs a message to the server log file and the server console.
 * @param msg The message string to log.
 */
void log_activity(const char *msg)
{
    write_log(msg, 1);
}

/**
 * @brief Logs a message to the server log file only. Used for the RECV / SEND
 * records, because the console already shows each raw frame (see trace_frame).
 * @param msg The message string to log.
 */
void log_record(const char *msg)
{
    write_log(msg, 0);
}
