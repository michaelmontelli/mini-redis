#ifndef MAP_H
#define MAP_H

/*
 * Opaque key-value store. Callers only ever hold a `map *`; the layout is
 * private to map.c, so the implementation can change without affecting this
 * interface or its callers.
 */
typedef struct map map;

/*
 * Create an empty map. Returns NULL on allocation failure.
 * The caller owns the result and must release it with map_destroy().
 */
map *map_create(void);

/*
 * Destroy a map, freeing every key and value it owns, then the map itself.
 * Safe to call with NULL.
 */
void map_destroy(map *m);

/*
 * Insert `key` with `val`, or overwrite the existing value if `key` is
 * already present. The map stores its own copies of `key` and `val`; the
 * caller keeps ownership of the strings it passed in.
 */
void map_set(map *m, const char *key, const char *val);

/*
 * Look up `key`. Returns a pointer to the stored value, or NULL if the key
 * is not present. The returned string is owned by the map and stays valid
 * until that key is overwritten or the map is destroyed.
 */
const char *map_get(const map *m, const char *key);

/*
 * Delete the entry for `key`. Returns the number of entries removed
 * (1 if the key was present, 0 otherwise).
 */
int map_delete(map *m, const char *key);

#endif /* MAP_H */
