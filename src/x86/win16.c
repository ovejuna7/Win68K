/* Checked standard-mode Win16 subset. Imported far calls use a
   reserved CS and an index into this table. All addresses in stack
   arguments remain guest addresses. Pascal pops its args, wsprintf is C. */
#include "pc.h"
const NEImport ne_imports[NE_APIS]={
    {"KERNEL","GETVERSION",3,0},{"KERNEL","WAITEVENT",30,2},
    {"KERNEL","GETMODULEFILENAME",49,8},{"KERNEL","LSTRLEN",90,4},
    {"KERNEL","INITTASK",91,0},{"USER","MESSAGEBOX",1,12},
    {"USER","INITAPP",5,2},{"USER","POSTQUITMESSAGE",6,2},
    {"USER","BEGINPAINT",39,6},{"USER","ENDPAINT",40,6},
    {"USER","CREATEWINDOW",41,30},{"USER","SHOWWINDOW",42,4},
    {"USER","REGISTERCLASS",57,4},{"USER","DEFWINDOWPROC",107,10},
    {"USER","GETMESSAGE",108,10},{"USER","TRANSLATEMESSAGE",113,4},
    {"USER","DISPATCHMESSAGE",114,4},{"USER","INVALIDATERECT",125,8},
    {"USER","LOADCURSOR",173,6},{"USER","_WSPRINTF",420,0},
    {"GDI","TEXTOUT",33,12},
    {"KERNEL","LOCALALLOC",5,4},
    {"KERNEL","LOCALREALLOC",6,6},
    {"KERNEL","LOCALFREE",7,2},
    {"KERNEL","LOCALLOCK",8,2},
    {"KERNEL","LOCALUNLOCK",9,2},
    {"KERNEL","LOCALSIZE",10,2},
    {"KERNEL","LOCALHANDLE",11,2},
    {"KERNEL","LOCALFLAGS",12,2},
    {"KERNEL","LOCALCOMPACT",13,2},
    {"KERNEL","GLOBALALLOC",15,6},
    {"KERNEL","GLOBALREALLOC",16,8},
    {"KERNEL","GLOBALFREE",17,2},
    {"KERNEL","GLOBALLOCK",18,2},
    {"KERNEL","GLOBALUNLOCK",19,2},
    {"KERNEL","GLOBALSIZE",20,2},
    {"KERNEL","GLOBALHANDLE",21,2},
    {"KERNEL","GLOBALFLAGS",22,2},
    {"KERNEL","GLOBALCOMPACT",25,4},
    {"KERNEL","YIELD",29,0},
    {"KERNEL","GETCURRENTTASK",36,0},
    {"KERNEL","GETCURRENTPDB",37,0},
    {"KERNEL","FREEMODULE",46,2},
    {"KERNEL","GETMODULEHANDLE",47,4},
    {"KERNEL","GETMODULEUSAGE",48,2},
    {"KERNEL","GETPROCADDRESS",50,6},
    {"KERNEL","MAKEPROCINSTANCE",51,6},
    {"KERNEL","FREEPROCINSTANCE",52,4},
    {"KERNEL","FINDRESOURCE",60,10},
    {"KERNEL","LOADRESOURCE",61,4},
    {"KERNEL","LOCKRESOURCE",62,2},
    {"KERNEL","FREERESOURCE",63,2},
    {"KERNEL","SIZEOFRESOURCE",65,4},
    {"KERNEL","_LCLOSE",81,2},
    {"KERNEL","_LREAD",82,8},
    {"KERNEL","_LLSEEK",84,8},
    {"KERNEL","_LOPEN",85,6},
    {"KERNEL","LSTRCPY",88,8},
    {"KERNEL","LSTRCAT",89,8},
    {"KERNEL","LOADLIBRARY",95,4},
    {"KERNEL","FREELIBRARY",96,2},
    {"KERNEL","GETEXEVERSION",105,0},
    {"KERNEL","SETERRORMODE",107,2},
    {"KERNEL","GLOBALWIRE",111,2},
    {"KERNEL","GLOBALUNWIRE",112,2},
    {"KERNEL","GETDOSENVIRONMENT",131,0},
    {"KERNEL","GETWINFLAGS",132,0},
    {"KERNEL","GETWINDOWSDIRECTORY",134,6},
    {"KERNEL","GETSYSTEMDIRECTORY",135,6},
    {"KERNEL","GETDRIVETYPE",136,2},
    {"KERNEL","GETNUMTASKS",152,0},
    {"KERNEL","GETTASKDS",155,0},
    {"KERNEL","GLOBALHANDLENORIP",159,2},
    {"KERNEL","LOCALCOUNTFREE",161,0},
    {"KERNEL","LOCALHEAPSIZE",162,0},
    {"KERNEL","GETFREESPACE",169,2},
    {"KERNEL","GETSELECTORBASE",186,2},
    {"KERNEL","GETSELECTORLIMIT",188,2},
    {"KERNEL","GLOBALPAGELOCK",191,2},
    {"KERNEL","GLOBALPAGEUNLOCK",192,2},
    {"KERNEL","GLOBALFIX",197,2},
    {"KERNEL","GLOBALUNFIX",198,2},
    {"KERNEL","ISDBCSLEADBYTE",207,2},
    {"KERNEL","ISTASK",320,2},
    {"KERNEL","ISBADREADPTR",334,6},
    {"KERNEL","ISBADWRITEPTR",335,6},
    {"KERNEL","ISBADCODEPTR",336,4},
    {"KERNEL","ISBADSTRINGPTR",337,6},
    {"KERNEL","ISBADHUGEREADPTR",346,8},
    {"KERNEL","ISBADHUGEWRITEPTR",347,8},
    {"KERNEL","HMEMCPY",348,12},
    {"KERNEL","LSTRCPYN",353,10},
    {"USER","SETTIMER",10,10},
    {"USER","KILLTIMER",12,4},
    {"USER","GETTICKCOUNT",13,0},
    {"USER","GETCURRENTTIME",15,0},
    {"USER","GETCURSORPOS",17,4},
    {"USER","SETCAPTURE",18,2},
    {"USER","RELEASECAPTURE",19,0},
    {"USER","SETDOUBLECLICKTIME",20,2},
    {"USER","GETDOUBLECLICKTIME",21,0},
    {"USER","SETFOCUS",22,2},
    {"USER","GETFOCUS",23,0},
    {"USER","CLIENTTOSCREEN",28,6},
    {"USER","SCREENTOCLIENT",29,6},
    {"USER","ISICONIC",31,2},
    {"USER","GETWINDOWRECT",32,6},
    {"USER","GETCLIENTRECT",33,6},
    {"USER","ENABLEWINDOW",34,4},
    {"USER","ISWINDOWENABLED",35,2},
    {"USER","GETWINDOWTEXT",36,8},
    {"USER","SETWINDOWTEXT",37,6},
    {"USER","GETWINDOWTEXTLENGTH",38,2},
    {"USER","GETPARENT",46,2},
    {"USER","ISWINDOW",47,2},
    {"USER","ISCHILD",48,4},
    {"USER","ISWINDOWVISIBLE",49,2},
    {"USER","DESTROYWINDOW",53,2},
    {"USER","MOVEWINDOW",56,12},
    {"USER","GETCLASSNAME",58,8},
    {"USER","GETACTIVEWINDOW",60,0},
    {"USER","SETSCROLLPOS",62,8},
    {"USER","GETSCROLLPOS",63,4},
    {"USER","SETSCROLLRANGE",64,10},
    {"USER","GETSCROLLRANGE",65,12},
    {"USER","GETDC",66,2},
    {"USER","GETWINDOWDC",67,2},
    {"USER","RELEASEDC",68,4},
    {"USER","SETCURSOR",69,2},
    {"USER","SETCURSORPOS",70,4},
    {"USER","SHOWCURSOR",71,2},
    {"USER","SETRECT",72,12},
    {"USER","SETRECTEMPTY",73,4},
    {"USER","COPYRECT",74,8},
    {"USER","ISRECTEMPTY",75,4},
    {"USER","PTINRECT",76,8},
    {"USER","OFFSETRECT",77,8},
    {"USER","INFLATERECT",78,8},
    {"USER","INTERSECTRECT",79,12},
    {"USER","UNIONRECT",80,12},
    {"USER","FILLRECT",81,8},
    {"USER","INVERTRECT",82,6},
    {"USER","FRAMERECT",83,8},
    {"USER","DIALOGBOX",87,12},
    {"USER","ENDDIALOG",88,4},
    {"USER","GETDLGITEM",91,4},
    {"USER","SETDLGITEMTEXT",92,8},
    {"USER","GETDLGITEMTEXT",93,10},
    {"USER","SETDLGITEMINT",94,8},
    {"USER","GETDLGITEMINT",95,10},
    {"USER","CHECKDLGBUTTON",97,6},
    {"USER","ISDLGBUTTONCHECKED",98,4},
    {"USER","SENDDLGITEMMESSAGE",101,12},
    {"USER","PEEKMESSAGE",109,12},
    {"USER","POSTMESSAGE",110,10},
    {"USER","SENDMESSAGE",111,10},
    {"USER","WAITMESSAGE",112,0},
    {"USER","GETMESSAGEPOS",119,0},
    {"USER","GETMESSAGETIME",120,0},
    {"USER","UPDATEWINDOW",124,2},
    {"USER","VALIDATERECT",127,6},
    {"USER","GETWINDOWLONG",135,4},
    {"USER","SETWINDOWLONG",136,8},
    {"USER","OPENCLIPBOARD",137,2},
    {"USER","CLOSECLIPBOARD",138,0},
    {"USER","EMPTYCLIPBOARD",139,0},
    {"USER","GETCLIPBOARDOWNER",140,0},
    {"USER","SETCLIPBOARDDATA",141,4},
    {"USER","GETCLIPBOARDDATA",142,2},
    {"USER","COUNTCLIPBOARDFORMATS",143,0},
    {"USER","ENUMCLIPBOARDFORMATS",144,2},
    {"USER","ENABLEMENUITEM",155,6},
    {"USER","GETMENU",157,2},
    {"USER","DRAWMENUBAR",160,2},
    {"USER","LOADICON",174,6},
    {"USER","LOADSTRING",176,10},
    {"USER","GETSYSTEMMETRICS",179,2},
    {"USER","GETSYSCOLOR",180,2},
    {"USER","ISCLIPBOARDFORMATAVAILABLE",193,2},
    {"USER","SETWINDOWPOS",232,14},
    {"USER","GETCAPTURE",236,0},
    {"USER","DIALOGBOXPARAM",239,16},
    {"USER","EQUALRECT",244,8},
    {"USER","GETCURSOR",247,0},
    {"USER","GETOPENCLIPBOARDWINDOW",248,0},
    {"USER","ISZOOMED",272,2},
    {"USER","GETDLGCTRLID",277,2},
    {"USER","GETDESKTOPHWND",278,0},
    {"USER","GETDESKTOPWINDOW",286,0},
    {"USER","LSTRCMP",430,8},
    {"USER","ANSIUPPER",431,4},
    {"USER","ANSILOWER",432,4},
    {"USER","ISCHARALPHA",433,2},
    {"USER","ISCHARALPHANUMERIC",434,2},
    {"USER","ISCHARUPPER",435,2},
    {"USER","ISCHARLOWER",436,2},
    {"USER","ANSIUPPERBUFF",437,6},
    {"USER","ANSILOWERBUFF",438,6},
    {"USER","LSTRCMPI",471,8},
    {"USER","ANSINEXT",472,4},
    {"USER","ANSIPREV",473,8},
    {"GDI","SETROP2",4,4},
    {"GDI","BITBLT",34,20},
    {"GDI","STRETCHBLT",35,24},
    {"GDI","POLYLINE",37,8},
    {"GDI","SELECTOBJECT",45,4},
    {"GDI","CREATECOMPATIBLEBITMAP",51,6},
    {"GDI","CREATECOMPATIBLEDC",52,2},
    {"GDI","CREATEPEN",61,8},
    {"GDI","DELETEDC",68,2},
    {"GDI","DELETEOBJECT",69,2},
    {"GDI","GETSTOCKOBJECT",87,2},
    {"GDI","MULDIV",128,6},
    {"KEYBOARD","GETKBCODEPAGE",132,0},
    {"TOOLHELP","SYSTEMHEAPINFO",71,4},
    {"KERNEL","GETPROFILEINT",57,10},
    {"KERNEL","GETPROFILESTRING",58,18},
    {"KERNEL","WRITEPROFILESTRING",59,12},
    {"KERNEL","GETPRIVATEPROFILEINT",127,14},
    {"KERNEL","GETPRIVATEPROFILESTRING",128,22},
    {"KERNEL","WRITEPRIVATEPROFILESTRING",129,16},
    {"USER","GETWINDOWWORD",133,4},
    {"USER","SETWINDOWWORD",134,6},
    {"USER","LOADACCELERATORS",177,6},
    {"USER","TRANSLATEACCELERATOR",178,8},
    {"GDI","SETBKCOLOR",1,6},
    {"GDI","SETBKMODE",2,4},
    {"GDI","SETMAPMODE",3,4},
    {"GDI","SETPOLYFILLMODE",6,4},
    {"GDI","SETSTRETCHBLTMODE",7,4},
    {"GDI","SETTEXTCHARACTEREXTRA",8,4},
    {"GDI","SETTEXTCOLOR",9,6},
    {"GDI","SETWINDOWORG",11,6},
    {"GDI","SETWINDOWEXT",12,6},
    {"GDI","SETVIEWPORTORG",13,6},
    {"GDI","SETVIEWPORTEXT",14,6},
    {"GDI","OFFSETWINDOWORG",15,6},
    {"GDI","OFFSETVIEWPORTORG",17,6},
    {"GDI","LINETO",19,6},
    {"GDI","MOVETO",20,6},
    {"GDI","INTERSECTCLIPRECT",22,10},
    {"GDI","ELLIPSE",24,10},
    {"GDI","RECTANGLE",27,10},
    {"GDI","PATBLT",29,14},
    {"GDI","SAVEDC",30,2},
    {"GDI","SETPIXEL",31,10},
    {"GDI","OFFSETCLIPRGN",32,6},
    {"GDI","RESTOREDC",39,4},
    {"GDI","CREATEBITMAP",48,12},
    {"GDI","CREATEHATCHBRUSH",58,6},
    {"GDI","CREATERECTRGN",64,8},
    {"GDI","CREATERECTRGNINDIRECT",65,4},
    {"GDI","CREATESOLIDBRUSH",66,4},
    {"GDI","DPTOLP",67,8},
    {"GDI","EQUALRGN",72,4},
    {"GDI","GETBKCOLOR",75,2},
    {"GDI","GETBKMODE",76,2},
    {"GDI","GETCLIPBOX",77,6},
    {"GDI","GETCURRENTPOSITION",78,2},
    {"GDI","GETDEVICECAPS",80,4},
    {"GDI","GETMAPMODE",81,2},
    {"GDI","GETPIXEL",83,6},
    {"GDI","GETPOLYFILLMODE",84,2},
    {"GDI","GETROP2",85,2},
    {"GDI","GETSTRETCHBLTMODE",88,2},
    {"GDI","GETTEXTCHARACTEREXTRA",89,2},
    {"GDI","GETTEXTCOLOR",90,2},
    {"GDI","GETTEXTEXTENT",91,8},
    {"GDI","GETTEXTMETRICS",93,6},
    {"GDI","GETVIEWPORTEXT",94,2},
    {"GDI","GETVIEWPORTORG",95,2},
    {"GDI","GETWINDOWEXT",96,2},
    {"GDI","GETWINDOWORG",97,2},
    {"GDI","LPTODP",99,8},
    {"GDI","OFFSETRGN",101,6},
    {"GDI","PTVISIBLE",103,6},
    {"GDI","RECTVISIBLE",104,6},
    {"GDI","GETRGNBOX",134,6},
    {"GDI","SETBRUSHORG",148,6},
    {"GDI","GETBRUSHORG",149,2},
    {"GDI","PTINREGION",161,6},
    {"GDI","SETRECTRGN",172,10},
    {"GDI","RECTINREGION",181,6},
    {"GDI","GETTEXTALIGN",345,2},
    {"GDI","SETTEXTALIGN",346,4},
    {"GDI","GETCURRENTPOSITIONEX",470,6},
    {"GDI","GETTEXTEXTENTPOINT",471,12},
    {"GDI","GETVIEWPORTEXTEX",472,6},
    {"GDI","GETVIEWPORTORGEX",473,6},
    {"GDI","GETWINDOWEXTEX",474,6},
    {"GDI","GETWINDOWORGEX",475,6},
    {"GDI","OFFSETVIEWPORTORGEX",476,10},
    {"GDI","OFFSETWINDOWORGEX",477,10},
    {"GDI","SETVIEWPORTORGEX",480,10},
    {"GDI","SETWINDOWORGEX",482,10},
    {"GDI","MOVETOEX",483,10},
    {"KERNEL","INITATOMTABLE",68,2},
    {"KERNEL","FINDATOM",69,4},
    {"KERNEL","ADDATOM",70,4},
    {"KERNEL","DELETEATOM",71,2},
    {"KERNEL","GETATOMNAME",72,8},
    {"USER","REMOVEPROP",24,6},
    {"USER","GETPROP",25,6},
    {"USER","SETPROP",26,8},
    {"USER","WINDOWFROMPOINT",30,4},
    {"USER","FINDWINDOW",50,8},
    {"USER","REGISTERWINDOWMESSAGE",118,4},
    {"USER","REGISTERCLIPBOARDFORMAT",145,4},
    {"USER","GETCLIPBOARDFORMATNAME",146,8},
    {"USER","CHILDWINDOWFROMPOINT",191,6},
    {"USER","GETWINDOWTASK",224,2},
    {"USER","GETTOPWINDOW",229,2},
    {"USER","GETNEXTWINDOW",230,4},
    {"USER","GETMENUSTATE",250,6},
    {"USER","MAPWINDOWPOINTS",258,10},
    {"USER","GETWINDOW",262,4},
    {"USER","GETMENUITEMCOUNT",263,2},
    {"USER","GETMENUITEMID",264,4},
    {"USER","GLOBALADDATOM",268,4},
    {"USER","GLOBALDELETEATOM",269,2},
    {"USER","GLOBALFINDATOM",270,4},
    {"USER","GLOBALGETATOMNAME",271,8},
    {"USER","ISMENU",358,2},
    {"USER","GETSUBMENU",159,4},
    {"USER","GETMENUSTRING",161,12},
    {"USER","CHECKMENUITEM",154,6},
    {"USER","CREATEMENU",151,0},
    {"USER","DESTROYMENU",152,2},
    {"USER","SETMENU",158,4},
    {"USER","APPENDMENU",411,10},
    {"USER","REMOVEMENU",412,6},
    {"USER","DELETEMENU",413,6},
    {"USER","CREATEPOPUPMENU",415,0},
    {"USER","GETMENUCHECKMARKDIMENSIONS",417,0},
    {"USER","ADJUSTWINDOWRECT",102,10},
    {"USER","ADJUSTWINDOWRECTEX",454,14},
    {"USER","CREATEWINDOWEX",452,34},
    {"USER","GETDIALOGBASEUNITS",243,0},
    {"USER","GETNEXTDLGGROUPITEM",227,6},
    {"USER","GETNEXTDLGTABITEM",228,6},
    {"USER","CREATECARET",163,8},
    {"USER","DESTROYCARET",164,0},
    {"USER","SETCARETPOS",165,4},
    {"USER","HIDECARET",166,2},
    {"USER","SHOWCARET",167,2},
    {"USER","SETCARETBLINKTIME",168,2},
    {"USER","GETCARETBLINKTIME",169,0},
    {"USER","GETCARETPOS",183,4},
    {"USER","CLIPCURSOR",16,4},
    {"USER","GETCLIPCURSOR",309,4},
    {"USER","SWAPMOUSEBUTTON",186,2},
    {"USER","GETKEYSTATE",106,2},
    {"USER","GETKEYBOARDSTATE",222,4},
    {"USER","SETKEYBOARDSTATE",223,4},
    {"USER","GETASYNCKEYSTATE",249,2},
    {"GDI","FILLRGN",40,6},
    {"GDI","INVERTRGN",42,4},
    {"GDI","PAINTRGN",43,4},
    {"GDI","SELECTCLIPRGN",44,4},
    {"GDI","COMBINERGN",47,8},
    {"GDI","CREATEBITMAPINDIRECT",49,4},
    {"GDI","CREATEBRUSHINDIRECT",50,4},
    {"GDI","CREATEFONTINDIRECT",57,4},
    {"GDI","CREATEPENINDIRECT",62,4},
    {"GDI","GETBITMAPBITS",74,10},
    {"GDI","GETDCORG",79,2},
    {"GDI","GETOBJECT",82,8},
    {"GDI","GETTEXTFACE",92,8},
    {"GDI","SETBITMAPBITS",106,10},
    {"GDI","UNREALIZEOBJECT",150,2},
    {"GDI","GETNEARESTCOLOR",154,6},
    {"GDI","CREATEDISCARDABLEBITMAP",156,6},
    {"GDI","GETBITMAPDIMENSION",162,2},
    {"GDI","SETBITMAPDIMENSION",163,6},
    {"GDI","GETCLIPRGN",173,2},
    {"GDI","SELECTBITMAP",195,4},
    {"GDI","GETCHARWIDTH",350,10},
    {"GDI","GETPHYSICALFONTHANDLE",352,2},
    {"GDI","GETASPECTRATIOFILTER",353,2},
    {"GDI","ISGDIOBJECT",462,2},
    {"GDI","GETBITMAPDIMENSIONEX",468,6},
    {"GDI","GETBRUSHORGEX",469,6},
    {"GDI","SETBITMAPDIMENSIONEX",478,10},
    {"GDI","SETVIEWPORTEXTEX",479,10},
    {"GDI","SETWINDOWEXTEX",481,10},
    {"GDI","GETASPECTRATIOFILTEREX",486,6},
    {"GDI","SCALEWINDOWEXT",16,10},
    {"GDI","SCALEVIEWPORTEXT",18,10},
    {"GDI","SCALEVIEWPORTEXTEX",484,14},
    {"GDI","SCALEWINDOWEXTEX",485,14},
    {"GDI","CREATEPQ",230,2},
    {"GDI","MINPQ",231,2},
    {"GDI","EXTRACTPQ",232,2},
    {"GDI","INSERTPQ",233,6},
    {"GDI","SIZEPQ",234,4},
    {"GDI","DELETEPQ",235,2},
    {"GDI","CREATEPATTERNBRUSH",60,2},
    {"KERNEL","GETINSTANCEDATA",54,6},
    {"KERNEL","GETCODEHANDLE",93,4},
    {"KERNEL","OUTPUTDEBUGSTRING",115,4},
    {"KERNEL","OLDYIELD",117,0},
    {"KERNEL","GETEXEPTR",133,2},
    {"KERNEL","GETEXPWINVER",167,2},
    {"KERNEL","ISROMMODULE",323,2},
    {"KERNEL","ISSHAREDSELECTOR",345,2},
    {"USER","LOADMENU",150,6},
    {"USER","GETSYSTEMMENU",156,4},
    {"USER","LOADBITMAP",175,6},
    {"USER","UNREGISTERCLASS",403,6},
    {"USER","GETCLASSINFO",404,10},
    {"KERNEL","_LCREAT",83,6},
    {"KERNEL","_LWRITE",86,8},
    {"KERNEL","_HREAD",349,10},
    {"KERNEL","_HWRITE",350,10},
    {"KERNEL","LOCALINIT",4,6},
    {"KERNEL","GETHEAPSPACES",138,2},
    {"KERNEL","SETHANDLECOUNT",199,2},
    {"KERNEL","DIRECTEDYIELD",150,2},
    {"KERNEL","POSTEVENT",31,2},
    {"KERNEL","SETPRIORITY",32,4},
    {"KERNEL","ISTASKLOCKED",122,0},
    {"KERNEL","LOCKCURRENTTASK",33,2},
    {"GDI","CREATEFONT",56,30},
    {"GDI","EXTTEXTOUT",351,22},
    {"GDI","ROUNDRECT",28,14},
    {"GDI","POLYGON",36,8},
    {"GDI","POLYPOLYGON",450,12},
    {"GDI","CREATEPALETTE",360,4},
    {"GDI","GETPALETTEENTRIES",363,10},
    {"GDI","SETPALETTEENTRIES",364,10},
    {"GDI","GETNEARESTPALETTEINDEX",370,6},
    {"GDI","RESIZEPALETTE",368,4},
    {"USER","SELECTPALETTE",282,6},
    {"USER","REALIZEPALETTE",283,2},
    {"KERNEL","ALLOCSELECTOR",175,2},
    {"KERNEL","FREESELECTOR",176,2},
    {"KERNEL","SETSELECTORLIMIT",189,6},
    {"KERNEL","ALLOCSELECTORARRAY",206,2},
    {"KERNEL","ALLOCCSTODSALIAS",170,2},
    {"KERNEL","SETSELECTORBASE",187,6},
    {"USER","ANYPOPUP",52,0},
    {"USER","CHECKRADIOBUTTON",96,8},
    {"USER","POSTAPPMESSAGE",116,10},
    {"USER","INVALIDATERGN",126,6},
    {"USER","VALIDATERGN",128,4},
    {"USER","ENDMENU",187,0},
    {"USER","GETUPDATERECT",190,8},
    {"USER","INSENDMESSAGE",192,0},
    {"USER","GETUPDATERGN",237,6},
    {"USER","SETMESSAGEQUEUE",266,2},
    {"USER","GETQUEUESTATUS",334,2},
    {"USER","GETINPUTSTATE",335,0},
    {"USER","GETPRIORITYCLIPBOARDFORMAT",402,6},
    {"USER","INSERTMENU",410,12},
    {"USER","MODIFYMENU",414,12},
    {"USER","WVSPRINTF",421,12},
    {"USER","DRAWFOCUSRECT",466,6},
    {"GDI","SETDIBITS",440,18},
    {"GDI","GETDIBITS",441,18},
    {"GDI","CREATEDIBITMAP",442,20},
    {"GDI","CREATEDIBPATTERNBRUSH",445,4},
    {"USER","CLOSEWINDOW",43,2},
    {"USER","OPENICON",44,2},
    {"USER","GETWINDOWPLACEMENT",370,6},
    {"USER","SETWINDOWPLACEMENT",371,6},
    {"USER","DRAWTEXT",85,14},
    {"USER","TABBEDTEXTOUT",196,20},
    {"USER","GETTABBEDTEXTEXTENT",197,14},
    {"USER","GETCLASSWORD",129,4},
    {"USER","SETCLASSWORD",130,6},
    {"USER","GETCLASSLONG",131,4},
    {"USER","SETCLASSLONG",132,8},
    {"USER","COPYICON",368,4},
    {"USER","COPYCURSOR",369,4},
    {"USER","DESTROYICON",457,2},
    {"USER","DESTROYCURSOR",458,2},
    {"USER","CALLWINDOWPROC",122,14},
    {"USER","DIALOGBOXINDIRECT",218,10},
    {"USER","DIALOGBOXINDIRECTPARAM",240,14},
    {"USER","LOADMENUINDIRECT",220,4},
    {"USER","MAPDIALOGRECT",103,6},
    {"USER","MESSAGEBEEP",104,2},
    {"USER","REDRAWWINDOW",290,10}
};
_Static_assert((int)NE_APIS<=NE_LIMIT && (int)NE_LIMIT<NE_RETURN,"gate space");
enum { WM_CREATE=1,WM_DESTROY=2,WM_PAINT=15,WM_CLOSE=16,WM_QUIT=18,WM_COMMAND=273,
       WINDOW=1,BUTTON=2,DC=3 };
static unsigned ptr(PC *p,unsigned a,unsigned count,int write) {
    return ne_address(p,word(p,a+2),word(p,a),count,write);
}
static int string(PC *p,unsigned a,char *dest,unsigned cap) {
    unsigned off=word(p,a),sel=word(p,a+2);
    for(unsigned i=0;i<cap;i++) {
        unsigned b=ne_address(p,sel,off+i,1,0);
        if(!b) return -1;
        dest[i]=p->ram[b];
        if(!dest[i]) return (int)i;
    }
    dest[cap-1]=0;
    fault(p,BAD_MEM,(sel<<16)|off);return -1;
}
static int executable_address(PC *p,unsigned sel,unsigned ip) {
    for(unsigned i=0;i<p->ne.nseg;i++) {
        NESegment *s=p->ne.seg+i;
        if(sel==s->sel&&s->code&&ip<s->file) return 1;
    }
    fault(p,BAD_MEM,(sel<<16)|ip);return 0;
}
/* Suspend the caller until a real guest RETF 10 reaches NE_RETURN.
   Keep the CREATESTRUCT alive on the guest stack during WM_CREATE. */
static void callback(PC *p,unsigned msg,unsigned wp,unsigned low,unsigned high,unsigned create) {
    NE *n=&p->ne;
    unsigned sp=p->r[SP],base=ne_address(p,n->data,0,n->top,1);
    if(!base||n->depth>=4||sp<n->stack+14+(create?34:0)) {fault(p,BAD_MEM,sp);return;}
    NEFrame *f=&n->frame[n->depth++];
    *f=(NEFrame){p->s[CS],p->ip,sp,sp,p->s[DS],p->s[ES],p->r[AX],p->r[DX],0};
    if(create) {
        sp-=34;f->sp=sp;
        /* CreateWindow's Pascal argument layout already matches the
           first 30 bytes of CREATESTRUCT. The two ranges overlap. */
        uint8_t temp[30];
        for(int i=0;i<30;i++) temp[i]=p->ram[create+i];
        for(int i=0;i<30;i++) p->ram[base+sp+i]=temp[i];
        putw16(p,base+sp+30,n->extended);putw16(p,base+sp+32,n->extended>>16);
        low=sp;high=n->data;
    }
    unsigned args[]={NE_RETURN,NE_GATE,low,high,wp,msg,WINDOW};
    sp-=14;
    for(int i=0;i<7;i++) putw16(p,base+sp+i*2,args[i]);
    p->r[SP]=sp;p->s[DS]=n->data;
    p->s[CS]=n->proc_cs;p->ip=n->proc;
    n->callbacks++;
    if(msg==WM_COMMAND) n->commands++;
}
#include "wkernel.h"
#include "wuser.h"
#include "wgdi.h"
#include "wqueue.h"
#include "wstrings.h"
#include "wextras.h"
#include "wdialog.h"
#include "wobjects.h"
#include "wlayout.h"
static void show_state(NE *n,unsigned cmd) {
    if(cmd==2||cmd==6||cmd==7) n->mode=2;
    else if(cmd==3) {
        if(n->mode!=3&&!n->normal.w) n->normal=n->window;
        n->window=(Box){0,0,512,342};n->mode=3;
    } else if(cmd) {
        if(n->normal.w) {n->window=n->normal;n->normal=(Box){0};}
        n->mode=1;
    }
    n->visible=!!cmd;n->dirty=1;
}
static void gate(PC *p) {
    NE *n=&p->ne;
    unsigned api=p->ip,sp=p->r[SP],a=ne_address(p,n->data,sp,0,1);
    if(!a) return;
    if(api==NE_RETURN&&n->depth) {
        NEFrame *f=&n->frame[--n->depth];
        if(f->sp!=sp) {fault(p,BAD_MEM,sp);return;}
        p->s[CS]=f->cs;p->ip=f->ip;p->r[SP]=f->restore;
        p->s[ES]=f->es;p->s[DS]=f->ds;if(!f->send) {p->r[AX]=f->ax;p->r[DX]=f->dx;}
        if(f->send==2&&n->modal) {
            if(n->dialogs[n->modal-1].end) modal_restore(p);
            else p->waiting=1;
        }
        return;
    }
    if(api>=NE_APIS||!ne_bound(&n->imports,api)) {fault(p,BAD_API,api);return;}
    const NEImport *entry=ne_imports+api;
    unsigned bytes=entry->bytes;
    if(sp+4+(api==FORMAT?8:bytes)>n->top||!ne_address(p,n->data,sp,4+(api==FORMAT?8:bytes),0)) {fault(p,BAD_MEM,sp);return;}
    if(api==GET_MESSAGE&&find_event(n,word(p,a+8),word(p,a+6),word(p,a+4))==n->used&&!n->quit) {p->waiting=1;return;}
    n->last_api=api;n->calls++;ne_bind(&n->seen,api);
    unsigned ret=word(p,a),cs=word(p,a+2),result=1,v=0,msg=0,wp=0,l=0,h=0;
    if(!executable_address(p,cs,ret)) return;
    a+=4;
    #define ARG(i) word(p,a+(i))
    #define LONGARG(i) farval(p,a+(i))
    if((api>=W_LOCALALLOC&&api<=W_GLOBALCOMPACT)||api==W_GLOBALHANDLENORIP||
        api==W_GLOBALWIRE||api==W_GLOBALUNWIRE||(api>=W_GLOBALPAGELOCK&&api<=W_GLOBALUNFIX))
        result=heap_call(p,api,a);
    else if((api>=W_FINDRESOURCE&&api<=W_SIZEOFRESOURCE)||api==W_LOADSTRING)
        result=res_call(p,api,a);
    else if((api>=W__LCLOSE&&api<=W__LOPEN)||(api>=W__LCREAT&&api<=W__HWRITE)) result=file_call(p,api,a);
    else if((api>=W_FREEMODULE&&api<=W_GETPROCADDRESS)||api==W_LOADLIBRARY||api==W_FREELIBRARY)
        result=module_call(p,api,a);
    else if((api>=W_LSTRCMP&&api<=W_ANSIPREV)||api==W_LSTRCPY||api==W_LSTRCAT||api==W_LSTRCPYN)
        result=string_call(p,api,a);
    else if((api>=W_INITATOMTABLE&&api<=W_GETATOMNAME)||(api>=W_GLOBALADDATOM&&api<=W_GLOBALGETATOMNAME)||
            api==W_REGISTERWINDOWMESSAGE||api==W_REGISTERCLIPBOARDFORMAT||api==W_GETCLIPBOARDFORMATNAME)
        result=atom_call(p,api,a);
    else if(api>=W_REMOVEPROP&&api<=W_SETPROP) result=prop_call(p,api,a);
    else if((api>=W_ISMENU&&api<=W_GETMENUCHECKMARKDIMENSIONS)||api==W_GETMENUSTATE||
        api==W_GETMENUITEMCOUNT||api==W_GETMENUITEMID||api==W_ENABLEMENUITEM)
        result=menu_call(p,api,a,bytes);
    else if((api>=W_OPENCLIPBOARD&&api<=W_ENUMCLIPBOARDFORMATS)||api==W_ISCLIPBOARDFORMATAVAILABLE||api==W_GETOPENCLIPBOARDWINDOW)
        result=clipboard_call(p,api,a);
    else if(api==W_SETDLGITEMINT||api==W_GETDLGITEMINT||api==W_SENDDLGITEMMESSAGE)
        result=controls(p,api,a);
    else if((api>=W_CREATEPALETTE&&api<=W_REALIZEPALETTE)||(api==W_DELETEOBJECT&&ARG(0)>=0x600&&ARG(0)<0x603))
        result=palette_call(p,api,a,bytes);
    else if(api==W_POLYGON||api==W_POLYPOLYGON) result=polygon_call(p,api,a,bytes);
    else if(api>=W_FILLRGN&&api<=W_CREATEPATTERNBRUSH&&api!=W_SELECTBITMAP)
        result=object_call(p,api,a,bytes);
    else if(api>=W_WINDOWFROMPOINT&&api<=W_GETASYNCKEYSTATE&&api!=W_CREATEWINDOWEX)
        result=user_extra(p,api,a,bytes);
    else switch(api) {
    case W_ALLOCSELECTOR:case W_FREESELECTOR:case W_SETSELECTORBASE:case W_SETSELECTORLIMIT:
    case W_ALLOCCSTODSALIAS:case W_ALLOCSELECTORARRAY:result=selector_call(p,api,a);break;
    case W_INSERTMENU:case W_MODIFYMENU:result=menu_call(p,api,a,bytes);break;
    case W_GETPRIORITYCLIPBOARDFORMAT:
        result=n->format?65535:0;
        if(n->format&&ARG(0)&&ARG(0)<=32767) {
            v=ptr(p,a+2,ARG(0)*2,0);
            if(!v) goto bad;
            for(unsigned i=0;i<ARG(0);i++) if(word(p,v+2*i)==n->format) {result=n->format;break;}
        }
        break;
    case W_CHECKRADIOBUTTON:
        result=ARG(6)==WINDOW&&ARG(4)<=ARG(0)&&ARG(0)<=ARG(2)&&control_id(n,ARG(0));
        if(result) for(unsigned i=0;i<n->children;i++) {
            WControl *c=n->control+i;
            if(c->id>=ARG(4)&&c->id<=ARG(2)) c->checked=c->id==ARG(0);
        }
        n->dirty=1;break;
    case W_ENDMENU:result=!!n->menu_open;n->menu_open=0;n->dirty=1;break;
    case W_ANYPOPUP:result=!!n->modal;break;
    case W_INSENDMESSAGE:result=n->depth&&n->frame[n->depth-1].send==1;break;
    case W_SETMESSAGEQUEUE:
        result=ARG(0)&&ARG(0)<=NE_EVENTS&&ARG(0)>=n->used;
        if(result) n->queue_limit=ARG(0);
        break;
    case W_GETQUEUESTATUS:case W_GETINPUTSTATE:
        v=0;
        for(unsigned i=0;i<n->used;i++) v|=event_type(n->event[i]);
        if(api==W_GETINPUTSTATE) result=!!(v&5);
        else {result=pack(n->new_events&ARG(0),v&ARG(0));n->new_events&=~ARG(0);}
        break;
    case W_POSTAPPMESSAGE:result=ARG(8)==n->task&&post(p,0,ARG(6),ARG(4),ARG(0),ARG(2));break;
    case W_INVALIDATERGN:case W_VALIDATERGN:case W_GETUPDATERGN:case W_GETUPDATERECT:{
        if(ARG(bytes-2)!=WINDOW) {result=0;break;}
        unsigned j=find_event(n,WINDOW,WM_PAINT,WM_PAINT);
        int dirty=j<n->used;
        WRect r=dirty?(WRect){0,0,n->window.w-8,n->window.h-24}:(WRect){0};
        if(api==W_GETUPDATERECT) {
            if(LONGARG(2)) write_rect(p,a+2,r);
            result=dirty;break;
        }
        unsigned id=ARG(bytes-4);
        WObject *o=object(n,id);
        if((id||api==W_GETUPDATERGN)&&(!o||o->type!=REGION)) {result=0;break;}
        if(api==W_GETUPDATERGN) {o->box=(Box){0,0,r.r,r.b};result=dirty?2:1;}
        else if(api==W_INVALIDATERGN) result=post(p,WINDOW,WM_PAINT,0,0,0);
        else if(dirty) remove_event(n,j);
        break;
    }
    case W_CREATEFONT:{
        char face[32]="System";
        if(LONGARG(0)&&string(p,a,face,sizeof face)<0) goto bad;
        result=create_object(n,(WObject){.type=FONT});
        if(result) {
            uint8_t *attr=p->attributes[result-0x200];
            for(int i=0;i<5;i++) {attr[i*2]=ARG(28-i*2);attr[i*2+1]=ARG(28-i*2)>>8;}
            for(int i=0;i<8;i++) attr[10+i]=ARG(18-i*2);
            for(int i=0;i<32;i++) attr[18+i]=face[i];
        }
        break;
    }
    case W_GETHEAPSPACES:
        result=n->heap;
        for(int i=0;i<NE_BLOCKS;i++) result-=n->local[i].size;
        result=pack(result,n->heap);break;
    case W_LOCALINIT:
        result=(!ARG(4)||ARG(4)==n->data)&&ARG(2)==n->top&&ARG(0)>n->top&&ARG(0)<=n->top+n->heap;
        if(result) {
            for(unsigned i=0;i<NE_BLOCKS;i++) if(n->local[i].handle) result=0;
            if(result) n->heap=ARG(0)-n->top;
        }
        break;
    case W_SETHANDLECOUNT:result=n->handles=smaller(13,larger(5,ARG(0)));break;
    case W_LOCKCURRENTTASK:n->locked=ARG(0)?n->task:0;result=n->locked;break;
    case W_ISTASKLOCKED:result=n->locked;break;
    case W_POSTEVENT:
        result=!ARG(0)||ARG(0)==n->task;
        if(result&&n->posted!=65535) n->posted++;
        break;
    case W_SETPRIORITY:
        if(!ARG(2)||ARG(2)==n->task) n->priority=larger(-32,smaller(15,(int16_t)n->priority+(int16_t)ARG(0)));
        result=n->priority;break;
    case W_SYSTEMHEAPINFO:{
        v=ptr(p,a,12,1);
        if(!v||farval(p,v)!=12) {result=0;break;}
        unsigned free_objects=0;
        for(unsigned i=0;i<32;i++) if(!n->objects[i].type) free_objects++;
        putw16(p,v+4,(NE_CHILDREN-n->children)*100/NE_CHILDREN);
        putw16(p,v+6,free_objects*100/32);
        putw16(p,v+8,0);putw16(p,v+10,0);break;
    }
    case W_GETKBCODEPAGE:result=437;break;
    case W_GETNUMTASKS:result=n->tasks?n->tasks:1;break;
    case W_GETCURRENTTASK:result=n->task;break;
    case W_ISTASK:result=ARG(0)==n->task;break;
    case W_GETTASKDS:result=n->data;break;
    case W_GETCURRENTPDB:result=p->psp;break;
    case W_GETDOSENVIRONMENT:result=pack(0,p->psp-8);break;
    case W_GETWINFLAGS:result=0x12;break;
    case W_GETEXEVERSION:case W_GETEXPWINVER:result=n->version;break;
    case W_GETEXEPTR:result=ARG(0)==n->task||ARG(0)==n->data?n->data:0;break;
    case W_GETCODEHANDLE:
        result=0;
        for(unsigned i=0;i<n->nseg;i++) if(n->seg[i].code&&n->seg[i].sel==ARG(2)&&ARG(0)<n->seg[i].file) result=ARG(2);
        break;
    case W_GETINSTANCEDATA:
        result=ARG(4)==n->data&&ne_map(p,n->data,ARG(2),ARG(0),1)?ARG(0):0;break;
    case W_OUTPUTDEBUGSTRING:
        if(string(p,a,p->output,sizeof p->output)<0) goto bad;
        break;
    case W_LOADMENU:case W_LOADMENUINDIRECT:result=load_menu(p,LONGARG(0),api==W_LOADMENUINDIRECT);n->menu_created=result;break;
    case W_UNREGISTERCLASS:{
        char name[32];
        if(string(p,a+2,name,sizeof name)<=0||compare(name,n->class_name)||n->visible) {result=0;break;}
        n->class_name[0]=0;n->proc_cs=n->proc=0;break;
    }
    case W_GETCLASSINFO:{
        char name[32];
        if(string(p,a+4,name,sizeof name)<=0||compare(name,n->class_name)) {result=0;break;}
        v=ptr(p,a,26,1);if(!v) goto bad;
        memcpy(p->ram+v,n->cls,26);putw16(p,v+2,n->proc);putw16(p,v+4,n->proc_cs);
        putw16(p,v+8,n->extra_size);putw16(p,v+10,n->data);
        putw16(p,v+22,ARG(4));putw16(p,v+24,ARG(6));break;
    }
    case W_GETWINDOWSDIRECTORY:case W_GETSYSTEMDIRECTORY:
        result=copy_out(p,LONGARG(2),api==W_GETWINDOWSDIRECTORY?"C:\\WINDOWS":"C:\\WINDOWS\\SYSTEM",ARG(0));break;
    case W_GETDRIVETYPE:result=ARG(0)<2?2:ARG(0)<4?3:0;break;
    case W_SETERRORMODE:result=n->error_mode;n->error_mode=ARG(0);break;
    case W_MAKEPROCINSTANCE:result=LONGARG(2);break;
    case W_FREEPROCINSTANCE:break;
    case W_GETFREESPACE:result=hole(p,0,0,0);break;
    case W_LOCALHEAPSIZE:result=n->heap;break;
    case W_LOCALCOUNTFREE:
        result=n->heap;for(int i=0;i<NE_BLOCKS;i++) result-=n->local[i].size;break;
    case W_ISBADREADPTR:case W_ISBADWRITEPTR:
        result=ARG(0)&&!mapped(p,LONGARG(2),ARG(0),api==W_ISBADWRITEPTR);break;
    case W_ISBADHUGEREADPTR:case W_ISBADHUGEWRITEPTR:
        result=LONGARG(0)&&!mapped(p,LONGARG(4),LONGARG(0),api==W_ISBADHUGEWRITEPTR);break;
    case W_ISBADCODEPTR:
        result=1;
        for(unsigned i=0;i<n->nseg;i++) if(n->seg[i].sel==ARG(2)&&n->seg[i].code&&ARG(0)<n->seg[i].file) result=0;
        break;
    case W_ISBADSTRINGPTR:
        result=0;
        for(unsigned i=0;i<ARG(0);i++) {
            v=ne_map(p,ARG(4),ARG(2)+i,1,0);
            if(!v) {result=1;break;}
            if(!p->ram[v]) break;
        }
        break;
    case W_HMEMCPY:{
        unsigned size=LONGARG(0),src=ptr(p,a+4,size,0),dst=ptr(p,a+8,size,1);
        if(src&&dst) move_bytes(p->ram+dst,p->ram+src,size);
        break;
    }
    case W_GETSELECTORBASE:case W_GETSELECTORLIMIT:{
        result=ne_map(p,ARG(0),0,1,0);
        if(result&&api==W_GETSELECTORLIMIT) {
            unsigned x=0;
            for(unsigned bit=32768;bit;bit>>=1) if(ne_map(p,ARG(0),x|bit,1,0)) x|=bit;
            result=x;
        }
        break;
    }
    case W_ISDBCSLEADBYTE:result=0;break;
    case W_DIRECTEDYIELD:case W_YIELD:case W_OLDYIELD:n->yielded=1;result=0;break;
    case W_MULDIV:{
        int d=(int16_t)ARG(0),x=(int16_t)ARG(2)*(int16_t)ARG(4);
        int neg=(x<0)!=(d<0);
        if(x<0) x=-x;
        if(d<0) d=-d;
        x=d?(x+d/2)/d:32768;
        result=x>32767?0x8000:(uint16_t)(neg?-x:x);break;
    }
    case INIT_TASK:
        p->s[ES]=p->psp;p->r[BX]=129;
        p->r[DI]=n->data;p->r[SI]=0;
        putw16(p,ne_address(p,n->data,0,16,1)+10,n->stack);
        putw16(p,ne_address(p,n->data,0,16,1)+12,n->top);
        putw16(p,ne_address(p,n->data,0,16,1)+14,n->stack);
        break;
    case WAIT_EVENT:if(n->posted) {n->posted--;result=0;}else n->yielded=1;break;
    case INIT_APP:result=ARG(0)==n->data;break;
    case GET_VERSION:result=0x0a03;break;
    case GET_MODULE:{
        unsigned size=ARG(0);
        v=ptr(p,a+2,size,1);
        if(!v||!size) goto bad;
        result=0;
        while(result+1<size&&n->path[result]) {
            p->ram[v+result]=n->path[result];result++;
        }
        p->ram[v+result]=0;break;
    }
    case LENGTH:{
        char buf[256];
        result=string(p,a,buf,sizeof buf);break;
    }
    case W_LOADICON:case CURSOR:case W_COPYICON:case W_COPYCURSOR:case W_DESTROYICON:case W_DESTROYCURSOR:
        result=image_handle(p,api,a);break;
    case W_GETCLASSWORD:case W_GETCLASSLONG:case W_SETCLASSWORD:case W_SETCLASSLONG:
        result=class_value(p,api,a);break;
    case W_DRAWTEXT:case W_TABBEDTEXTOUT:case W_GETTABBEDTEXTEXTENT:
        result=layout_call(p,api,a);break;
    case W_MAPDIALOGRECT:
        v=ptr(p,a,8,1);
        if(!v||!valid_window(n,ARG(4))) {result=0;break;}
        for(int i=0;i<8;i+=2) putw16(p,v+i,2*word(p,v+i));
        break;
    case W_MESSAGEBEEP:n->beep=n->time+120;break;
    case W_REDRAWWINDOW:{
        unsigned flags=ARG(0),region=ARG(2);
        if(ARG(8)!=WINDOW||(region&&obj_type(n,region)!=REGION)||(LONGARG(4)&&!ptr(p,a+4,8,0))) {result=0;break;}
        unsigned j=find_event(n,WINDOW,WM_PAINT,WM_PAINT);
        if((flags&8)&&j<n->used) remove_event(n,j);
        if(flags&1) result=post(p,WINDOW,WM_PAINT,0,0,0);
        j=find_event(n,WINDOW,WM_PAINT,WM_PAINT);
        if((flags&256)&&j<n->used) {remove_event(n,j);msg=WM_PAINT;}
        break;
    }
    case W_CALLWINDOWPROC:{
        unsigned ip=ARG(10),sel=ARG(12),target=ARG(8);
        if(!executable_address(p,sel,ip)) return;
        wp=ARG(4);l=ARG(0);h=ARG(2);msg=ARG(6);
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
        callback(p,msg,wp,l,h,0);
        if(p->stop) return;
        putw16(p,ne_address(p,n->data,p->r[SP]+12,2,1),target);
        p->ip=ip;p->s[CS]=sel;n->frame[n->depth-1].send=1;
        return;
    }
    case W_GETSTOCKOBJECT:result=ARG(0)<=16?0x100+ARG(0):0;break;
    case W_GETPROFILEINT:case W_GETPROFILESTRING:case W_WRITEPROFILESTRING:
    case W_GETPRIVATEPROFILEINT:case W_GETPRIVATEPROFILESTRING:case W_WRITEPRIVATEPROFILESTRING:
        result=profile_call(p,api,a);break;
    case REGISTER:
        v=ptr(p,a,26,0);
        if(!v||n->proc_cs) goto bad;
        if(farval(p,v+18)) n->menu=load_menu(p,farval(p,v+18),0);
        if(word(p,v+6)>64) goto bad;
        memset(n->cls,0,sizeof n->cls);memcpy(n->cls,p->ram+v,26);
        n->extra_size=smaller(word(p,v+8),sizeof n->extra);
        n->proc=word(p,v+2);n->proc_cs=word(p,v+4);
        if(!executable_address(p,n->proc_cs,n->proc)||
           string(p,v+22,n->class_name,sizeof n->class_name)<=0) goto bad;
        break;
    case W_CREATEWINDOWEX:case CREATE:{
        n->extended=api==W_CREATEWINDOWEX?LONGARG(30):0;
        char name[32];
        Box b={(int16_t)ARG(16),(int16_t)ARG(14),(int16_t)ARG(12),(int16_t)ARG(10)};
        if(b.x==-32768) {b.x=32;b.y=36;}
        if(b.w==-32768) {b.w=360;b.h=216;}
        if(string(p,a+26,name,sizeof name)<=0||b.w<0||b.h<0) goto bad;
        if(ARG(8)==WINDOW&&(!compare(name,"BUTTON")||!compare(name,"EDIT")||!compare(name,"STATIC")||!compare(name,"SCROLLBAR"))&&n->window.w&&n->children<8) {
            unsigned i=n->children++;
            result=BUTTON+i;n->control[i].box=b;n->control[i].id=ARG(6);n->control[i].style=ARG(18);
            n->control[i].edit=!compare(name,"EDIT")?1:!compare(name,"STATIC")?2:!compare(name,"SCROLLBAR")?3:0;
            if(LONGARG(22)&&string(p,a+22,window_text(n,result),32)<0) goto bad;
            if(!i) {n->id=ARG(6);n->child=b;}
        } else if(!ARG(8)&&!compare(name,n->class_name)&&n->proc_cs&&!n->window.w) {
            if(string(p,a+22,n->title,sizeof n->title)<0||b.w<48||b.h<32) goto bad;
            n->style=LONGARG(18);n->focus=WINDOW;
            n->window=b;result=WINDOW;msg=WM_CREATE;
        } else goto bad;
        break;
    }
    case W_ISICONIC:case W_ISZOOMED:
        result=ARG(0)==WINDOW&&n->mode==(unsigned)(api==W_ISICONIC?2:3);break;
    case W_CLOSEWINDOW:case W_OPENICON:
        result=ARG(0)==WINDOW&&n->window.w&&(api==W_CLOSEWINDOW||n->mode==2);
        if(result) show_state(n,api==W_CLOSEWINDOW?2:9);
        break;
    case W_GETWINDOWPLACEMENT:case W_SETWINDOWPLACEMENT:{
        v=ptr(p,a,22,api==W_GETWINDOWPLACEMENT);
        if(!v||ARG(4)!=WINDOW||word(p,v)!=22) {result=0;break;}
        if(api==W_GETWINDOWPLACEMENT) {
            Box b=n->normal.w?n->normal:n->window;
            memset(p->ram+v+2,0,12);putw16(p,v+4,n->visible?(n->mode?n->mode:1):0);
            putw16(p,v+14,b.x);putw16(p,v+16,b.y);putw16(p,v+18,b.x+b.w);putw16(p,v+20,b.y+b.h);
        } else {
            int x=(int16_t)word(p,v+14),y=(int16_t)word(p,v+16);
            int w=(int16_t)word(p,v+18)-x,height=(int16_t)word(p,v+20)-y;
            if(w<48||height<32||w>32767||height>32767) {result=0;break;}
            n->normal=(Box){0};n->mode=1;n->window=(Box){x,y,w,height};show_state(n,word(p,v+4));
        }
        break;
    }
    case SHOW:
        if(ARG(2)>=BUTTON&&valid_window(n,ARG(2))) {
            result=!n->control[ARG(2)-BUTTON].hidden;
            n->control[ARG(2)-BUTTON].hidden=!ARG(0);n->dirty=1;break;
        }
        if(ARG(2)!=WINDOW||!n->window.w) goto bad;
        result=n->visible;show_state(n,ARG(0));
        if(n->visible) {
            if(n->menu&&!result) post(p,WINDOW,5,0,n->window.w-8,n->window.h-40);
            enqueue(p,WM_PAINT);
        }
        break;
    case W_SETWINDOWPOS:case W_MOVEWINDOW:{
        unsigned flags=api==W_MOVEWINDOW?0:ARG(0);
        unsigned id=ARG(bytes-2);
        if(!valid_window(n,id)) {result=0;break;}
        if(id!=WINDOW) {
            Box *b=&n->control[id-BUTTON].box;
            if(!(flags&2)) {b->x=(int16_t)ARG(8);b->y=(int16_t)ARG(6);}
            if(!(flags&1)) {b->w=ARG(4);b->h=ARG(2);}
            n->dirty=1;break;
        }
        if(!(flags&2)) {n->window.x=(int16_t)ARG(8);n->window.y=(int16_t)ARG(6);}
        if(!(flags&1)) {n->window.w=larger(48,ARG(4));n->window.h=larger(32,ARG(2));}
        if(flags&64) n->visible=1;
        if(flags&128) n->visible=0;
        if(n->visible&&!(flags&1)) enqueue(p,WM_PAINT);
        n->dirty=1;break;
    }
    case W_GETMENU:result=n->menu;break;
    case W_DRAWMENUBAR:n->dirty=1;break;
    case W_GETTICKCOUNT:case W_GETCURRENTTIME:result=n->time;break;
    case W_GETMESSAGETIME:result=n->message_time;break;
    case W_GETMESSAGEPOS:result=pack(n->mx,n->my);break;
    case W_SETTIMER:
        if(LONGARG(0)||ARG(8)!=WINDOW) {result=0;break;}
        n->interval=larger(ARG(4),10);n->deadline=n->time+n->interval;
        result=n->timer=ARG(6)?ARG(6):1;break;
    case W_KILLTIMER:
        result=ARG(2)==WINDOW&&n->interval&&n->timer==ARG(0);
        if(result) n->interval=0;
        break;
    case W_SENDMESSAGE:case W_POSTMESSAGE:
        if(ARG(8)!=WINDOW) {result=0;break;}
        if(api==W_POSTMESSAGE) result=post(p,WINDOW,ARG(6),ARG(4),ARG(0),ARG(2));
        else {msg=ARG(6);wp=ARG(4);l=ARG(0);h=ARG(2);result=0;}
        break;
    case W_WAITMESSAGE:
        if(!n->used&&!n->quit) {p->waiting=1;return;}
        break;
    case W_PEEKMESSAGE:case GET_MESSAGE:{
        unsigned skip=api==W_PEEKMESSAGE?2:0;
        unsigned j=find_event(n,ARG(skip+4),ARG(skip+2),ARG(skip));
        if(!n->quit&&j==n->used) {result=0;break;}
        v=ptr(p,a+6+skip,18,1);
        if(!v) goto bad;
        putw16(p,v,n->quit?0:n->param[j][0]);putw16(p,v+2,n->quit?WM_QUIT:n->event[j]);
        for(int i=1;i<4;i++) putw16(p,v+2+2*i,n->quit?(i==1?n->exit_code:0):n->param[j][i]);
        n->message_time=n->quit?n->time:n->stamp[j];
        putw16(p,v+10,n->message_time);putw16(p,v+12,n->message_time>>16);
        putw16(p,v+14,n->mx);putw16(p,v+16,n->my);
        if(!n->quit&&(!skip||(ARG(0)&1))) remove_event(n,j);
        result=skip||!n->quit;break;
    }
    case TRANSLATE:
        v=ptr(p,a,18,0);
        result=v&&word(p,v+2)==256&&post(p,word(p,v),258,word(p,v+4),1,0);break;
    case DISPATCH:
        v=ptr(p,a,18,0);
        if(!v||word(p,v)!=WINDOW) goto bad;
        msg=word(p,v+2);wp=word(p,v+4);l=word(p,v+6);h=word(p,v+8);
        result=0;break;
    case DEFAULT_PROC:
        if(ARG(6)==WM_CLOSE) {n->visible=0;msg=WM_DESTROY;}
        result=0;break;
    case INVALIDATE:
        if(ARG(6)!=WINDOW) goto bad;
        enqueue(p,WM_PAINT);break;
    case BEGIN_PAINT:
        v=ptr(p,a,32,1);
        if(!v||ARG(4)!=WINDOW||n->painting) goto bad;
        for(int i=0;i<32;i++) p->ram[v+i]=0;
        putw16(p,v,DC);putw16(p,v+2,1);
        putw16(p,v+8,n->window.w-8);putw16(p,v+10,n->window.h-24);
        n->painting=1;n->dc[0]=default_dc();n->dc_live|=1;n->runs=0;n->text[0]=0;result=DC;break;
    case FORMAT:result=win_format(p,LONGARG(0),LONGARG(4),pack(sp+12,n->data),n->top-sp-12);break;
    case W_WVSPRINTF:result=win_format(p,LONGARG(8),LONGARG(4),LONGARG(0),65536u-ARG(0));break;
    case W_GETDIBITS:case W_SETDIBITS:case W_CREATEDIBITMAP:case W_CREATEDIBPATTERNBRUSH:case W_LOADBITMAP:
        result=dib_call(p,api,a);break;
    case W_DRAWFOCUSRECT:{
        WDC *d=lookup_dc(n,ARG(4));WRect r=read_rect(p,a);
        if(!d||empty(r)) {result=0;break;}
        Box bounds=device(n,d);
        for(int y=larger(0,r.y);y<smaller(bounds.h,r.b);y++)
            for(int x=larger(0,r.x);x<smaller(bounds.w,r.r);x++) {
                if(x!=r.x&&x!=r.r-1&&y!=r.y&&y!=r.b-1) continue;
                if(!((x+y)&1)) pixel(n,d,x,y,!pixel(n,d,x,y,-1));
            }
        break;
    }
    case W_LOADACCELERATORS:{
        unsigned r=find_res(p,9,LONGARG(0));
        result=0;
        if(r) for(unsigned i=0;i+5<=n->res[r-1].size;i+=5)
            if(p->ram[n->res[r-1].base+i]&128) {result=0x800+r;break;}
        break;
    }
    case W_TRANSLATEACCELERATOR:{
        unsigned r=ARG(4)-0x801;result=0;
        if(r>=n->nres||n->res[r].type!=0x8009||ARG(6)!=WINDOW) break;
        unsigned m=ptr(p,a,18,0);if(!m) goto bad;
        unsigned key=word(p,m+4),event=word(p,m+2);
        unsigned mods=(n->keys[16]&128?4:0)|(n->keys[17]&128?8:0)|(n->keys[18]&128?16:0);
        for(unsigned i=0;i+5<=n->res[r].size;i+=5) {
            unsigned x=n->res[r].base+i,flags=p->ram[x];
            if(word(p,x+1)==key&&((flags&1)?((event==256||event==260)&&(flags&28)==mods):
                ((event==258||event==262)&&(flags&16)==(mods&16)))) {
                msg=WM_COMMAND;wp=word(p,x+3);h=1;result=1;break;
            }
            if(flags&128) break;
        }
        break;
    }
    case W_EXTTEXTOUT:case TEXT_OUT:
        if(api==W_EXTTEXTOUT) {
            if(LONGARG(0)||ARG(14)) goto bad;
            a+=4;
        }
        if(!lookup_dc(n,ARG(bytes==22?16:10))||ARG(bytes==22?16:10)!=DC||ARG(0)>=sizeof n->text||n->runs>=12) goto bad;
        v=ptr(p,a+2,ARG(0),0);
        if(!v) goto bad;
        for(unsigned i=0;i<ARG(0);i++) n->text[i]=p->ram[v+i];
        n->text[ARG(0)]=0;n->tx=(int16_t)ARG(bytes==22?14:8);n->ty=(int16_t)ARG(bytes==22?12:6);
        n->run[n->runs].x=n->tx;n->run[n->runs].y=n->ty;
        for(unsigned i=0;i<=ARG(0);i++) n->run[n->runs].text[i]=n->text[i];
        n->runs++;n->dirty=1;break;
    case END_PAINT:
        if(!n->painting||ARG(4)!=WINDOW||!ptr(p,a,32,0)) goto bad;
        n->painting=0;n->dc_live&=~1u;n->dirty=1;n->paints++;break;
    case POST_QUIT:n->quit=1;n->exit_code=ARG(0);break;
    case MESSAGE_BOX:case W_DIALOGBOX:case W_DIALOGBOXPARAM:case W_DIALOGBOXINDIRECT:case W_DIALOGBOXINDIRECTPARAM:
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
        if(!modal_start(p,api,a)&&n->modal==3) fault(p,BAD_API,entry->ordinal);
        return;
    case W_ENDDIALOG:
        if(!n->modal) {result=0;break;}
        n->dialogs[n->modal-1].end=1;n->dialogs[n->modal-1].result=ARG(0);break;
    case W_VALIDATERECT:
        for(unsigned i=0;i<n->used;i++) if(n->event[i]==WM_PAINT) {remove_event(n,i);break;}
        break;
    case W_UPDATEWINDOW:
        if(ARG(0)!=WINDOW) {result=valid_window(n,ARG(0));break;}
        if(n->used&&n->event[n->head]==WM_PAINT) {
            remove_event(n,0);msg=WM_PAINT;
        }
        break;
    case W_DESTROYWINDOW:
        if(ARG(0)!=WINDOW) goto bad;
        n->visible=0;msg=WM_DESTROY;break;
    default:
        if((api>=W_SETRECT&&api<=W_UNIONRECT)||api==W_EQUALRECT) result=rect_call(p,api,a);
        else if(entry->dll[0]=='G'||(api>=W_GETDC&&api<=W_RELEASEDC)||(api>=W_FILLRECT&&api<=W_FRAMERECT))
            result=gdi_call(p,api,a,bytes);
        else result=window_call(p,api,a);
        break;
    }
    #undef ARG
    if(p->stop) return;
    p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
    p->r[AX]=result;p->r[DX]=api==INIT_TASK?1:result>>16;
    if(msg) {
        callback(p,msg,wp,l,h,(api==CREATE||api==W_CREATEWINDOWEX)?a:0);
        if(!p->stop&&api==W_SENDMESSAGE) n->frame[n->depth-1].send=1;
    }
    return;
bad:
    fault(p,BAD_API,entry->ordinal);
}
int ne_step(PC *p) {
    if(p->s[SS]!=p->ne.data||p->r[SP]<p->ne.stack||p->r[SP]>p->ne.top) {
        fault(p,BAD_MEM,((unsigned)p->s[SS]<<16)|p->r[SP]);return 0;
    }
    if(p->s[CS]==NE_GATE) {gate(p);return 0;}
    return executable_address(p,p->s[CS],p->ip);
}
Box ne_button(NE *n) {
    Box b=n->child;
    b.x+=n->window.x+4;b.y+=n->window.y+20;
    return b;
}
static int inside(Box b,int x,int y) {
    return x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h;
}
Box ne_control(NE *n,unsigned i) {
    Box b=n->control[i].box;
    b.x+=n->window.x+4;b.y+=n->window.y+20+(n->menu?16:0);return b;
}
Box ne_item(NE *n,unsigned i) {
    int pos=0;
    unsigned parent=n->item[i].parent;
    for(unsigned j=0;j<i;j++) pos+=n->item[j].parent==parent;
    int x=n->window.x+4,y=n->window.y+20;
    if(!parent) return (Box){x+pos*48,y,48,16};
    return (Box){x,y+16+pos*16,144,16};
}
void ne_input(PC *p,int key,int x,int y,int down) {
    NE *n=&p->ne;
    Box w=n->window,close={w.x+3,w.y+3,15,15};
    int move=n->mx!=x||n->my!=y;
    if(n->cursor_box.w) {
        Box b=n->cursor_box;
        x=larger(b.x,smaller(x,b.x+b.w-1));y=larger(b.y,smaller(y,b.y+b.h-1));
    }
    n->keys[n->swapped?2:1]=down?128:0;
    n->mx=x;n->my=y;
    if(n->modal) {dialog_input(p,key,x,y,down);return;}
    if(n->visible) {
        if(n->captured&&key!=27&&key!=-1) {
            int cx=x-w.x-4,cy=y-w.y-20-(n->menu?16:0);
            if(move) post(p,WINDOW,512,down,cx,cy);
            if(down!=n->pressed) post(p,WINDOW,down?513:514,down,cx,cy);
            n->pressed=down;return;
        }
        if(key==27) enqueue(p,WM_CLOSE);
        else if(key==9&&n->children) {
            n->focus=n->focus<BUTTON||n->focus+1>=BUTTON+n->children?BUTTON:n->focus+1;
            n->dirty=1;
        } else if(key>0&&n->focus>=BUTTON&&n->control[n->focus-BUTTON].edit==1) {
            char *s=window_text(n,n->focus);int j=0;
            while(s[j]) j++;
            if(key==8&&j) s[j-1]=0;
            else if(key>=32&&key<127&&j<31) {s[j]=key;s[j+1]=0;}
            n->dirty=1;
        } else if((key==13||key==' ')&&n->children) {
            unsigned id=n->focus>=BUTTON?n->focus:BUTTON;
            if(!(n->disabled>>id&1)) post(p,WINDOW,WM_COMMAND,n->control[id-BUTTON].id,id,0);
        } else if(key>0) post(p,WINDOW,256,key,1,0);
        if(down&&!n->pressed) {
            if(inside(close,x,y)) n->capture=2;
            else if(inside((Box){w.x,w.y,w.w,20},x,y)) {
                n->capture=3;n->dx=x-w.x;n->dy=y-w.y;
            } else {
                int taken=0;
                for(unsigned i=0;i<n->menu_count;i++) {
                    if(n->item[i].parent&&n->item[i].parent!=n->menu_open) continue;
                    if(!inside(ne_item(n,i),x,y)) continue;
                    if(n->item[i].flags&16) n->menu_open=n->menu_open==i+1?0:i+1;
                    else {
                        n->menu_open=0;
                        if(n->item[i].id&&!(n->item[i].flags&3)) n->capture=32+i;
                    }
                    taken=1;break;
                }
                if(!taken) {
                    n->menu_open=0;
                    for(unsigned i=0;i<n->children;i++) if(!n->control[i].hidden&&
                        !(n->disabled>>(BUTTON+i)&1)&&inside(ne_control(n,i),x,y)) {
                        n->focus=BUTTON+i;
                        if(!n->control[i].edit) n->capture=i?4+i:1;
                        break;
                    }
                }
            }
            n->dirty=1;
        } else if(!down&&n->pressed) {
            if(n->capture>=32) {
                unsigned i=n->capture-32;
                if(i<n->menu_count&&inside(ne_item(n,i),x,y)) post(p,WINDOW,WM_COMMAND,n->item[i].id,0,0);
            } else if(n->capture==1||n->capture>=4) {
                unsigned i=n->capture==1?0:n->capture-4;
                if(i<n->children&&inside(ne_control(n,i),x,y)) post(p,WINDOW,WM_COMMAND,n->control[i].id,BUTTON+i,0);
            }
            if(n->capture==2&&inside(close,x,y)) enqueue(p,WM_CLOSE);
            n->capture=0;n->dirty=1;
        }
        if(down&&n->capture==3&&(x-n->dx!=w.x||y-n->dy!=w.y)) {
            n->window.x=larger(0,smaller(470,x-n->dx));n->window.y=larger(0,smaller(320,y-n->dy));
            n->dirty=1;
        }
    }
    n->pressed=down;
}
