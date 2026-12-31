#ifndef WIN68K_FS_H
#define WIN68K_FS_H
#include <stdint.h>
enum { FLOPPY, EXCHANGE, SYSTEM, MAC, MAX_FILES=128, MAX_DEPTH=8 };
typedef struct {
    char name[32];
    uint32_t id,size,resource;
    uint16_t date,time;
    uint8_t folder,finder[32],extents[24];
} Entry;
typedef struct {
    int drive,format;
    uint32_t start,length,unit,base,root,rootlen,clusters,table,blocks;
    uint8_t catalog[12],fat[16384];
    uint32_t leaf,nodes;
    int writable;
} Volume;
typedef struct {
    Volume *vol;
    Entry item;
    uint32_t pos;
    int fork;
} File;
int ram_mode(void);
int eject_floppy(void);
int disk_io(int device,uint32_t sector,uint8_t *data,int writing);
int mount(Volume *,int drive);
int fat_room(Volume *,unsigned);
int list(Volume *,uint32_t folder,Entry *items); /* folder 0 means root */
int open_file(File *,Volume *,const Entry *,int fork);
int seek_file(File *,uint32_t);
int read_file(File *,uint8_t *,unsigned);
void close_file(File *);
const char *copy_file(Volume *,const Entry *,Volume *,const char *);
const char *save_bitmap(Volume *,const char *,const uint8_t *,unsigned);
const char *save_text(Volume *,const char *,const uint8_t *,unsigned,int);
int profiles(Volume *,uint8_t data[7][3072],unsigned changes,unsigned visible);
int compare(const char *,const char *);
char upper(char);
#endif
