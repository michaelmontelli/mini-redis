#include <string.h>   // strdup
#include <pthread.h>  // mutex
#include "map.h"
#include "store.h"

static map *MAP;
static pthread_mutex_t map_lock = PTHREAD_MUTEX_INITIALIZER; // guards all access to MAP

int store_init(void) {
    MAP = map_create();
    return MAP ? 0 : -1;
}

void store_destroy(void) {
    map_destroy(MAP);
}

void store_set(const char *key, const char *value) {
    pthread_mutex_lock(&map_lock);
    map_set(MAP, key, value);
    pthread_mutex_unlock(&map_lock);
}

/* Returns a newly-allocated copy of the value (caller frees), or NULL if absent.
 * The copy is made under the lock, so it stays valid after we unlock. */
char *store_get(const char *key) {
    char *val_copy = NULL;
    pthread_mutex_lock(&map_lock);
    {
        // SCOPE TO MAKE SURE WE DON'T USE VAL OUTSIDE OF VALID SCOPE
        const char *val = map_get(MAP, key); // pointer into the map; valid only while locked
        if (val != NULL) val_copy = strdup(val);
    }
    pthread_mutex_unlock(&map_lock);
    return val_copy;
}

int store_delete(const char *key) {
    pthread_mutex_lock(&map_lock);
    int deleted = map_delete(MAP, key);
    pthread_mutex_unlock(&map_lock);
    return deleted;
}
