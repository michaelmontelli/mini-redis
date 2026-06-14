#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // POSIX
#include "map.h"

#define DELIMS " \t\r\n" // token separators for a command line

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

