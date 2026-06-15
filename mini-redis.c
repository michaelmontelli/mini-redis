#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // POSIX
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdint.h>
#include "map.h"

#define DELIMS " \t\r\n" // token separators for a command line
#define CONN_BUF_CAPACITY 4096
#define REDIS_PORT 6379       // Redis's default port (antirez: "MERZ" on a phone keypad)
#define LISTEN_BACKLOG 16     // max completed connections queued awaiting accept()

typedef void (*cmd_fn)(int out_fd, const char *arg1, const char *arg2);
typedef struct {
    const char *name;
    cmd_fn fn;
} cmd;

static map *MAP;
static pthread_mutex_t map_lock = PTHREAD_MUTEX_INITIALIZER; // guards all access to MAP

static void cmd_set(int out_fd, const char *arg1, const char *arg2) {
    if (arg1 == NULL || arg2 == NULL) {
        dprintf(out_fd, "ERR: SET requires a key and a value\n");
        return;
    }
    pthread_mutex_lock(&map_lock);
    map_set(MAP, arg1, arg2);
    pthread_mutex_unlock(&map_lock);
}

static void cmd_get(int out_fd, const char *arg1, const char *arg2) {
    (void) arg2; // GET takes a single argument
    if (arg1 == NULL) {
        dprintf(out_fd, "ERR: GET requires a key\n");
        return;
    }

    char *val_copy = NULL;
    pthread_mutex_lock(&map_lock);
    {
        // SCOPE TO MAKE SURE WE DON'T USE VAL OUTSIDE OF VALID SCOPE
        const char *val = map_get(MAP, arg1); // pointer into the map; valid only while locked
        if (val != NULL) val_copy = strdup(val);
    }
    pthread_mutex_unlock(&map_lock);

    if (val_copy == NULL) {
        dprintf(out_fd, "ERR: key not found\n");
    } else {
        dprintf(out_fd, "%s\n", val_copy);
        free(val_copy); // Important to free
    }
}

static void cmd_del(int out_fd, const char *arg1, const char *arg2) {
    (void) arg2; // DEL takes a single argument
    if (arg1 == NULL) {
        dprintf(out_fd, "ERR: DEL requires a key\n");
        return;
    }
    pthread_mutex_lock(&map_lock);
    int deleted = map_delete(MAP, arg1);
    pthread_mutex_unlock(&map_lock);

    dprintf(out_fd, "%d\n", deleted);
}

static const cmd CMDS[] = {
    { "SET", cmd_set },
    { "GET", cmd_get },
    { "DEL", cmd_del },
    { NULL, NULL },
};


/* Read commands from in_fd, write replies to out_fd, until EOF or error.
 * buf/len are local, so every call frames its own stream independently */
static void serve_connection(int in_fd, int out_fd) {
    char buf[CONN_BUF_CAPACITY];
    size_t len = 0;
    for (;;) {
        ssize_t nbytes = read(in_fd, buf + len, sizeof(buf) - len);
        if (nbytes == 0) break; // EOF
        if (nbytes == -1) {
            if (errno == EINTR) continue; // interrupted by a signal: retry
            break;                        // unrecoverable error
        }
        len += nbytes;

        // drain every complete line currently in the buffer
        char *nl;
        while ((nl = memchr(buf, '\n', len)) != NULL) {
            *nl = '\0'; // terminate the line at the newline

            // tokenize the line in place and dispatch it
            char *rest;
            char *cmd  = strtok_r(buf, DELIMS, &rest);
            char *arg1 = strtok_r(NULL, DELIMS, &rest);
            char *arg2 = strtok_r(NULL, DELIMS, &rest);
            if (cmd != NULL) {
                int matched = 0;
                for (int i = 0; CMDS[i].name; i++) {
                    if (strcasecmp(cmd, CMDS[i].name) == 0) {
                        CMDS[i].fn(out_fd, arg1, arg2);
                        matched = 1;
                        break;
                    }
                }
                if (!matched) dprintf(out_fd, "ERR unknown command '%s'\n", cmd);
            }

            size_t consumed = (nl - buf) + 1; // include the '\n'

            // Not strcpy, since we don't care about null-termination here
            // Not memcpy, since the memory regions overlap and memcpy has additional optimization that requires non-overlap
            // Memcpy would have undefined behavior
            memmove(buf, buf + consumed, len - consumed);
            len -= consumed;
        }

        if (len == sizeof(buf)) break; // line longer than the buffer (stdin: unrecoverable)
    }
}

static void *request_thread(void *arg) {
    int fd = (int)(intptr_t)arg;
    serve_connection(fd, fd);
    close(fd);
    return NULL;
}

int main(int argc, char **argv) {
    int repl_mode = (argc > 1 && strcmp(argv[1], "--repl") == 0);

    MAP = map_create();
    if (MAP == NULL) {
        fprintf(stderr, "failed to create map\n");
        return 1;
    }

    signal(SIGPIPE, SIG_IGN); // writing to a closed connection should fail, not kill us. SIG_IGN = signal ignore

    if (repl_mode) {
        serve_connection(STDIN_FILENO, STDOUT_FILENO);
    } else {
        int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
        if (listen_fd == -1) {
            perror("socket");
            return 1;
        }

        int yes = 1;
        setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)); // SO stands for Socket Option, SOL Socket Option Level

        struct sockaddr_in addr; // specific struct for internet, `in`, implementation of generic struct sockaddr
        memset(&addr, 0, sizeof addr); // Memset to zero to ensure fields that aren't set are 0
        addr.sin_family = AF_INET;
        addr.sin_port   = htons(REDIS_PORT); // short in C is 2 bytes
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // Loopback is special address that always means "this machine", 127.0.0.1 — localhost ONLY
        if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) == -1) {
            perror("bind");
            return 1;
        }
        if (listen(listen_fd, LISTEN_BACKLOG) == -1) {  // backlog = queue depth for pending connections
            perror("listen");
            return 1;
        }

        for (;;) {
            int client_fd = accept(listen_fd, NULL, NULL); // The two nulls are out params for the connected address, the address struct and its length
            if (client_fd == -1) {
                perror("accept");
                continue;
            }

            pthread_t t;
            if (pthread_create(&t, NULL, request_thread, (void *)(intptr_t)client_fd) != 0) {
                close(client_fd);
                continue;
            }
            pthread_detach(t); // Fire and forget, let OS cleanup thread
        }
        close(listen_fd);
    }

    map_destroy(MAP);

    return 0;
}

