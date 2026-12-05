#ifndef INODE_TRACKER_H
#define INODE_TRACKER_H

#include <stddef.h>
#include <sys/types.h>

typedef struct InodeSet InodeSet;

/*
 * Creates a dynamically resizable hash set for (st_dev, st_ino) pairs.
 * Returns NULL on allocation failure.
 */
InodeSet *inode_set_create(size_t initial_capacity);

/*
 * Checks whether (dev, ino) is already in the set; inserts it if not.
 * Returns:
 *   1  if (dev, ino) was already present
 *   0  if (dev, ino) was newly inserted
 *  -1  on invalid argument or memory allocation failure
 */
int inode_set_add(InodeSet *set, dev_t dev, ino_t ino);

/*
 * Releases all memory held by the set. Safe to call with NULL.
 */
void inode_set_destroy(InodeSet *set);

#endif /* INODE_TRACKER_H */
