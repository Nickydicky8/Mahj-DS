#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1   /* mkdtemp, chdir */
#endif
#include <stdio.h>
#include <stdlib.h>
/* fat.h stand-in: a filesystem is "present" unless a test turns it off. Like
   libfat it makes a private working directory current (a temp folder that is
   removed at exit), so the game's record file never lands in the source tree. */
#include "fat.h"
#include <unistd.h>
int stub_fat_present = 1;
static char stub_fat_dir[64];
static void stub_fat_cleanup(void) {
    static const char *const names[] = {"MahjDS-record.dat", "MahjDS-record.dat.tmp"};
    size_t i;
    if (!stub_fat_dir[0]) return;
    for (i = 0; i < sizeof names / sizeof names[0]; ++i) { char p[128]; snprintf(p, sizeof p, "%s/%s", stub_fat_dir, names[i]); remove(p); }
    rmdir(stub_fat_dir);
}
bool fatInitDefault(void) {
    if (!stub_fat_present) return false;
    if (!stub_fat_dir[0]) {
        snprintf(stub_fat_dir, sizeof stub_fat_dir, "/tmp/mahjds-fat.XXXXXX");
        if (!mkdtemp(stub_fat_dir)) { stub_fat_dir[0] = '\0'; return false; }
        atexit(stub_fat_cleanup);
    }
    return chdir(stub_fat_dir) == 0;
}
