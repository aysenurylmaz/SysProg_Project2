#include "inode_tracker.h"

#include <stdlib.h>
#include <stdint.h>

/*
 * Dynamic (st_dev, st_ino) Inode Set
 * Owner: Member 3 (feature/file-link-ops)
 * 
 */
#define INODE_SET_MIN_CAPACITY 16U
#define INODE_SET_DEFAULT_CAPACITY 64U
 typedef struct {
    dev_t dev;
    ino_t ino;
    unsigned char occupied;
} InodeEntry;

struct InodeSet {
    InodeEntry *entries;
    size_t capacity;
    size_t count;
};

static size_t next_power_of_two(size_t n) {
    size_t cap = INODE_SET_MIN_CAPACITY;
    while (cap < n) {
        if (cap > SIZE_MAX / 2) {
            return 0;
        }
        cap *= 2;
    }
    return cap;
}

static uint64_t mix64(uint64_t x) {
    x ^= x >> 30;
    x *= UINT64_C(0xbf58476d1ce4e5b9);
    x ^= x >> 27;
    x *= UINT64_C(0x94d049bb133111eb);
    x ^= x >> 31;
    return x;
}

static uint64_t hash_dev_ino(dev_t dev, ino_t ino) {
    uint64_t h1 = mix64((uint64_t)dev);
    uint64_t h2 = mix64((uint64_t)ino ^ UINT64_C(0x9e3779b97f4a7c15));
    return mix64(h1 ^ (h2 + UINT64_C(0x9e3779b97f4a7c15) + (h1 << 6) + (h1 >> 2)));
}

static int inode_set_rehash(InodeSet *set, size_t new_capacity) {
    if (new_capacity > SIZE_MAX / sizeof(InodeEntry)) {
        return -1;
    }

    InodeEntry *new_entries = (InodeEntry *)calloc(new_capacity, sizeof(InodeEntry));
    if (!new_entries) {
        return -1;
    }

    size_t mask = new_capacity - 1;
    for (size_t i = 0; i < set->capacity; ++i) {
        if (!set->entries[i].occupied) {
            continue;
        }
        size_t idx = (size_t)(hash_dev_ino(set->entries[i].dev, set->entries[i].ino) & mask);
        while (new_entries[idx].occupied) {
            idx = (idx + 1) & mask;
        }
        new_entries[idx] = set->entries[i];
    }

    free(set->entries);
    set->entries = new_entries;
    set->capacity = new_capacity;
    return 0;
}

InodeSet *inode_set_create(size_t initial_capacity) {
    size_t requested = (initial_capacity > 0) ? initial_capacity : INODE_SET_DEFAULT_CAPACITY;
    size_t cap = next_power_of_two(requested);
    if (cap == 0 || cap > SIZE_MAX / sizeof(InodeEntry)) {
        return NULL;
    }

    InodeSet *set = (InodeSet *)calloc(1, sizeof(InodeSet));
    if (!set) {
        return NULL;
    }

    set->entries = (InodeEntry *)calloc(cap, sizeof(InodeEntry));
    if (!set->entries) {
        free(set);
        return NULL;
    }
    set->capacity = cap;
    set->count = 0;

    return set;
}

int inode_set_add(InodeSet *set, dev_t dev, ino_t ino) {
    if (!set || !set->entries || set->capacity == 0) {
        return -1;
    }
    
    if (set->count >= (set->capacity * 7) / 10) {
        if (set->capacity > SIZE_MAX / 2) {
            return -1;
        }
        if (inode_set_rehash(set, set->capacity * 2) != 0) {
            return -1;
        }
    }

    size_t mask = set->capacity - 1;
    size_t idx = (size_t)(hash_dev_ino(dev, ino) & mask);

    while (set->entries[idx].occupied) {
        if (set->entries[idx].dev == dev && set->entries[idx].ino == ino) {
            return 1;
        }
        idx = (idx + 1) & mask;
    }

    set->entries[idx].dev = dev;
    set->entries[idx].ino = ino;
    set->entries[idx].occupied = 1;
    set->count++;
    return 0;
}

void inode_set_destroy(InodeSet *set) {
    if (!set) {
        return;
    }
    free(set->entries);
    free(set);
}
