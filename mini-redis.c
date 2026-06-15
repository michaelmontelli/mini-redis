#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // POSIX
#include <unistd.h>
#include <errno.h>
#include "map.h"

#define DELIMS " \t\r\n" // token separators for a command line
#define CONN_BUF_CAPACITY 4096

typedef void (*cmd_fn)(const char *arg1, const char *arg2);
typedef struct {
    const char *name;
    cmd_fn fn;
} cmd;

static map *MAP;

static void cmd_set(const char *arg1, const char *arg2) {
    if (arg1 == NULL || arg2 == NULL) {
        printf("ERR: SET requires a key and a value\n");
        return;
    }
    map_set(MAP, arg1, arg2);
}

static void cmd_get(const char *arg1, const char *arg2) {
    (void) arg2; // GET takes a single argument
    if (arg1 == NULL) {
        printf("ERR: GET requires a key\n");
        return;
    }
    const char *val = map_get(MAP, arg1);
    if (val == NULL) {
        printf("ERR: key not found\n");
    } else {
        printf("%s\n", val);
    }
}

static void cmd_del(const char *arg1, const char *arg2) {
    (void) arg2; // DEL takes a single argument
    if (arg1 == NULL) {
        printf("ERR: DEL requires a key\n");
        return;
    }
    int deleted = map_delete(MAP, arg1);
    printf("%d\n", deleted);
}

static const cmd CMDS[] = {
    { "SET", cmd_set },
    { "GET", cmd_get },
    { "DEL", cmd_del },
    { NULL, NULL },
};



int main(void) {
    MAP = map_create();
    if (MAP == NULL) {
        fprintf(stderr, "failed to create map\n");
        return 1;
    }

    char buf[CONN_BUF_CAPACITY];
    size_t len = 0;
    for (;;) {
        ssize_t nbytes = read(STDIN_FILENO, buf + len, sizeof(buf) - len);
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
                        CMDS[i].fn(arg1, arg2);
                        matched = 1;
                        break;
                    }
                }
                if (!matched) printf("ERR unknown command '%s'\n", cmd);
            }

            size_t consumed = (nl - buf) + 1; // include the '\n'
            memmove(buf, buf + consumed, len - consumed);
            len -= consumed;
        }

        if (len == sizeof(buf)) break; // line longer than the buffer (stdin: unrecoverable)
    }

    map_destroy(MAP);

    return 0;
}

