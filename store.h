#ifndef STORE_H
#define STORE_H

/* The key-value store: the keyspace and all its locking, independent of the
 * commands and the wire protocol. */

int store_init(void);     // create the map; 0 on success, -1 on alloc failure
void store_destroy(void); // destroy the map

void store_set(const char *key, const char *value);
char *store_get(const char *key);  // newly-allocated copy (caller frees), or NULL if absent
int store_delete(const char *key); // number of keys removed (0 or 1)

#endif /* STORE_H */
