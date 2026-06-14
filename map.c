#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"

int map_find(const map *m, const char *key) {
    for (int i = 0; i < MAX_KEYS; i++) {
        if (m->keys[i] != NULL && strcmp(m->keys[i], key) == 0) {
            return i;
        }
    }
    return -1;
}

void map_set(map *m, const char *key, const char *val) {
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

    m->vals[idx] = strdup(val);     // single place that sets the value
}

void map_get(const map *m, const char *key) {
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
