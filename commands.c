#include <stdio.h>    // dprintf
#include <stdlib.h>   // free
#include <strings.h>  // strcasecmp (POSIX)
#include "store.h"
#include "commands.h"

typedef void (*cmd_fn)(int out_fd, const char *arg1, const char *arg2);
typedef struct {
    const char *name;
    cmd_fn fn;
} cmd;

static void cmd_set(int out_fd, const char *arg1, const char *arg2) {
    if (arg1 == NULL || arg2 == NULL) {
        dprintf(out_fd, "ERR: SET requires a key and a value\n");
        return;
    }
    store_set(arg1, arg2);
}

static void cmd_get(int out_fd, const char *arg1, const char *arg2) {
    (void) arg2; // GET takes a single argument
    if (arg1 == NULL) {
        dprintf(out_fd, "ERR: GET requires a key\n");
        return;
    }

    char *val_copy = store_get(arg1);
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
    int deleted = store_delete(arg1);
    dprintf(out_fd, "%d\n", deleted);
}

static const cmd CMDS[] = {
    { "SET", cmd_set },
    { "GET", cmd_get },
    { "DEL", cmd_del },
    { NULL, NULL },
};

/* Look up name (case-insensitive) in the command table and run it, writing the
 * reply to out_fd. Unknown commands get an error reply. Assumes name != NULL. */
void command_dispatch(int out_fd, const char *name, const char *arg1, const char *arg2) {
    for (int i = 0; CMDS[i].name; i++) {
        if (strcasecmp(name, CMDS[i].name) == 0) {
            CMDS[i].fn(out_fd, arg1, arg2);
            return;
        }
    }
    dprintf(out_fd, "ERR unknown command '%s'\n", name);
}
