#ifndef WIN68K_NE_H
#define WIN68K_NE_H
#include <stdint.h>
/* Import rights are local to one image. Raw ordinals need not be dense. */
enum { NE_LIMIT=1024 };
typedef struct { uint8_t bit[NE_LIMIT/8]; } NEImports;
static inline int ne_bound(const NEImports *m,unsigned id) {
    return id<NE_LIMIT && (m->bit[id>>3]>>(id&7)&1);
}
static inline int ne_bind(NEImports *m,unsigned id) {
    if(id>=NE_LIMIT) return 0;
    m->bit[id>>3]|=1u<<(id&7);
    return 1;
}
enum { NE_SEGMENTS=128, NE_BLOCKS=48, NE_GLOBALS=128, NE_RES=512, NE_FLAGS=0x12, NE_GATE=0xffff, NE_RETURN=0xfffe, NE_DLL_INIT=0xfffd, NE_EVENTS=8 };
enum { GET_VERSION,WAIT_EVENT,GET_MODULE,LENGTH,INIT_TASK,MESSAGE_BOX,INIT_APP,
       POST_QUIT,BEGIN_PAINT,END_PAINT,CREATE,SHOW,REGISTER,DEFAULT_PROC,
       GET_MESSAGE,TRANSLATE,DISPATCH,INVALIDATE,CURSOR,FORMAT,TEXT_OUT,
       W_LOCALALLOC,
       W_LOCALREALLOC,
       W_LOCALFREE,
       W_LOCALLOCK,
       W_LOCALUNLOCK,
       W_LOCALSIZE,
       W_LOCALHANDLE,
       W_LOCALFLAGS,
       W_LOCALCOMPACT,
       W_GLOBALALLOC,
       W_GLOBALREALLOC,
       W_GLOBALFREE,
       W_GLOBALLOCK,
       W_GLOBALUNLOCK,
       W_GLOBALSIZE,
       W_GLOBALHANDLE,
       W_GLOBALFLAGS,
       W_GLOBALCOMPACT,
       W_YIELD,
       W_GETCURRENTTASK,
       W_GETCURRENTPDB,
       W_FREEMODULE,
       W_GETMODULEHANDLE,
       W_GETMODULEUSAGE,
       W_GETPROCADDRESS,
       W_MAKEPROCINSTANCE,
       W_FREEPROCINSTANCE,
       W_FINDRESOURCE,
       W_LOADRESOURCE,
       W_LOCKRESOURCE,
       W_FREERESOURCE,
       W_SIZEOFRESOURCE,
       W__LCLOSE,
       W__LREAD,
       W__LLSEEK,
       W__LOPEN,
       W_LSTRCPY,
       W_LSTRCAT,
       W_LOADLIBRARY,
       W_FREELIBRARY,
       W_GETEXEVERSION,
       W_SETERRORMODE,
       W_GLOBALWIRE,
       W_GLOBALUNWIRE,
       W_GETDOSENVIRONMENT,
       W_GETWINFLAGS,
       W_GETWINDOWSDIRECTORY,
       W_GETSYSTEMDIRECTORY,
       W_GETDRIVETYPE,
       W_GETNUMTASKS,
       W_GETTASKDS,
       W_GLOBALHANDLENORIP,
       W_LOCALCOUNTFREE,
       W_LOCALHEAPSIZE,
       W_GETFREESPACE,
       W_GETSELECTORBASE,
       W_GETSELECTORLIMIT,
       W_GLOBALPAGELOCK,
       W_GLOBALPAGEUNLOCK,
       W_GLOBALFIX,
       W_GLOBALUNFIX,
       W_ISDBCSLEADBYTE,
       W_ISTASK,
       W_ISBADREADPTR,
       W_ISBADWRITEPTR,
       W_ISBADCODEPTR,
       W_ISBADSTRINGPTR,
       W_ISBADHUGEREADPTR,
       W_ISBADHUGEWRITEPTR,
       W_HMEMCPY,
       W_LSTRCPYN,
       W_SETTIMER,
       W_KILLTIMER,
       W_GETTICKCOUNT,
       W_GETCURRENTTIME,
       W_GETCURSORPOS,
       W_SETCAPTURE,
       W_RELEASECAPTURE,
       W_SETDOUBLECLICKTIME,
       W_GETDOUBLECLICKTIME,
       W_SETFOCUS,
       W_GETFOCUS,
       W_CLIENTTOSCREEN,
       W_SCREENTOCLIENT,
       W_ISICONIC,
       W_GETWINDOWRECT,
       W_GETCLIENTRECT,
       W_ENABLEWINDOW,
       W_ISWINDOWENABLED,
       W_GETWINDOWTEXT,
       W_SETWINDOWTEXT,
       W_GETWINDOWTEXTLENGTH,
       W_GETPARENT,
       W_ISWINDOW,
       W_ISCHILD,
       W_ISWINDOWVISIBLE,
       W_DESTROYWINDOW,
       W_MOVEWINDOW,
       W_GETCLASSNAME,
       W_GETACTIVEWINDOW,
       W_SETSCROLLPOS,
       W_GETSCROLLPOS,
       W_SETSCROLLRANGE,
       W_GETSCROLLRANGE,
       W_GETDC,
       W_GETWINDOWDC,
       W_RELEASEDC,
       W_SETCURSOR,
       W_SETCURSORPOS,
       W_SHOWCURSOR,
       W_SETRECT,
       W_SETRECTEMPTY,
       W_COPYRECT,
       W_ISRECTEMPTY,
       W_PTINRECT,
       W_OFFSETRECT,
       W_INFLATERECT,
       W_INTERSECTRECT,
       W_UNIONRECT,
       W_FILLRECT,
       W_INVERTRECT,
       W_FRAMERECT,
       W_DIALOGBOX,
       W_ENDDIALOG,
       W_GETDLGITEM,
       W_SETDLGITEMTEXT,
       W_GETDLGITEMTEXT,
       W_SETDLGITEMINT,
       W_GETDLGITEMINT,
       W_CHECKDLGBUTTON,
       W_ISDLGBUTTONCHECKED,
       W_SENDDLGITEMMESSAGE,
       W_PEEKMESSAGE,
       W_POSTMESSAGE,
       W_SENDMESSAGE,
       W_WAITMESSAGE,
       W_GETMESSAGEPOS,
       W_GETMESSAGETIME,
       W_UPDATEWINDOW,
       W_VALIDATERECT,
       W_GETWINDOWLONG,
       W_SETWINDOWLONG,
       W_OPENCLIPBOARD,
       W_CLOSECLIPBOARD,
       W_EMPTYCLIPBOARD,
       W_GETCLIPBOARDOWNER,
       W_SETCLIPBOARDDATA,
       W_GETCLIPBOARDDATA,
       W_COUNTCLIPBOARDFORMATS,
       W_ENUMCLIPBOARDFORMATS,
       W_ENABLEMENUITEM,
       W_GETMENU,
       W_DRAWMENUBAR,
       W_LOADICON,
       W_LOADSTRING,
       W_GETSYSTEMMETRICS,
       W_GETSYSCOLOR,
       W_ISCLIPBOARDFORMATAVAILABLE,
       W_SETWINDOWPOS,
       W_GETCAPTURE,
       W_DIALOGBOXPARAM,
       W_EQUALRECT,
       W_GETCURSOR,
       W_GETOPENCLIPBOARDWINDOW,
       W_ISZOOMED,
       W_GETDLGCTRLID,
       W_GETDESKTOPHWND,
       W_GETDESKTOPWINDOW,
       W_LSTRCMP,
       W_ANSIUPPER,
       W_ANSILOWER,
       W_ISCHARALPHA,
       W_ISCHARALPHANUMERIC,
       W_ISCHARUPPER,
       W_ISCHARLOWER,
       W_ANSIUPPERBUFF,
       W_ANSILOWERBUFF,
       W_LSTRCMPI,
       W_ANSINEXT,
       W_ANSIPREV,
       W_SETROP2,
       W_BITBLT,
       W_STRETCHBLT,
       W_POLYLINE,
       W_SELECTOBJECT,
       W_CREATECOMPATIBLEBITMAP,
       W_CREATECOMPATIBLEDC,
       W_CREATEPEN,
       W_DELETEDC,
       W_DELETEOBJECT,
       W_GETSTOCKOBJECT,
       W_MULDIV,
       W_GETKBCODEPAGE,W_SYSTEMHEAPINFO,
       W_GETPROFILEINT,
       W_GETPROFILESTRING,
       W_WRITEPROFILESTRING,
       W_GETPRIVATEPROFILEINT,
       W_GETPRIVATEPROFILESTRING,
       W_WRITEPRIVATEPROFILESTRING,
       W_GETWINDOWWORD,
       W_SETWINDOWWORD,
       W_LOADACCELERATORS,
       W_TRANSLATEACCELERATOR,
       W_SETBKCOLOR,
       W_SETBKMODE,
       W_SETMAPMODE,
       W_SETPOLYFILLMODE,
       W_SETSTRETCHBLTMODE,
       W_SETTEXTCHARACTEREXTRA,
       W_SETTEXTCOLOR,
       W_SETWINDOWORG,
       W_SETWINDOWEXT,
       W_SETVIEWPORTORG,
       W_SETVIEWPORTEXT,
       W_OFFSETWINDOWORG,
       W_OFFSETVIEWPORTORG,
       W_LINETO,
       W_MOVETO,
       W_INTERSECTCLIPRECT,
       W_ELLIPSE,
       W_RECTANGLE,
       W_PATBLT,
       W_SAVEDC,
       W_SETPIXEL,
       W_OFFSETCLIPRGN,
       W_RESTOREDC,
       W_CREATEBITMAP,
       W_CREATEHATCHBRUSH,
       W_CREATERECTRGN,
       W_CREATERECTRGNINDIRECT,
       W_CREATESOLIDBRUSH,
       W_DPTOLP,
       W_EQUALRGN,
       W_GETBKCOLOR,
       W_GETBKMODE,
       W_GETCLIPBOX,
       W_GETCURRENTPOSITION,
       W_GETDEVICECAPS,
       W_GETMAPMODE,
       W_GETPIXEL,
       W_GETPOLYFILLMODE,
       W_GETROP2,
       W_GETSTRETCHBLTMODE,
       W_GETTEXTCHARACTEREXTRA,
       W_GETTEXTCOLOR,
       W_GETTEXTEXTENT,
       W_GETTEXTMETRICS,
       W_GETVIEWPORTEXT,
       W_GETVIEWPORTORG,
       W_GETWINDOWEXT,
       W_GETWINDOWORG,
       W_LPTODP,
       W_OFFSETRGN,
       W_PTVISIBLE,
       W_RECTVISIBLE,
       W_GETRGNBOX,
       W_SETBRUSHORG,
       W_GETBRUSHORG,
       W_PTINREGION,
       W_SETRECTRGN,
       W_RECTINREGION,
       W_GETTEXTALIGN,
       W_SETTEXTALIGN,
       W_GETCURRENTPOSITIONEX,
       W_GETTEXTEXTENTPOINT,
       W_GETVIEWPORTEXTEX,
       W_GETVIEWPORTORGEX,
       W_GETWINDOWEXTEX,
       W_GETWINDOWORGEX,
       W_OFFSETVIEWPORTORGEX,
       W_OFFSETWINDOWORGEX,
       W_SETVIEWPORTORGEX,
       W_SETWINDOWORGEX,
       W_MOVETOEX,
       W_INITATOMTABLE,
       W_FINDATOM,
       W_ADDATOM,
       W_DELETEATOM,
       W_GETATOMNAME,
       W_REMOVEPROP,
       W_GETPROP,
       W_SETPROP,
       W_WINDOWFROMPOINT,
       W_FINDWINDOW,
       W_REGISTERWINDOWMESSAGE,
       W_REGISTERCLIPBOARDFORMAT,
       W_GETCLIPBOARDFORMATNAME,
       W_CHILDWINDOWFROMPOINT,
       W_GETWINDOWTASK,
       W_GETTOPWINDOW,
       W_GETNEXTWINDOW,
       W_GETMENUSTATE,
       W_MAPWINDOWPOINTS,
       W_GETWINDOW,
       W_GETMENUITEMCOUNT,
       W_GETMENUITEMID,
       W_GLOBALADDATOM,
       W_GLOBALDELETEATOM,
       W_GLOBALFINDATOM,
       W_GLOBALGETATOMNAME,
       W_ISMENU,
       W_GETSUBMENU,
       W_GETMENUSTRING,
       W_CHECKMENUITEM,
       W_CREATEMENU,
       W_DESTROYMENU,
       W_SETMENU,
       W_APPENDMENU,
       W_REMOVEMENU,
       W_DELETEMENU,
       W_CREATEPOPUPMENU,
       W_GETMENUCHECKMARKDIMENSIONS,
       W_ADJUSTWINDOWRECT,
       W_ADJUSTWINDOWRECTEX,
       W_CREATEWINDOWEX,
       W_GETDIALOGBASEUNITS,
       W_GETNEXTDLGGROUPITEM,
       W_GETNEXTDLGTABITEM,
       W_CREATECARET,
       W_DESTROYCARET,
       W_SETCARETPOS,
       W_HIDECARET,
       W_SHOWCARET,
       W_SETCARETBLINKTIME,
       W_GETCARETBLINKTIME,
       W_GETCARETPOS,
       W_CLIPCURSOR,
       W_GETCLIPCURSOR,
       W_SWAPMOUSEBUTTON,
       W_GETKEYSTATE,
       W_GETKEYBOARDSTATE,
       W_SETKEYBOARDSTATE,
       W_GETASYNCKEYSTATE,
       W_FILLRGN,
       W_INVERTRGN,
       W_PAINTRGN,
       W_SELECTCLIPRGN,
       W_COMBINERGN,
       W_CREATEBITMAPINDIRECT,
       W_CREATEBRUSHINDIRECT,
       W_CREATEFONTINDIRECT,
       W_CREATEPENINDIRECT,
       W_GETBITMAPBITS,
       W_GETDCORG,
       W_GETOBJECT,
       W_GETTEXTFACE,
       W_SETBITMAPBITS,
       W_UNREALIZEOBJECT,
       W_GETNEARESTCOLOR,
       W_CREATEDISCARDABLEBITMAP,
       W_GETBITMAPDIMENSION,
       W_SETBITMAPDIMENSION,
       W_GETCLIPRGN,
       W_SELECTBITMAP,
       W_GETCHARWIDTH,
       W_GETPHYSICALFONTHANDLE,
       W_GETASPECTRATIOFILTER,
       W_ISGDIOBJECT,
       W_GETBITMAPDIMENSIONEX,
       W_GETBRUSHORGEX,
       W_SETBITMAPDIMENSIONEX,
       W_SETVIEWPORTEXTEX,
       W_SETWINDOWEXTEX,
       W_GETASPECTRATIOFILTEREX,
       W_SCALEWINDOWEXT,
       W_SCALEVIEWPORTEXT,
       W_SCALEVIEWPORTEXTEX,
       W_SCALEWINDOWEXTEX,
       W_CREATEPQ,
       W_MINPQ,
       W_EXTRACTPQ,
       W_INSERTPQ,
       W_SIZEPQ,
       W_DELETEPQ,
       W_CREATEPATTERNBRUSH,
       W_GETINSTANCEDATA,
       W_GETCODEHANDLE,
       W_OUTPUTDEBUGSTRING,
       W_OLDYIELD,
       W_GETEXEPTR,
       W_GETEXPWINVER,
       W_ISROMMODULE,
       W_ISSHAREDSELECTOR,
       W_LOADMENU,
       W_GETSYSTEMMENU,
       W_LOADBITMAP,
       W_UNREGISTERCLASS,
       W_GETCLASSINFO,
       W__LCREAT,
       W__LWRITE,
       W__HREAD,
       W__HWRITE,
       W_LOCALINIT,
       W_GETHEAPSPACES,
       W_SETHANDLECOUNT,
       W_DIRECTEDYIELD,
       W_POSTEVENT,
       W_SETPRIORITY,
       W_ISTASKLOCKED,
       W_LOCKCURRENTTASK,
       W_CREATEFONT,
       W_EXTTEXTOUT,
       W_ROUNDRECT,
       W_POLYGON,
       W_POLYPOLYGON,
       W_CREATEPALETTE,
       W_GETPALETTEENTRIES,
       W_SETPALETTEENTRIES,
       W_GETNEARESTPALETTEINDEX,
       W_RESIZEPALETTE,
       W_SELECTPALETTE,
       W_REALIZEPALETTE,
       W_ALLOCSELECTOR,
       W_FREESELECTOR,
       W_SETSELECTORLIMIT,
       W_ALLOCSELECTORARRAY,
       W_ALLOCCSTODSALIAS,
       W_SETSELECTORBASE,
       W_ANYPOPUP,
       W_CHECKRADIOBUTTON,
       W_POSTAPPMESSAGE,
       W_INVALIDATERGN,
       W_VALIDATERGN,
       W_ENDMENU,
       W_GETUPDATERECT,
       W_INSENDMESSAGE,
       W_GETUPDATERGN,
       W_SETMESSAGEQUEUE,
       W_GETQUEUESTATUS,
       W_GETINPUTSTATE,
       W_GETPRIORITYCLIPBOARDFORMAT,
       W_INSERTMENU,
       W_MODIFYMENU,
       W_WVSPRINTF,
       W_DRAWFOCUSRECT,
       W_SETDIBITS,
       W_GETDIBITS,
       W_CREATEDIBITMAP,
       W_CREATEDIBPATTERNBRUSH,
       W_CLOSEWINDOW,
       W_OPENICON,
       W_GETWINDOWPLACEMENT,
       W_SETWINDOWPLACEMENT,
       W_DRAWTEXT,
       W_TABBEDTEXTOUT,
       W_GETTABBEDTEXTEXTENT,
       W_GETCLASSWORD,
       W_SETCLASSWORD,
       W_GETCLASSLONG,
       W_SETCLASSLONG,
       W_COPYICON,
       W_COPYCURSOR,
       W_DESTROYICON,
       W_DESTROYCURSOR,
       W_CALLWINDOWPROC,
       W_DIALOGBOXINDIRECT,
       W_DIALOGBOXINDIRECTPARAM,
       W_LOADMENUINDIRECT,
       W_MAPDIALOGRECT,
       W_MESSAGEBEEP,
       W_REDRAWWINDOW,W_DOS3CALL,
       W_SETACTIVEWINDOW,
       W_GETLASTACTIVEPOPUP,
       W_SHELLABOUT,
       W_CHOOSEFONT,
       W_BRINGWINDOWTOTOP,
       W_FATALEXIT,
       W_FATALAPPEXIT,
       W_LOCKSEGMENT,
       W_UNLOCKSEGMENT,
       W_WINHELP,
       W_OPENFILE,
       W_CREATEDIALOG,
       W_ISDIALOGMESSAGE,
       W_ESCAPE,
       W_CREATEDC,
       W_GETOPENFILENAME,
       W_GETSAVEFILENAME,
       W_FINDTEXT,
       W_PRINTDLG,
       W_COMMDLGEXTENDEDERROR,
       W_ANSITOOEM,
       W_OEMTOANSI,
       W_DRAGACCEPTFILES,
       W_DRAGQUERYFILE,
       W_DRAGFINISH,
       W_LINEDDA,
       W_SETDIBITSTODEVICE,
       W_OPENSOUND,
       W_CLOSESOUND,
       W_SETVOICENOTE,
       W_SETVOICEACCENT,
       W_STARTSOUND,
       W_STOPSOUND,
       W__FPMATH,
       W_PLAYMETAFILE,
       W_CREATEMETAFILE,
       W_CLOSEMETAFILE,
       W_CREATEIC,
       W_EXCLUDECLIPRECT,
       W_GETCHARABCWIDTHS,
       W_UPDATECOLORS,
       W_EXTFLOODFILL,
       W_STRETCHDIBITS,
       W_CREATEPOLYGONRGN,
       W_ENUMOBJECTS,
       W_GLOBALNOTIFY,
       W_GETTEMPFILENAME,
       W_GLOBALLRUNEWEST,
       W_GETTEMPDRIVE,
       W_GETMESSAGEEXTRAINFO,
       W_SCROLLWINDOW,
       W_REGCREATEKEY,
       W_REGCLOSEKEY,
       W_REGSETVALUE,
       W_REGQUERYVALUE,
       W_OLEREGISTERSERVER,
       W_OLEREVOKESERVER,
       W_OLEBLOCKSERVER,
       W_OLEUNBLOCKSERVER,
       W_OLEREGISTERSERVERDOC,
       W_OLEREVOKESERVERDOC,
       W_OLERENAMESERVERDOC,
       W_OLESAVEDSERVERDOC,
       W_DELETEMETAFILE,
       W_GETSYSTEMPALETTEUSE,
       W_GETSYSTEMPALETTEENTRIES,
       W_SETWINDOWSHOOK,
       W_GRAYSTRING,
       W_SETPARENT,
       W_UNHOOKWINDOWSHOOK,
       W_DEFHOOKPROC,
       W_CREATEDIALOGPARAM,
       W_OPENDRIVER,
       W_CLOSEDRIVER,
       W_BEGINDEFERWINDOWPOS,
       W_DEFERWINDOWPOS,
       W_ENDDEFERWINDOWPOS,
       W_SETWINDOWSHOOKEX,
       W_UNHOOKWINDOWSHOOKEX,
       W_CALLNEXTHOOKEX,
       W_DEFDLGPROC,
       W_SYSTEMPARAMETERSINFO,
       W_WNETGETCONNECTION,
       W_DRAWICON,
       W_VKKEYSCAN,
       W_SNDPLAYSOUND,
       W_MIDIOUTGETNUMDEVS,
       W_MIDIINGETNUMDEVS,
       W_AUXGETNUMDEVS,
       W_WAVEOUTGETNUMDEVS,
       W_WAVEOUTOPEN,
       W_WAVEOUTCLOSE,
       W_WAVEOUTPREPAREHEADER,
       W_WAVEOUTUNPREPAREHEADER,
       W_WAVEOUTWRITE,
       W_WAVEOUTRESET,
       W_WAVEOUTGETPOSITION,
       W_WAVEINGETNUMDEVS,
       W_WAVEINOPEN,
       W_WAVEINCLOSE,
       W_WAVEINPREPAREHEADER,
       W_WAVEINUNPREPAREHEADER,
       W_WAVEINADDBUFFER,
       W_WAVEINSTART,
       W_WAVEINRESET,
       W_WAVEINGETPOSITION,
       W_MCISENDCOMMAND,
       W_MCISENDSTRING,
       W_MCIGETERRORSTRING,
       W_MMIOOPEN,
       W_MMIOCLOSE,
       W_MMIOREAD,
       W_MMIOWRITE,
       W_MMIOSEEK,
       W_MMIOGETINFO,
       W_MMIODESCEND,
       W_MMIOASCEND,
       W_MMIOCREATECHUNK,W_FLASHWINDOW,
       W_MAPVIRTUALKEY, W_GETKEYNAMETEXT, W_HILITEMENUITEM, W_CHANGEMENU,
       W_ACCESSRESOURCE, W_ENUMFONTS, W_ENUMFONTFAMILIES,
       W_REGOPENKEY, W_REGDELETEKEY, W_REGENUMKEY, W_GETDRIVERMODULEHANDLE, W_GETNEXTDRIVER, W_SETSYSCOLORS, W_FRAMERGN, W_SETCLIPBOARDVIEWER, W_GETCLIPBOARDVIEWER, W_CHANGECLIPBOARDCHAIN,
       W_ISWINOLDAPTASK, W_ARRANGEICONICWINDOWS, W_SWITCHTOTHISWINDOW, W_CASCADECHILDWINDOWS, W_TILECHILDWINDOWS,
       W_GETMETAFILEBITS, W_SETMETAFILEBITS,
       W_DLGDIRSELECT, W_DLGDIRLIST,
       W_DEFFRAMEPROC, W_DEFMDICHILDPROC, W_TRANSLATEMDISYSACCEL,
       W_ENUMWINDOWS,W_WINEXEC,W_LOCALSHRINK,
       W_REGISTERSHELLHOOK,W_CALLMSGFILTER,W_ENUMTASKWINDOWS,
       W_TRACKPOPUPMENU,W_EXITWINDOWS,W_DIRECTRESALLOC,W_LOADICONHANDLER,
       W_SHOWSCROLLBAR,W_DRAGQUERYPOINT,W_FINDEXECUTABLE,NE_APIS };
#ifdef __m68k__
typedef struct { uint16_t name,ordinal; uint8_t dll,bytes; } NEImport;
extern const char ne_strings[];
static inline const char *import_dll(const NEImport *a) {return ne_strings+a->dll;}
static inline const char *import_name(const NEImport *a) {return ne_strings+a->name;}
#else
typedef struct { const char *dll,*name; uint16_t ordinal,bytes; } NEImport;
static inline const char *import_dll(const NEImport *a) {return a->dll;}
static inline const char *import_name(const NEImport *a) {return a->name;}
#endif
extern const NEImport ne_imports[NE_APIS];
typedef struct {
    uint16_t sel;
    unsigned size,file,code,base;
    uint16_t readonly,owner;
} NESegment;
typedef struct {
    uint16_t cs,ip,sp,restore,ds,es,ax,dx,send;
} NEFrame;
/* Synchronous SendMessage can nest through multiple child windows. */
enum { NE_CALLBACKS=8 };
typedef struct { uint16_t handle,sel,locks,flags; unsigned base,size; } NEBlock;
/* A decoded stream of word transfers, with constant index increments. */
typedef struct {
    uint8_t bytes[64];
    unsigned length,cost,pairs,src,dst,from,to,data,counter,wide;
    unsigned advance[2],carry_reg,carry_add;
    uint16_t read[4],write[4];
} CopyLoop;
_Static_assert(NE_GLOBALS*sizeof(NEBlock)<=16*sizeof(CopyLoop),"DOS/NE storage budget");
typedef struct {
    uint16_t pen,brush,bitmap,font,palette,owner;
    int16_t x,y,wx,wy,vx,vy,ww,wh,vw,vh,bx,by;
    int16_t map,rop,mode,poly,stretch,extra,align;
    unsigned fg,bg;
    Box clip;
} WDC;
typedef struct {
    unsigned type,color,base,bytes;
    Box box;
    int hatch;
} WObject;
typedef struct {
    unsigned base;
    uint16_t sel,refs,used,pinned,data,heap,start,initializing,local_base,initial_cs;
    NEBlock *local;
    char path[64];
    struct {uint16_t ordinal,ip,cs;char name[32];} entry[18];
} NELeaf;
enum { NE_CHILDREN=16, NE_LARGE_CHILDREN=40, NE_MENU=88, NE_DCS=14, NE_CLASSES=12 };
typedef struct {uint16_t id,flags,parent;char label[32];} WMenu;
typedef struct {char name[32];uint8_t raw[26];} WClass;
typedef struct {Box box;uint16_t id,checked;uint8_t edit,hidden;uint16_t style;uint8_t cls,bars;uint16_t style_hi,parent;uint8_t extra[12];char text[64];} WControl;
enum { MDI_FRAME=0x80 };
static inline Box control_client(const WControl *c) {
    Box b=c->box;
    if(c->bars&MDI_FRAME) {
        b.x+=2;b.y+=18;b.w=b.w>4?b.w-4:0;b.h=b.h>20?b.h-20:0;
    }
    if((c->bars&2)&&b.w>=12) b.w-=12;
    if((c->bars&1)&&b.h>=12) b.h-=12;
    return b;
}
typedef struct {
    char title[64],button[64];
    WControl control[NE_CHILDREN];
    Box window,child;
    uint16_t visible,focus,children,menu,proc,proc_cs,runs,has_pixels;
    uint64_t disabled;
    uint16_t end,result,depth,plain,notify_focus;
    unsigned request,hook;
} WModal;
typedef struct {
    struct {
        char *text,*clip;
        uint16_t owner,handle,len,limit,mark,pos,first,modified,undo,oldlen,oldmark,oldpos,oldmod;
    } edit;
    struct {unsigned ref;uint16_t msg,active,down;char query[64];Box box;} find;
    unsigned time_reads,last_time;
    uint16_t inactive,flash,system_menu,erase,accept_files,common_error;
    WModal *dialogs;
    unsigned modal;
    NELeaf dll;
    struct {char name[48];uint16_t refs;} atoms[24];
    struct {char name[48];uint16_t id,atom,value;} props[12];
    unsigned active,nseg,fixups,calls,callbacks,paints,commands;
    NEImports imports,seen;
    NESegment *seg;
    unsigned stack,top,heap,arena,psp_base;
    uint16_t next_sel,nres,heap_floor,dll_floor;
    struct NEResource { uint16_t type,id,sel,uses; unsigned base,size,offset,mutable_data; } *res;
    struct { uint16_t id,source,limit; } alias[16];
    uint8_t cls[90];
    WClass classes[NE_CLASSES];
    struct {uint16_t resource,icon;} image[16];
    unsigned beep,dialog_arg;
    uint64_t paint_pending,resize_pending;
    Box deferred[NE_CHILDREN];
    uint16_t deferring,deferred_mask,show_mask,hide_mask;
    unsigned stamp[NE_EVENTS],message_time;
    uint16_t queue_limit,new_events;
    /* pc_load clears the entire task before selecting its execution mode.
       Only the real-mode CPU fast path decodes loops. Only protected-mode
       tasks allocate NE handles. Neither view survives a task replacement. */
    union { CopyLoop dos_loops[16]; NEBlock global[NE_GLOBALS]; };
    NEBlock local[NE_BLOCKS];
    struct { unsigned base,pos,size; char path[16]; uint16_t mode,sequence; } temp;
    uint16_t lib_refs[8],driver,viewer,clip_changed;
    uint8_t reg_refs[16];
    unsigned mode,error_mode,task,tasks,resource_names,resource_len;
    uint16_t menu,menu_count,menu_open,menu_created;
    struct {int16_t x,y;uint16_t handle,selected;} popup;
    uint16_t opened,opener,clip_owner,format,clip_handle,text_copy,caret,caret_shown,cw,ch,cx,cy,blink,swapped;
    Box cursor_box;
    uint8_t keys[256],patterns[32][8];
    uint16_t version,yielded,locked,posted,priority,handles;
    WMenu *item;
    unsigned time,deadline,interval,timer,timer_proc;
    char path[40],class_name[32],title[64],button[64],text[80];
    uint16_t data,proc,proc_cs,id;
    Box window,child,normal;
    WDC dc[NE_DCS],saved[NE_DCS];
    uint16_t dc_live,dc_saved,has_pixels,runs,dc_refs[2];
    WObject objects[32];
    uint16_t clip_snapshot;
    uint8_t *pixels,*workspace;
    unsigned workspace_size,spill,spill_bytes;
    Surface screen;
    struct {int16_t x,y; char text[80];} run[12];
    unsigned style,extended,extra_size,focus,captured,children,mouse_owner;
    uint64_t disabled;
    uint8_t extra[64];
    WControl standard[NE_CHILDREN],*control;
    int mx,my,cursor,cursor_count,double_click,scroll[2][3];
    int tx,ty,visible,painting,dirty,quit,exit_code;
    int pressed,capture,dx,dy;
    uint16_t shell_messages[3],shell_present;
    struct {
        unsigned record,play,due;
        uint16_t message,low,high,active;
    } journal;
    unsigned filter_hook[2],keyboard_hook[2],used,depth,last_api;
    uint16_t event[NE_EVENTS],param[NE_EVENTS][4];
    uint8_t priority_post[NE_EVENTS];
    NEFrame frame[NE_CALLBACKS];
    struct {RasterLine line;unsigned proc,arg;} dda[NE_CALLBACKS];
    uint16_t sound_open,alternate,client_button,client_stride;
} NE;

/* Directory snapshots use an unselectable reservation in the existing
   global arena. Names, never disk iterators, survive a media change. */
/* One packed string pool per populated list, shared by DlgDirList and
   ordinary list-box messages. Offsets are relative to this task's pool. */
typedef struct { uint8_t count,top; uint16_t used,offset[132]; char text[132*16]; } WDirectory;
static inline char *list_row(WDirectory *d,unsigned i) {return d->text+d->offset[i];}
static inline WDirectory *directory_rows(NE *n,const WControl *c) {
    unsigned k=c->extra[0];
    if(c->edit!=6||!k||k>NE_GLOBALS||!n->workspace) return 0;
    NEBlock *b=n->global+k-1;
    if(b->sel||b->handle!=65535||b->size!=sizeof(WDirectory)||
       b->base>n->workspace_size||b->size>n->workspace_size-b->base) return 0;
    return (WDirectory *)(void *)(n->workspace+b->base);
}
/* The loader reserves extended storage only for large templates. The
   first modal can borrow it if every parent control fits its snapshot.
   Nested modals must preserve the parent's upper slots in place. */
static inline unsigned control_limit(const NE *n) {
    if(n->control==n->standard||n->modal>1||
       (n->modal&&n->dialogs[0].children>NE_CHILDREN)) return NE_CHILDREN;
    return NE_LARGE_CHILDREN;
}
/* Caption appearance is independent of input ownership. */
static inline int ne_caption_active(const NE *n) {return !n->inactive != !!n->flash;}
static inline void ne_activate(NE *n,int active) {
    if(n->inactive==!!active) n->flash=0;
    n->inactive=!active;
}
static inline int ne_flash(NE *n,int invert) {
    int previous=ne_caption_active(n);
    n->flash=invert&&!n->flash;
    if(previous!=ne_caption_active(n)) n->dirty=1;
    return previous;
}
/* Positions in the window table are relative to the immediate parent.
   Children are allocated after their parent. Only follow older slots. */
static inline int ne_child_hidden(const NE *n,unsigned i) {
    for(;;) {
        const WControl *c=n->control+i;
        if(c->hidden) return 1;
        if(c->parent<2||c->parent-2u>=i) return 0;
        i=c->parent-2;
    }
}
static inline Box ne_child_bounds(const NE *n,unsigned i) {
    Box b=n->control[i].box;
    while(n->control[i].parent>=2&&n->control[i].parent-2u<i) {
        i=n->control[i].parent-2;
        Box parent=control_client(n->control+i);
        b.x+=parent.x;b.y+=parent.y;
    }
    return b;
}
static inline int ne_pitch(const NE *n) {return n->client_stride?n->client_stride:64;}
#endif
