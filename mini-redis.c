#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // POSIX
#include "map.h"

#define DELIMS " \t\r\n" // token separators for a command line

typedef void (*cmd_fn)(char *arg1, char *arg2);
typedef struct {
    const char *name;
    cmd_fn fn;
} cmd;

static map *MAP;

static void cmd_set(char *arg1, char *arg2) {
    map_set(MAP, arg1, arg2);
}

static void cmd_get(char *arg1, char *arg2) {
    (void) arg2; // GET takes a single argument
    const char *val = map_get(MAP, arg1);
    if (val == NULL) {
        printf("ERR: key not found\n");
    } else {
        printf("%s\n", val);
    }
}

static const cmd CMDS[] = {
    { "SET", cmd_set },
    { "GET", cmd_get },
    { NULL, NULL },
};


int main(void) {
    MAP = map_create();
    if (MAP == NULL) {
        fprintf(stderr, "failed to create map\n");
        return 1;
    }

    char *line = NULL;
    size_t linecap = 0;
    ssize_t linelen;
    while ((linelen = getline(&line, &linecap, stdin)) > 0) {
        char *cmd, *arg1, *arg2;
        char *rest;
        cmd = strtok_r(line, DELIMS, &rest);
        arg1 = strtok_r(NULL, DELIMS, &rest);
        arg2 = strtok_r(NULL, DELIMS, &rest);

        if (cmd == NULL) continue;

        for (int i = 0; CMDS[i].name; i++) {
            if (strcasecmp(cmd, CMDS[i].name) == 0) {
                CMDS[i].fn(arg1, arg2);
                goto handled;
            }
        }
        printf("ERR unknown command '%s'\n", cmd);
        handled: ;
    }

    free(line);
    map_destroy(MAP);

    return 0;
}

