#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h> // POSIX

#define MAX_KEYS 512
#define DELIMS " \t\r\n" // token separators for a command line

typedef void (*cmd_fn)(char *arg1, char *arg2);
typedef struct {
    const char *name;
    cmd_fn fn;
} cmd;

typedef struct {
    char *keys[MAX_KEYS];
    char *vals[MAX_KEYS];
} map;

// Returns the index of `key`, or -1 if it is not present.
int map_find(map *m, const char *key) {
    for (int i = 0; i < MAX_KEYS; i++) {
        if (m->keys[i] != NULL && strcmp(m->keys[i], key) == 0) {
            return i;
        }
    }
    return -1;
}

void map_set(map *m, char *key, char *val) {
    if (key == NULL || val == NULL) {
        printf("ERR: wrong number of arguments\n");
        return;
    }

    int idx = map_find(m, key);
    if (idx >= 0) {                 // key exists: free old value, reuse the slot
        free(m->vals[idx]);
    } else {                        // new key: claim a free slot and store the key
        for (idx = 0; idx < MAX_KEYS; idx++) {
            if (m->keys[idx] == NULL) break;
        }
        if (idx == MAX_KEYS) {
            printf("ERR: no space\n");
            return;
        }
        m->keys[idx] = strdup(key);
    }

    m->vals[idx] = strdup(val);
}

void map_get(map *m, char *key) {
    if (key == NULL) {
        printf("ERR: wrong number of arguments\n");
        return;
    }

    int idx = map_find(m, key);
    if (idx < 0) {
        printf("ERR: key not found\n");
        return;
    }

    printf("%s: %s\n", m->keys[idx], m->vals[idx]);
}

static map MAP;

static void cmd_set(char *arg1, char *arg2) {
    map_set(&MAP, arg1, arg2);
}

static void cmd_get(char *arg1, char *arg2) {
    (void) arg2; // GET takes a single argument
    map_get(&MAP, arg1);
}

static const cmd CMDS[] = {
    { "SET", cmd_set },
    { "GET", cmd_get },
    { NULL, NULL },
};


int main(void) {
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

    return 0;
}

