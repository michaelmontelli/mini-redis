#ifndef MAP_H
#define MAP_H

#define MAX_KEYS 512

typedef struct {
    char *keys[MAX_KEYS];
    char *vals[MAX_KEYS];
} map;

/* Returns the index of `key`, or -1 if it is not present. */
int  map_find(const map *m, const char *key);

/* Associates `key: value` in `map` */
void map_set(map *m, const char *key, const char *val);

/* Retrieves the value associated with key */
void map_get(const map *m, const char *key);

#endif // MAP_H
