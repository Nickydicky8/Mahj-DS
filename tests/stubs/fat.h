#ifndef STUB_FAT_H
#define STUB_FAT_H
#include <stdbool.h>
/* PC stand-in for libnds fat.h: tests choose whether a filesystem exists. */
extern int stub_fat_present;
bool fatInitDefault(void);
#endif
