#ifndef WIN68K_COMMAND_H
#define WIN68K_COMMAND_H
/* Split the FAT executable token from the untouched WinMain argument tail.
   The shell and guest loader must agree about where the path ends. */
static const char *command_path(char path[128],const char *line) {
    while(*line==' '||*line=='\t') line++;
    int quoted=*line=='"';
    if(quoted) line++;
    unsigned n=0;
    while(*line&&(quoted?*line!='"':*line!=' '&&*line!='\t')) {
        if(n==127) return 0;
        path[n++]=*line++;
    }
    if(!n||(quoted&&*line!='"')) return 0;
    if(quoted) line++;
    if(*line&&*line!=' '&&*line!='\t') return 0;
    path[n]=0;
    while(*line==' '||*line=='\t') line++;
    return line;
}
#endif
