#ifndef FILE_OPS_H
#define FILE_OPS_H

/* Built-in file and link commands (Section 4.5). Return 0 on success, non-zero on error. */
int cmd_mylink(int argc, char **argv);     /* mylink source target       */
int cmd_mysymlink(int argc, char **argv);  /* mysymlink target link_name */
int cmd_myreadlink(int argc, char **argv); /* myreadlink link_name       */
int cmd_mychmod(int argc, char **argv);    /* mychmod mode file          */
int cmd_myumask(int argc, char **argv);    /* myumask mask               */
int cmd_myunlink(int argc, char **argv);   /* myunlink file              */

#endif /* FILE_OPS_H */
