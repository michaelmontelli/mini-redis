#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"

/* Map will internally be an array of even power size, storing pointer to a linked list of map entries. We determine the array index of a map entry by hashing the key mod num buckets. 
 *
 * When we reach a load factor (say when number of elements / num buckets is 75%), we will double the size of the map and rehash the keys in the map. Since this happens infrequently, the map will be O(1) on set (amortized) and O(1) on get.
 *
 */

#define INITIAL_NUM_BUCKETS 16
#define LOAD_FACTOR_THRESHOLD 0.75

// IMPORTANT: Need to write map_entry as struct name to be able to refer to it inside
typedef struct map_entry {
    char *key;
    char *val;
    struct map_entry *next;
} map_entry;

struct map {
    int nbuckets;
    int size;
    /* Array of pointers to linked list. Initial size is INITIAL_NUM_BUCKETS */
    map_entry **buckets;
};

map *map_create(void) {
    map *m = malloc(sizeof(*m));
    if (m == NULL) return NULL;

    // calloc allocates memory and initializes to zero, what does c stand for??
    map_entry **b = calloc(INITIAL_NUM_BUCKETS, sizeof(*b));
    if (b == NULL) {
        free(m); // don't leak the header if the bucket array fails
        return NULL;
    }

    m->buckets = b;
    m->nbuckets = INITIAL_NUM_BUCKETS;
    m->size = 0;

    return m;
}

static void free_bucket_chain(map_entry *e) {
    map_entry *next;
    while (e != NULL) {
        free(e->key);
        free(e->val);
        next = e->next;
        free(e);
        e = next;
    }
}

void map_destroy(map *m) {
    if (m == NULL) return; // contract: safe to call with NULL

    for (
        map_entry **curr = m->buckets;
        curr < m->buckets + m->nbuckets;
        curr++) {
        free_bucket_chain(*curr);
    }
    free(m->buckets);
    free(m);
}

static double calc_load_factor(map *m) {
    // Don't forget cast to double
    return (double) m->size / m->nbuckets;
}

static unsigned long hash(const char *s) {
    unsigned long h = 0;
    while (*s) {
        h = 31u * h + (unsigned char) *s;
        s++;
    }

    return h;
}
 
static int get_bucket_index(const char *key, int nbuckets) {
    return hash(key) % nbuckets;
}

static map_entry *find_entry(const map *m, const char *key) {
    int bucket_idx = get_bucket_index(key, m->nbuckets);

    map_entry *e = m->buckets[bucket_idx];
    while (e != NULL) {
        if (strcmp(e->key, key) == 0) return e;

        e = e->next;
    }

    return NULL;
}

static void map_resize(map *m) {
    int new_nbuckets = 2 * m->nbuckets;
    map_entry **new_buckets = calloc(new_nbuckets, sizeof(*new_buckets));
    if (new_buckets == NULL) return;

    for (
        map_entry **curr_bucket = m->buckets;
        curr_bucket < m->buckets + m->nbuckets;
        curr_bucket++) {

        map_entry *e = *curr_bucket;
        map_entry *next;
        while (e != NULL) {
            // Tricky, focus to make sure to not lose data
            next = e->next;

            int idx = get_bucket_index(e->key, new_nbuckets);
            e->next = new_buckets[idx];
            new_buckets[idx] = e;

            e = next;
        }
    }

    free(m->buckets);
    m->buckets = new_buckets;
    m->nbuckets = new_nbuckets;
}

/*
 * NOTE: strdup() can fail (returns NULL on allocation failure). We ignore that
 * for now -- a failed copy would store a NULL key/value. Revisit if map_set
 * ever needs to report failure to the caller.
 */
void map_set(map *m, const char *key, const char *val) {
    map_entry *e = find_entry(m, key);
    if (e != NULL) {
        free(e->val);
        e->val = strdup(val);
        return;
    }

    // Resize before inserting new entry if needed
    if (calc_load_factor(m) >= LOAD_FACTOR_THRESHOLD) {
        map_resize(m);
    }

    e = malloc(sizeof(*e));
    if (e == NULL) return;

    e->key = strdup(key);
    e->val = strdup(val);

    int bucket_idx = get_bucket_index(key, m->nbuckets);
    e->next = m->buckets[bucket_idx];
    m->buckets[bucket_idx] = e;
    m->size++;
}

const char *map_get(const map *m, const char *key) {
    map_entry *e = find_entry(m, key);
    return e ? e->val : NULL;
}


int map_delete(map *m, const char *key) {
    int bucket_idx = get_bucket_index(key, m->nbuckets);

    map_entry *prev = NULL;
    map_entry *e = m->buckets[bucket_idx];
    while (e != NULL) {
        if (strcmp(e->key, key) == 0) {
            free(e->key);
            free(e->val);
            if (prev != NULL) {
                prev->next = e->next;
            } else {
                m->buckets[bucket_idx] = e->next;
            }
            free(e);

            m->size--;

            return 1; // one entry removed
        }

        prev = e;
        e = e->next;
    }

    return 0; // key not found
}

#ifdef MAP_TEST
int main(void) {
    map *m = map_create();
    if (m == NULL) {
        fprintf(stderr, "create failed\n");
        return 1;
    }

    enum { N = 10000 };
    char key[32], val[32];
    int ok = 1;

    // Insert N distinct keys -- forces ~10 resizes from INITIAL_NUM_BUCKETS
    for (int i = 0; i < N; i++) {
        snprintf(key, sizeof key, "key%d", i);
        snprintf(val, sizeof val, "val%d", i);
        map_set(m, key, val);
    }

    // Every key must read back its value after all the rehashes
    for (int i = 0; i < N; i++) {
        snprintf(key, sizeof key, "key%d", i);
        snprintf(val, sizeof val, "val%d", i);
        const char *got = map_get(m, key);
        if (got == NULL || strcmp(got, val) != 0) {
            printf("FAIL get %s -> %s (want %s)\n", key, got ? got : "(null)", val);
            ok = 0;
        }
    }

    // Overwrite must replace, not duplicate
    map_set(m, "key0", "OVERWRITTEN");
    if (strcmp(map_get(m, "key0"), "OVERWRITTEN") != 0) {
        printf("FAIL overwrite\n");
        ok = 0;
    }

    // Missing key -> NULL
    if (map_get(m, "nope") != NULL) {
        printf("FAIL missing\n");
        ok = 0;
    }

    printf("%s (%d keys)\n", ok ? "ALL PASS" : "FAILURES", N);

    map_destroy(m);
    map_destroy(NULL); // exercise the NULL guard
    return ok ? 0 : 1;
}
#endif // MAP_TEST

