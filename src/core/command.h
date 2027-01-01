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
/* WinExec supplies .EXE when the last component has no suffix.
   Keep this separate from the general DOS/desktop token parser. */
static inline const char *launch_path(char path[128],const char *line) {
    const char *tail=command_path(path,line);
    if(!tail) return 0;
    unsigned i=0,first=0,dot=0;
    for(;path[i];i++) {
        if(path[i]==':'||path[i]=='\\'||path[i]=='/') {first=i+1;dot=0;}
        if(path[i]=='.') dot=1;
    }
    if(first==i||(!dot&&i>123)) return 0;
    if(!dot) {
        path[i++]='.';path[i++]='E';path[i++]='X';path[i++]='E';path[i]=0;
    }
    return tail;
}
#endif
