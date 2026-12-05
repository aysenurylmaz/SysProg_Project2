#include "inode_tracker.h"

#include <stdlib.h>

/*
 * Dynamic (st_dev, st_ino) Inode Set
 * Owner: Member 3 (feature/file-link-ops)
 *
 * TODO Checklist (Section 4.4 - Inode Tracking):
 *  - Implement hash table storing (dev_t dev, ino_t ino) pairs with dynamic rehashing
 *  - inode_set_create(): allocate struct and initial bucket array
 *  - inode_set_add(): return 1 if (dev, ino) already exists, 0 if inserted, -1 on error
 *  - inode_set_destroy(): free all allocated memory cleanly
 */

struct InodeSet {
    size_t capacity;
    size_t count;
};

InodeSet *inode_set_create(size_t initial_capacity) {
    InodeSet *set = (InodeSet *)calloc(1, sizeof(InodeSet));
    if (!set) {
        return NULL;
    }
    set->capacity = initial_capacity > 0 ? initial_capacity : 64;
    set->count = 0;
    /* TODO(Member 3): Allocate hash table buckets. */
    return set;
}

int inode_set_add(InodeSet *set, dev_t dev, ino_t ino) {
    if (!set) {
        return -1;
    }
    (void)dev;
    (void)ino;
    /* TODO(Member 3): Lookup and insert (dev, ino) pair with dynamic resize. */
    return 0;
}

void inode_set_destroy(InodeSet *set) {
    if (!set) {
        return;
    }
    /* TODO(Member 3): Free bucket storage before freeing set. */
    free(set);
}
