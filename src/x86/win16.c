/* Checked standard-mode Win16 subset. Imported far calls use a
   reserved CS and an index into this table. All addresses in stack
   arguments remain guest addresses. Pascal pops its args, wsprintf is C. */
#include "pc.h"
#ifdef __m68k__
#include "imports.inc"
#else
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
    {"USER","REDRAWWINDOW",290,10},
    {"KERNEL","DOS3CALL",102,0},
    {"USER","SETACTIVEWINDOW",59,2},
    {"USER","GETLASTACTIVEPOPUP",287,2},
    {"SHELL","SHELLABOUT",22,12},
    {"COMMDLG","CHOOSEFONT",15,4},
    {"USER","BRINGWINDOWTOTOP",45,2},
    {"KERNEL","FATALEXIT",1,2},
    {"KERNEL","FATALAPPEXIT",137,6},
    {"KERNEL","LOCKSEGMENT",23,2},
    {"KERNEL","UNLOCKSEGMENT",24,2},
    {"USER","WINHELP",171,12},
    {"KERNEL","OPENFILE",74,10},
    {"USER","CREATEDIALOG",89,12},
    {"USER","ISDIALOGMESSAGE",90,6},
    {"GDI","ESCAPE",38,14},
    {"GDI","CREATEDC",53,16},
    {"COMMDLG","GETOPENFILENAME",1,4},
    {"COMMDLG","GETSAVEFILENAME",2,4},
    {"COMMDLG","FINDTEXT",11,4},
    {"COMMDLG","PRINTDLG",20,4},
    {"COMMDLG","COMMDLGEXTENDEDERROR",26,0},
    {"KEYBOARD","ANSITOOEM",5,8},
    {"KEYBOARD","OEMTOANSI",6,8},
    {"SHELL","DRAGACCEPTFILES",9,4},
    {"SHELL","DRAGQUERYFILE",11,10},
    {"SHELL","DRAGFINISH",12,2},
    {"GDI","LINEDDA",100,16},
    {"GDI","SETDIBITSTODEVICE",443,28},
    {"SOUND","OPENSOUND",1,0},
    {"SOUND","CLOSESOUND",2,0},
    {"SOUND","SETVOICENOTE",4,8},
    {"SOUND","SETVOICEACCENT",5,10},
    {"SOUND","STARTSOUND",9,0},
    {"SOUND","STOPSOUND",10,0},
    {"WIN87EM","_FPMATH",1,0},
    {"GDI","PLAYMETAFILE",123,4},
    {"GDI","CREATEMETAFILE",125,4},
    {"GDI","CLOSEMETAFILE",126,2},
    {"GDI","CREATEIC",153,16},
    {"GDI","EXCLUDECLIPRECT",21,10},
    {"GDI","GETCHARABCWIDTHS",307,10},
    {"GDI","UPDATECOLORS",366,2},
    {"GDI","EXTFLOODFILL",372,12},
    {"GDI","STRETCHDIBITS",439,32},
    {"GDI","CREATEPOLYGONRGN",63,8},
    {"GDI","ENUMOBJECTS",71,12},
    {"KERNEL","GLOBALNOTIFY",154,4},
    {"KERNEL","GETTEMPFILENAME",97,12},
    {"KERNEL","GLOBALLRUNEWEST",164,2},
    {"KERNEL","GETTEMPDRIVE",92,2},
    {"USER","GETMESSAGEEXTRAINFO",288,0},
    {"USER","SCROLLWINDOW",61,14},
    {"SHELL","REGCREATEKEY",2,12},
    {"SHELL","REGCLOSEKEY",3,4},
    {"SHELL","REGSETVALUE",5,20},
    {"SHELL","REGQUERYVALUE",6,16},
    {"OLESVR","OLEREGISTERSERVER",2,16},
    {"OLESVR","OLEREVOKESERVER",3,4},
    {"OLESVR","OLEBLOCKSERVER",4,4},
    {"OLESVR","OLEUNBLOCKSERVER",5,8},
    {"OLESVR","OLEREGISTERSERVERDOC",6,16},
    {"OLESVR","OLEREVOKESERVERDOC",7,4},
    {"OLESVR","OLERENAMESERVERDOC",8,8},
    {"OLESVR","OLESAVEDSERVERDOC",10,4},
    {"GDI","DELETEMETAFILE",127,2},
    {"GDI","GETSYSTEMPALETTEUSE",374,2},
    {"GDI","GETSYSTEMPALETTEENTRIES",375,10},
    {"USER","SETWINDOWSHOOK",121,6},
    {"USER","GRAYSTRING",185,22},
    {"USER","SETPARENT",233,4},
    {"USER","UNHOOKWINDOWSHOOK",234,6},
    {"USER","DEFHOOKPROC",235,12},
    {"USER","CREATEDIALOGPARAM",241,16},
    {"USER","OPENDRIVER",252,12},
    {"USER","CLOSEDRIVER",253,10},
    {"USER","BEGINDEFERWINDOWPOS",259,2},
    {"USER","DEFERWINDOWPOS",260,16},
    {"USER","ENDDEFERWINDOWPOS",261,2},
    {"USER","SETWINDOWSHOOKEX",291,10},
    {"USER","UNHOOKWINDOWSHOOKEX",292,4},
    {"USER","CALLNEXTHOOKEX",293,12},
    {"USER","DEFDLGPROC",308,10},
    {"USER","SYSTEMPARAMETERSINFO",483,10},
    {"USER","WNETGETCONNECTION",512,12},
    {"USER","DRAWICON",84,8},
    {"KEYBOARD","VKKEYSCAN",129,2},
    {"MMSYSTEM","SNDPLAYSOUND",2,6},
    {"MMSYSTEM","MIDIOUTGETNUMDEVS",201,0},
    {"MMSYSTEM","MIDIINGETNUMDEVS",301,0},
    {"MMSYSTEM","AUXGETNUMDEVS",350,0},
    {"MMSYSTEM","WAVEOUTGETNUMDEVS",401,0},
    {"MMSYSTEM","WAVEOUTOPEN",404,22},
    {"MMSYSTEM","WAVEOUTCLOSE",405,2},
    {"MMSYSTEM","WAVEOUTPREPAREHEADER",406,8},
    {"MMSYSTEM","WAVEOUTUNPREPAREHEADER",407,8},
    {"MMSYSTEM","WAVEOUTWRITE",408,8},
    {"MMSYSTEM","WAVEOUTRESET",411,2},
    {"MMSYSTEM","WAVEOUTGETPOSITION",412,8},
    {"MMSYSTEM","WAVEINGETNUMDEVS",501,0},
    {"MMSYSTEM","WAVEINOPEN",504,22},
    {"MMSYSTEM","WAVEINCLOSE",505,2},
    {"MMSYSTEM","WAVEINPREPAREHEADER",506,8},
    {"MMSYSTEM","WAVEINUNPREPAREHEADER",507,8},
    {"MMSYSTEM","WAVEINADDBUFFER",508,8},
    {"MMSYSTEM","WAVEINSTART",509,2},
    {"MMSYSTEM","WAVEINRESET",511,2},
    {"MMSYSTEM","WAVEINGETPOSITION",512,8},
    {"MMSYSTEM","MCISENDCOMMAND",701,12},
    {"MMSYSTEM","MCISENDSTRING",702,12},
    {"MMSYSTEM","MCIGETERRORSTRING",706,10},
    {"MMSYSTEM","MMIOOPEN",1210,12},
    {"MMSYSTEM","MMIOCLOSE",1211,4},
    {"MMSYSTEM","MMIOREAD",1212,10},
    {"MMSYSTEM","MMIOWRITE",1213,10},
    {"MMSYSTEM","MMIOSEEK",1214,8},
    {"MMSYSTEM","MMIOGETINFO",1215,8},
    {"MMSYSTEM","MMIODESCEND",1223,12},
    {"MMSYSTEM","MMIOASCEND",1224,8},
    {"MMSYSTEM","MMIOCREATECHUNK",1225,8},
    {"USER","FLASHWINDOW",105,4},
    {"KEYBOARD","MAPVIRTUALKEY",131,4},
    {"KEYBOARD","GETKEYNAMETEXT",133,10},
    {"USER","HILITEMENUITEM",162,8},
    {"USER","CHANGEMENU",153,12},
    {"KERNEL","ACCESSRESOURCE",64,4},
    {"GDI","ENUMFONTS",70,14},
    {"GDI","ENUMFONTFAMILIES",330,14},
    {"SHELL","REGOPENKEY",1,12},
    {"SHELL","REGDELETEKEY",4,8},
    {"SHELL","REGENUMKEY",7,16},
    {"USER","GETDRIVERMODULEHANDLE",254,2},
    {"USER","GETNEXTDRIVER",257,6},
    {"USER","SETSYSCOLORS",181,10},
    {"GDI","FRAMERGN",41,10},
    {"USER","SETCLIPBOARDVIEWER",147,2},
    {"USER","GETCLIPBOARDVIEWER",148,0},
    {"USER","CHANGECLIPBOARDCHAIN",149,4},
    {"KERNEL","ISWINOLDAPTASK",158,2},
    {"USER","ARRANGEICONICWINDOWS",170,2},
    {"USER","SWITCHTOTHISWINDOW",172,4},
    {"USER","CASCADECHILDWINDOWS",198,4},
    {"USER","TILECHILDWINDOWS",199,4},
    {"GDI","GETMETAFILEBITS",159,2},
    {"GDI","SETMETAFILEBITS",160,2},
    {"USER","DLGDIRSELECT",99,8},
    {"USER","DLGDIRLIST",100,12},
    {"USER","DEFFRAMEPROC",445,12},
    {"USER","DEFMDICHILDPROC",447,10},
    {"USER","TRANSLATEMDISYSACCEL",451,6},
    {"USER","ENUMWINDOWS",54,8},
    {"KERNEL","WINEXEC",166,6},
    {"KERNEL","LOCALSHRINK",121,4},
    {"SHELL","REGISTERSHELLHOOK",102,4},
    {"USER","CALLMSGFILTER",123,6},
    {"USER","ENUMTASKWINDOWS",225,10},
    {"USER","TRACKPOPUPMENU",416,16},
    {"USER","EXITWINDOWS",7,6},
    {"KERNEL","DIRECTRESALLOC",168,6},
    {"USER","LOADICONHANDLER",456,4},
    {"USER","SHOWSCROLLBAR",267,6},
    {"SHELL","DRAGQUERYPOINT",13,6},
    {"SHELL","FINDEXECUTABLE",21,12}
};
#endif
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
static int code_address(PC *p,unsigned sel,unsigned ip) {
    for(unsigned i=0;i<p->ne.nseg;i++) {
        NESegment *s=p->ne.seg+i;
        if(sel==s->sel&&s->code&&ip<s->file) return i+1;
    }
    return 0;
}
static int executable_address(PC *p,unsigned sel,unsigned ip) {
    if(code_address(p,sel,ip)) return 1;
    fault(p,BAD_MEM,(sel<<16)|ip);return 0;
}
/* Suspend the caller until a real guest RETF 10 reaches NE_RETURN.
   Keep the CREATESTRUCT alive on the guest stack during WM_CREATE. */
static void callback(PC *p,unsigned msg,unsigned wp,unsigned low,unsigned high,const uint8_t *create) {
    NE *n=&p->ne;
    unsigned sp=p->r[SP],base=ne_address(p,n->data,0,n->top,1);
    if(!base||n->depth>=NE_CALLBACKS||sp<n->stack+14+(create?34:0)) {fault(p,BAD_MEM,sp);return;}
    NEFrame *f=&n->frame[n->depth++];
    *f=(NEFrame){p->s[CS],p->ip,sp,sp,p->s[DS],p->s[ES],p->r[AX],p->r[DX],0};
    if(create) {
        sp-=34;f->sp=sp;
        /* CreateWindow's Pascal argument layout already matches the
           first 30 bytes of CREATESTRUCT. The two ranges overlap. */
        uint8_t temp[30];
        for(int i=0;i<30;i++) temp[i]=create[i];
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
/* Win16 in-memory metafiles transfer the same global block. Never
   retain a mapped pointer across calls or interpret disk-backed handles. */
static unsigned metafile_handle(PC *p,unsigned api,unsigned h) {
    unsigned size=heap_op(p,W_GLOBALSIZE,h,0,0);
    unsigned b=size>=24?ne_map(p,h,0,size,0):0;
    if(!b||word(p,b)!=1||word(p,b+2)!=9||
       (word(p,b+4)!=0x100&&word(p,b+4)!=0x300)) return 0;
    unsigned words=farval(p,b+6),max=farval(p,b+12);
    if(words<12||words>size/2||max>words-9) return 0;
    for(unsigned i=9;words-i>=3;) {
        unsigned r=b+2*i,len=farval(p,r);
        if(len<3||len>words-i||len>max) return 0;
        i+=len;
        if(!word(p,r+4)) {
            if(i!=words||len!=3) return 0;
            return api==W_DELETEMETAFILE?!heap_op(p,W_GLOBALFREE,h,0,0):h;
        }
    }
    return 0;
}
#include "wuser.h"
#include "wgdi.h"
#ifdef WIN68K_BITS_BENCH
#include "../../tests/bits_bench.h"
#elif defined(WIN68K_GLYPH_BENCH)
#include "../../tests/glyph_bench.h"
#elif defined(WIN68K_LOOKUP_BENCH)
/* The import benchmark is compiled in ne.c. */
#elif WIN68K_DDB_BENCH_ENABLED
#include "../../tests/ddb_bench.h"
#elif defined(WIN68K_ROW_BENCH)
#include "../../tests/row_bench.h"
#endif
#include "wqueue.h"
#include "wstrings.h"
#include "wedit.h"
#include "wextras.h"
static WClass *other_class(NE *,const char *);
#include "wdialog.h"
#include "wobjects.h"
#include "wlayout.h"
#include "wmedia.h"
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
/* Work only on direct child windows. Ordinary controls keep their
   template coordinates. Queue the same WM_SIZE and repaint as Defer. */
static unsigned arrange_children(NE *n,unsigned api,unsigned parent,unsigned flags) {
    if(!valid_window(n,parent)) return 0;
    Box area=parent==WINDOW?(Box){0,0,n->window.w-8,n->window.h-(n->menu?40:24)}:
                             control_client(n->control+parent-BUTTON);
    if(area.w<1||area.h<1) return 0;
    unsigned idx[NE_LARGE_CHILDREN],count=0;
    int icons=api==W_ARRANGEICONICWINDOWS;
    for(unsigned i=0;i<n->children;i++) {
        WControl *c=n->control+i;
        if(c->edit!=4||c->hidden||(c->parent?c->parent:WINDOW)!=parent||
           !!(c->style_hi&0x2000)!=icons||((flags&2)&&(n->disabled>>(BUTTON+i)&1))) continue;
        idx[count++]=i;
    }
    if(!count) return 0;
    int cols=larger(1,area.w/72);
    int indent=smaller(18,smaller(area.w,area.h)/(int)(count+1));
    for(unsigned j=0;j<count;j++) {
        unsigned i=idx[j];
        WControl *c=n->control+i;
        Box b;
        if(icons) b=(Box){(int)j%cols*72,area.h-(1+(int)j/cols)*32,72,32};
        else if(api==W_CASCADECHILDWINDOWS) {
            int inset=(count-1)*indent;
            b=(Box){j*indent,j*indent,area.w-inset,area.h-inset};
        } else {
            int span=(flags&1)?area.h:area.w;
            int x=span*j/count,len=span*(j+1)/count-x;
            b=(flags&1)?(Box){0,x,area.w,len}:(Box){x,0,len,area.h};
        }
        if(c->box.w!=b.w||c->box.h!=b.h) n->resize_pending|=1ULL<<i;
        n->paint_pending|=1ULL<<i;c->box=b;
    }
    n->dirty=1;
    return icons?32:count;
}
/* The line iterator is also used for native line drawing. Win16 callbacks
   receive signed x and y, followed by the original opaque DWORD. */
static void next_point(PC *p) {
    NE *n=&p->ne;
    unsigned level=n->depth;
    RasterLine *r=&n->dda[level].line;
    if(r->x==r->u&&r->y==r->v) {p->r[AX]=1;p->r[DX]=0;return;}
    unsigned sp=p->r[SP],proc=n->dda[level].proc,arg=n->dda[level].arg;
    if(sp<n->stack+12||!executable_address(p,proc>>16,(uint16_t)proc)) {
        fault(p,BAD_MEM,sp);return;
    }
    unsigned b=ne_address(p,n->data,sp-12,12,1);
    if(!b) return;
    NEFrame *f=n->frame+n->depth++;
    *f=(NEFrame){p->s[CS],p->ip,sp,sp,p->s[DS],p->s[ES],p->r[AX],p->r[DX],3};
    putw16(p,b,NE_RETURN);putw16(p,b+2,NE_GATE);
    putw16(p,b+4,arg);putw16(p,b+6,arg>>16);
    putw16(p,b+8,r->y);putw16(p,b+10,r->x);
    line_step(r);
    p->r[SP]=sp-12;p->s[DS]=n->data;
    p->s[CS]=proc>>16;p->ip=(uint16_t)proc;n->callbacks++;
}
static WClass *other_class(NE *n,const char *name) {
    for(unsigned j=0;j<NE_CLASSES;j++)
        if(!compare(name,n->classes[j].name)) return n->classes+j;
    return 0;
}
/* Each control gets a transient CREATESTRUCT, with its declared text
   and style, before the owner receives WM_INITDIALOG. */
static void init_next(PC *p,unsigned i) {
    NE *n=&p->ne;
    while(i<n->children&&!custom_child(n,BUTTON+i)) i++;
    if(i==n->children) {
        callback(p,0x110,n->focus,n->dialog_arg,n->dialog_arg>>16,0);
        return;
    }
    WControl *c=n->control+i;
    WClass *cls=n->classes+c->cls;
    unsigned sel=cls->raw[4]+256u*cls->raw[5],ip=cls->raw[2]+256u*cls->raw[3];
    unsigned sp=p->r[SP];
    if(sp<n->stack+144||!executable_address(p,sel,ip)) {fault(p,BAD_MEM,sp);return;}
    unsigned pos=ne_address(p,n->data,sp-130,130,1);
    if(!pos) return;
    memset(p->ram+pos,0,130);
    putw16(p,pos+4,n->data);putw16(p,pos+6,c->id);putw16(p,pos+8,WINDOW);
    putw16(p,pos+10,c->box.h);putw16(p,pos+12,c->box.w);
    putw16(p,pos+14,c->box.y);putw16(p,pos+16,c->box.x);
    putw16(p,pos+18,c->style);putw16(p,pos+20,c->style_hi);
    putw16(p,pos+22,sp-96);putw16(p,pos+24,n->data);
    putw16(p,pos+26,sp-32);putw16(p,pos+28,n->data);
    memcpy(p->ram+pos+34,window_text(n,BUTTON+i),64);
    memcpy(p->ram+pos+98,cls->name,32);
    p->r[SP]=sp-130;
    callback(p,WM_CREATE,0,sp-130,n->data,0);
    if(p->stop) return;
    putw16(p,pos-2,BUTTON+i);
    p->s[CS]=sel;p->ip=ip;
    n->frame[n->depth-1].restore=sp;
    n->frame[n->depth-1].send=5+i;
}
/* Dialog templates allocate a contiguous suffix of standard controls.
   Do not renumber siblings or tear down unrelated windows. */
enum { CHILD_DESTROY=80 };
#include "wmdi.h"
static int dialog_suffix(NE *n,unsigned id) {
    if(!custom_child(n,id)||(!mdi_owner(n,id)&&compare(n->classes[n->control[id-BUTTON].cls].name,"#32770"))) return 0;
    for(unsigned i=id-BUTTON+1;i<n->children;i++)
        if(n->control[i].parent!=id||n->control[i].edit==4) return 0;
    return 1;
}
/* A child template can be larger than the final client allocated
   by its owner. Fit the outer edges once on shrink, preserving alignment. */
static void fit_dialog(NE *n,unsigned id,int width,int height) {
    if(!dialog_suffix(n,id)||width<1||height<1) return;
    int w=width,h=height;
    for(unsigned i=id-BUTTON+1;i<n->children;i++) {
        Box b=n->control[i].box;
        w=larger(w,b.x+b.w);h=larger(h,b.y+b.h);
    }
    if(w>32767||h>32767||width>32767||height>32767) return;
    for(unsigned i=id-BUTTON+1;i<n->children;i++) {
        Box *b=&n->control[i].box;
        if(b->x<0||b->y<0) continue;
        int x=b->x*width/w,y=b->y*height/h;
        b->w=(b->x+b->w)*width/w-x;b->h=(b->y+b->h)*height/h-y;
        b->x=x;b->y=y;
    }
}
static int release_dialog(NE *n,unsigned id) {
    if(!dialog_suffix(n,id)) return 0;
    unsigned i=id-BUTTON;
    for(unsigned j=n->used;j--;) {
        unsigned target=n->param[j][0];
        if((target>=id&&valid_window(n,target))||
           (n->event[j]==WM_COMMAND&&n->param[j][2]>=id&&valid_window(n,n->param[j][2])))
            remove_event(n,j);
    }
    if(n->focus>=id) n->focus=WINDOW;
    if(n->captured>=id) n->captured=0;
    n->disabled&=(1ULL<<id)-1;
    n->paint_pending&=(1ULL<<i)-1;n->resize_pending&=(1ULL<<i)-1;
    n->deferred_mask&=(1ULL<<i)-1;
    unsigned owner=mdi_owner(n,id);
    if(!owner) n->classes[n->control[i].cls]=(WClass){0};
    for(unsigned j=i;j<n->children;j++) directory_reset(n,n->control+j);
    memset(n->control+i,0,(n->children-i)*sizeof(WControl));
    if(!i) n->button[0]=0;
    n->children=i;n->dirty=1;
    if(owner) {n->control[owner-BUTTON].checked=0;mdi_next(n,owner,0,0);}
    return 1;
}
/* These are registered messages in the receiving task's atom space.
   Never pass a foreign local HWND (both tasks use 1 for their root). */
static void shell_remove(NE *n) {
    for(unsigned i=0;i<3;i++) {
        unsigned id=n->shell_messages[i];
        if(id&&n->atoms[id-0xc000].refs) n->atoms[id-0xc000].refs--;
        n->shell_messages[i]=0;
    }
}
static unsigned shell_register(PC *p,unsigned hwnd,unsigned action) {
    NE *n=&p->ne;
    if(action!=2||!hwnd) {shell_remove(n);return 0;}
    if(hwnd!=WINDOW||!n->window.w||(p->peer&&p->peer->ne.shell_messages[0])) return 0;
    if(n->shell_messages[0]) return 1;
    const char *names[]={"OTHERWINDOWCREATED","OTHERWINDOWDESTROYED","ACTIVATESHELLWINDOW"};
    for(unsigned i=0;i<3;i++) {
        unsigned id=atom_id(n,names[i],0);
        if(!id) {shell_remove(n);return 0;}
        n->shell_messages[i]=id;
    }
    return 1;
}
void ne_shell_window(PC *p,int created) {
    NE *n=&p->ne;
    if(!created) shell_remove(n);
    if(n->shell_present==!!created) return;
    n->shell_present=!!created;
    PC *owner=p->peer;
    if(!owner||owner->stop||!owner->ne.shell_messages[0]) return;
    if(post(owner,WINDOW,owner->ne.shell_messages[!created],0xf000+n->task,0,0))
        owner->ne.priority_post[owner->ne.used-1]=POSTED;
}
/* Two task-owned WH_KEYBOARD callbacks. A live registration is its own
   opaque token. Never use an argument to DefHookProc as a code address. */
enum { KEY_HOOK=70, KEY_NEXT, FILTER_HOOK, SESSION_QUERY, SESSION_END, J_RECORD, J_FETCH, J_SKIP };
static unsigned hook_register(unsigned hooks[2],unsigned token,int remove) {
    if(!token) return 0;
    if(remove) {
        if(hooks[0]==token) hooks[0]=hooks[1];
        else if(hooks[1]!=token) return 0;
        hooks[1]=0;return 1;
    }
    if(hooks[1]||hooks[0]==token) return 0;
    hooks[1]=hooks[0];hooks[0]=token;return token;
}
/* A hook exported by another instance of this very image can execute
   in the receiving task. Translate by segment index, never by copying
   a pointer into the installing task. DLL registrations stay local. */
static unsigned instance_proc(PC *from,PC *to,unsigned token) {
    if(!to||to->stop||from->peer!=to||to->peer!=from||
       !(from->previous||to->previous)) return 0;
    unsigned i=code_address(from,token>>16,(uint16_t)token);
    if(!i||i>to->ne.nseg||from->ne.seg[i-1].owner) return 0;
    NESegment *s=&to->ne.seg[i-1];
    if(!s->code||s->owner||s->file!=from->ne.seg[i-1].file) return 0;
    return pack(token,s->sel);
}
void ne_share_hooks(PC *first,PC *second) {
    for(int i=1;i>=0;i--) {
        unsigned proc=instance_proc(first,second,first->ne.keyboard_hook[i]);
        if(proc) hook_register(second->ne.keyboard_hook,proc,0);
    }
}
static unsigned hook_change(PC *p,unsigned type,unsigned token,int remove) {
    NE *n=&p->ne;
    if(type<=1) {
        unsigned *slot=type?&n->journal.play:&n->journal.record;
        if(!code_address(p,token>>16,(uint16_t)token)) return 0;
        if(remove) {
            if(*slot!=token) return 0;
            *slot=0;
            if(type) n->journal.message=0;
            return 1;
        }
        if(n->journal.record||n->journal.play||n->journal.active) return 0;
        return *slot=token;
    }
    if(type!=2&&type!=65535) return !remove&&type>9?~0u:0;
    if(!code_address(p,token>>16,(uint16_t)token)) return 0;
    if(type==65535) return hook_register(n->filter_hook,token,remove);
    unsigned remote=instance_proc(p,p->peer,token);
    if(remote&&!remove&&p->peer->ne.keyboard_hook[1]) return 0;
    unsigned result=hook_register(n->keyboard_hook,token,remove);
    if(result&&remote) hook_register(p->peer->ne.keyboard_hook,remote,remove);
    return result;
}
static void keyboard_callback(PC *p,unsigned fn,unsigned code,unsigned key,unsigned data,unsigned phase) {
    NE *n=&p->ne;
    unsigned sp=p->r[SP],seg=code_address(p,fn>>16,(uint16_t)fn);
    if(!seg||n->depth>=NE_CALLBACKS||sp<n->stack+12) {fault(p,BAD_MEM,sp);return;}
    unsigned b=ne_address(p,n->data,sp-12,12,1);
    if(!b) return;
    n->frame[n->depth++]=(NEFrame){p->s[CS],p->ip,sp,sp,p->s[DS],p->s[ES],fn,fn>>16,phase};
    unsigned args[]={NE_RETURN,NE_GATE,data,data>>16,key,code};
    for(unsigned i=0;i<6;i++) putw16(p,b+2*i,args[i]);
    p->r[SP]=sp-12;p->s[DS]=n->seg[seg-1].owner&&n->dll.data?n->dll.data:n->data;
    p->s[CS]=fn>>16;p->ip=(uint16_t)fn;n->callbacks++;
}
/* EVENTMSG is ten packed little-endian guest bytes. Reserve them above
   the Pascal frame and re-resolve their address on callback return. */
static int journal_call(PC *p,unsigned phase,unsigned message,unsigned lo,unsigned hi,unsigned stamp) {
    NE *n=&p->ne;
    unsigned sp=p->r[SP],fn=phase==J_RECORD?n->journal.record:n->journal.play;
    if(!fn||n->journal.active||n->depth>=NE_CALLBACKS||sp<n->stack+22||
       !code_address(p,fn>>16,(uint16_t)fn)) return 0;
    unsigned buf=ne_map(p,n->data,sp-22,22,1);
    if(!buf) return 0;
    buf+=12;
    putw16(p,buf,message);putw16(p,buf+2,lo);putw16(p,buf+4,hi);
    putw16(p,buf+6,stamp);putw16(p,buf+8,stamp>>16);
    n->journal.active=phase;
    p->r[SP]=sp-10;
    keyboard_callback(p,fn,phase-J_RECORD,0,pack(sp-10,n->data),phase);
    n->frame[n->depth-1].restore=sp;
    return 1;
}
static void journal_return(PC *p,const NEFrame *f) {
    NE *n=&p->ne;
    n->journal.active=0;
    if(f->send==J_RECORD) {
        for(unsigned i=0;i<n->used;i++) if(n->priority_post[i]==JOURNAL_PENDING)
            n->priority_post[i]=JOURNALED;
    } else if(f->send==J_FETCH&&n->journal.play) {
        unsigned b=ne_map(p,n->data,f->sp,10,0);
        unsigned delay=pack(p->r[AX],p->r[DX]);
        if(!b||delay>0x7fffffff||word(p,b)<256||word(p,b)>257) {
            n->journal.play=0;
            return;
        }
        n->journal.message=word(p,b);
        n->journal.low=word(p,b+2);n->journal.high=word(p,b+4);
        n->journal.due=n->time+delay;
    }
}
static int journal_pump(PC *p) {
    NE *n=&p->ne;
    if(n->journal.active||!n->journal.play||n->used||n->quit||n->modal) return 0;
    if(!n->journal.message) return journal_call(p,J_FETCH,0,0,0,0);
    if((int32_t)(n->time-n->journal.due)<0) return 0;
    unsigned msg=n->journal.message,lo=n->journal.low,hi=n->journal.high;
    if(!journal_call(p,J_SKIP,msg,lo,hi,n->time)) return 0;
    n->journal.message=0;
    post(p,WINDOW,msg,lo&255,1,(lo>>8)|(hi&0xff00));
    return 1;
}
static void gate(PC *p) {
    NE *n=&p->ne;
    unsigned api=p->ip,sp=p->r[SP],a=ne_address(p,n->data,sp,0,1);
    if(!a) return;
    if(api==NE_DLL_INIT&&n->dll.initializing&&n->depth==1&&sp+4==n->top-4&&
       word(p,a+2)==n->dll.initial_cs&&executable_address(p,n->dll.initial_cs,word(p,a))) {
        p->s[CS]=n->dll.initial_cs;p->ip=word(p,a);p->r[SP]=sp+4;
        p->r[AX]=0;p->flags|=ZF;
        return;
    }
    if(api==NE_RETURN&&n->depth) {
        NEFrame *f=&n->frame[--n->depth];
        if(f->sp!=sp) {fault(p,BAD_MEM,sp);return;}
        p->s[CS]=f->cs;p->ip=f->ip;p->r[SP]=f->restore;
        p->s[ES]=f->es;p->s[DS]=f->ds;if(!f->send) {p->r[AX]=f->ax;p->r[DX]=f->dx;}
        if(f->send==SESSION_QUERY) {
            unsigned accept=!!p->r[AX];
            p->r[AX]=accept;p->r[DX]=0;
            callback(p,0x16,accept,0,0,0);
            if(!p->stop) n->frame[n->depth-1].send=SESSION_END;
            return;
        }
        if(f->send==SESSION_END) {
            p->r[AX]=f->ax;p->r[DX]=0;
            if(f->ax) {n->quit=1;n->exit_code=0;}
            return;
        }
        if(f->send>=J_RECORD&&f->send<=J_SKIP) {journal_return(p,f);return;}
        if(f->send==KEY_NEXT||f->send==FILTER_HOOK) return;
        if(f->send==KEY_HOOK) {
            for(unsigned j=0;j<n->used;j++) if(n->priority_post[j]==KEY_PENDING) {
                if(p->r[AX]||p->r[DX]) remove_event(n,j);
                else n->priority_post[j]=KEY_PASSED;
                break;
            }
            return; /* Re-enter GetMessage on the original, checked stack. */
        }
        if(f->send>=CHILD_DESTROY) {
            p->r[AX]=release_dialog(n,f->send-CHILD_DESTROY);p->r[DX]=0;return;
        }
        if(f->send>=FONT_INIT) {
            if(!n->modal) {fault(p,BAD_API,15);return;}
            WModal *m=n->dialogs+n->modal-1;
            if(f->send==FONT_DESTROY||m->end) modal_restore(p);
            else if(f->send==FONT_BLUR&&m->hook) font_hook(p,m,FONT_INIT,n->focus,m->request);
            else if(f->send==FONT_FOCUS) {
                if(m->hook) font_hook(p,m,FONT_DESTROY,0,0);
                else modal_restore(p);
            }
            else if(f->send==FONT_COMMAND&&!p->r[AX]) font_command(p,m,m->result);
            else p->waiting=1;
            return;
        }
        if(f->send>=5) {
            if(p->r[AX]==65535) {fault(p,BAD_API,241);return;}
            p->r[AX]=f->ax;p->r[DX]=f->dx;
            init_next(p,f->send-4);return;
        }
        if(f->send==4) {
            n->dll.initializing=0;
            if(!p->r[AX]) {fault(p,LOAD_ERROR,11);return;}
            for(unsigned i=0;i<8;i++) if(i!=SP) p->r[i]=0;
            p->flags=0x202;return;
        }
        if(f->send==3) {next_point(p);return;}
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
    if((api==GET_MESSAGE||api==W_PEEKMESSAGE)&&!n->used&&!n->modal&&n->visible&&n->resize_pending) {
        for(unsigned j=0;j<n->children;j++) if(n->resize_pending>>j&1) {
            Box b=control_client(n->control+j);
            if(post(p,BUTTON+j,5,0,b.w,b.h)) n->resize_pending&=~(1ULL<<j);
            break;
        }
    }
    if((api==GET_MESSAGE||api==W_PEEKMESSAGE)&&!n->used&&!n->modal&&n->visible&&n->paint_pending) {
        for(unsigned j=0;j<n->children;j++) if(n->paint_pending>>j&1) {
            if(post(p,BUTTON+j,WM_PAINT,0,0,0)) n->paint_pending&=~(1ULL<<j);
            break;
        }
    }
    if((api==GET_MESSAGE||api==W_PEEKMESSAGE)&&journal_pump(p)) return;
    if(api==GET_MESSAGE&&find_event(n,word(p,a+8),word(p,a+6),word(p,a+4))==n->used&&!n->quit) {p->waiting=1;return;}
    n->last_api=api;n->calls++;ne_bind(&n->seen,api);
    uint8_t mdi_create[30];
    unsigned ret=word(p,a),cs=word(p,a+2),result=1,v=0,msg=0,wp=0,l=0,h=0,receiver=WINDOW;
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
    else if(api==W_FRAMERGN||(api>=W_FILLRGN&&api<=W_CREATEPATTERNBRUSH&&api!=W_SELECTBITMAP))
        result=object_call(p,api,a,bytes);
    else if(api>=W_WINDOWFROMPOINT&&api<=W_GETASYNCKEYSTATE&&api!=W_CREATEWINDOWEX)
        result=user_extra(p,api,a,bytes);
    else switch(api) {
    case W_ALLOCSELECTOR:case W_FREESELECTOR:case W_SETSELECTORBASE:case W_SETSELECTORLIMIT:
    case W_ALLOCCSTODSALIAS:case W_ALLOCSELECTORARRAY:result=selector_call(p,api,a);break;
    case W_HILITEMENUITEM:case W_CHANGEMENU:
    case W_GETSYSTEMMENU:case W_INSERTMENU:case W_MODIFYMENU:result=menu_call(p,api,a,bytes);break;
    case W_GETPRIORITYCLIPBOARDFORMAT:
        result=available_format(n)?65535:0;
        if(available_format(n)&&ARG(0)&&ARG(0)<=32767) {
            v=ptr(p,a+2,ARG(0)*2,0);
            if(!v) goto bad;
            for(unsigned i=0;i<ARG(0);i++) if(word(p,v+2*i)==available_format(n)) {result=available_format(n);break;}
        }
        break;
    case W_CHECKRADIOBUTTON:
        result=ARG(4)<=ARG(0)&&ARG(0)<=ARG(2)&&control_id(n,ARG(6),ARG(0));
        if(result) for(unsigned i=0;i<n->children;i++) {
            WControl *c=n->control+i;
            if((c->parent?c->parent:WINDOW)==ARG(6)&&c->id>=ARG(4)&&c->id<=ARG(2)) c->checked=c->id==ARG(0);
        }
        n->dirty=1;break;
    case W_EXITWINDOWS:
        /* Bound this request to the guest session. A second live task
           requires a coordinated veto pass, so fail before sending. */
        result=0;
        if(LONGARG(2)||ARG(0)||p->peer||n->modal||n->depth>=NE_CALLBACKS||!n->window.w||
           !code_address(p,n->proc_cs,n->proc)||sp+4+bytes<n->stack+14) break;
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
        callback(p,0x11,0,0,0,0);
        if(!p->stop) n->frame[n->depth-1].send=SESSION_QUERY;
        return;
    case W_TRACKPOPUPMENU:{
        unsigned handle=ARG(14),parent=handle-0x300,flags=ARG(12);
        result=0;
        if(ARG(4)!=WINDOW||!n->window.w||n->modal||n->popup.handle||ARG(6)||
           (flags&~12u)||(LONGARG(0)&&!mapped(p,LONGARG(0),8,0))||
           (!n->menu&&!n->menu_created)||parent>n->menu_count||
           (parent&&!(n->item[parent-1].flags&16))) break;
        unsigned rows=0;
        for(unsigned i=0;i<n->menu_count;i++) rows+=n->item[i].parent==parent;
        if(!rows) break;
        int x=(int16_t)ARG(10)-(flags&8?144:flags&4?72:0);
        n->popup.x=smaller(32767,larger(-32768,x));n->popup.y=ARG(8);
        n->popup.handle=handle;n->popup.selected=0;n->menu_open=0;
        n->dirty=p->waiting=1;result=1;
        break;
    }
    case W_ENDMENU:result=!!n->menu_open;n->menu_open=0;n->dirty=1;break;
    case W_ANYPOPUP:result=n->modal||n->popup.handle;break;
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
    case W_LOCALSHRINK:result=local_shrink(p,ARG(2),ARG(0));break;
    case W_GETHEAPSPACES:
        result=n->heap;
        for(int i=0;i<NE_BLOCKS;i++) result-=n->local[i].size;
        result=pack(result,n->heap);break;
    case W_LOCALINIT:
        if(n->dll.local&&p->s[DS]==n->dll.data) {
            result=(!ARG(4)||ARG(4)==n->dll.data)&&!ARG(2)&&ARG(0)==n->dll.heap;
            for(unsigned i=0;i<NE_BLOCKS;i++) if(n->dll.local[i].handle) result=0;
            break;
        }
        result=(!ARG(4)||ARG(4)==n->data)&&ARG(2)==n->top&&ARG(0)>n->top&&ARG(0)<=n->top+n->heap;
        if(result) {
            for(unsigned i=0;i<NE_BLOCKS;i++) if(n->local[i].handle) result=0;
            if(result) n->heap=n->heap_floor=ARG(0)-n->top;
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
        putw16(p,v+4,(control_limit(n)-n->children)*100/control_limit(n));
        putw16(p,v+6,free_objects*100/32);
        putw16(p,v+8,0);putw16(p,v+10,0);break;
    }
    case W_GETKBCODEPAGE:result=437;break;
    case W_GETNUMTASKS:result=n->tasks?n->tasks:1;break;
    case W_WINEXEC:{
        char command[128];
        result=checked_string(p,a+2,command,sizeof command)<=0?11:
            !p->launch||p->peer?8:p->launch(p,command,ARG(0));
        break;
    }
    case W_GETCURRENTTASK:result=n->task;break;
    case W_ISTASK:result=ARG(0)==n->task||(p->peer&&ARG(0)==p->peer->ne.task);break;
    case W_ISWINOLDAPTASK:
        /* DOS sessions have no Win16 HTASK in this scheduler. */
        result=0;break;
    case W_SWITCHTOTHISWINDOW:
        result=ARG(2)==WINDOW&&n->window.w;
        if(result) {
            if(n->mode==2||!n->visible) show_state(n,9);
            ne_activate(n,1);n->dirty=1;
        }
        break;
    case W_ARRANGEICONICWINDOWS:result=arrange_children(n,api,ARG(0),0);break;
    case W_CASCADECHILDWINDOWS:case W_TILECHILDWINDOWS:result=arrange_children(n,api,ARG(2),ARG(0));break;
    case W_GETTASKDS:result=n->data;break;
    case W_GETCURRENTPDB:result=p->psp;break;
    case W_GETDOSENVIRONMENT:result=pack(0,p->psp-8);break;
    case W_GETLASTACTIVEPOPUP:result=valid_window(n,ARG(0))?ARG(0):0;break;
    case W_FLASHWINDOW:
        result=ARG(2)==WINDOW&&n->window.w&&ne_flash(n,ARG(0));
        break;
    case W_SETACTIVEWINDOW:case W_BRINGWINDOWTOTOP:
        if(ARG(0)!=WINDOW&&!(api==W_SETACTIVEWINDOW&&!ARG(0))) {result=0;break;}
        if(!n->window.w) {result=0;break;}
        result=api==W_BRINGWINDOWTOTOP?1:n->visible&&!n->inactive?WINDOW:0;
        ne_activate(n,ARG(0));n->dirty=1;break;
    case W_FATALEXIT:case W_FATALAPPEXIT:
        if(api==W_FATALAPPEXIT&&LONGARG(0)&&string(p,a,p->output,sizeof p->output)<0) return;
        p->stop=DONE;p->code=api==W_FATALEXIT?ARG(0):1;return;
    case W_LOCKSEGMENT:case W_UNLOCKSEGMENT:
        /* Image segments stay resident for the task lifetime. */
        v=ARG(0)==65535?p->s[DS]:ARG(0);
        result=ne_map(p,v,0,1,0)?v:0;break;
    case W_REGISTERSHELLHOOK:result=shell_register(p,ARG(2),ARG(0));break;
    case W_ENUMTASKWINDOWS:
        if(ARG(8)!=n->task) {result=0;break;}
        /* fall through */
    case W_ENUMWINDOWS:{
        /* This task exposes one top-level window. Peer HWND values
           belong to another namespace and must not leak across tasks. */
        unsigned fn=LONGARG(4),param=LONGARG(0),resume=sp+4+bytes;
        result=0;
        if(n->depth>=NE_CALLBACKS||resume<n->stack+10||!code_address(p,fn>>16,(uint16_t)fn)) break;
        if(!n->window.w) {result=1;break;}
        unsigned base=ne_address(p,n->data,resume-10,10,1);
        if(!base) return;
        unsigned args[]={NE_RETURN,NE_GATE,param,param>>16,WINDOW};
        for(unsigned i=0;i<5;i++) putw16(p,base+2*i,args[i]);
        n->frame[n->depth++]=(NEFrame){cs,ret,resume,resume,p->s[DS],p->s[ES],0,0,1};
        p->r[SP]=resume-10;p->s[DS]=n->data;p->s[CS]=fn>>16;p->ip=(uint16_t)fn;
        n->callbacks++;return;
    }
    case W_ENUMFONTFAMILIES:case W_ENUMFONTS:{
        /* One resident raster face. Keep LOGFONT/ENUMLOGFONT and TEXTMETRIC
           alive above the callback arguments until the checked RETF 14. */
        char face[32];
        unsigned fn=LONGARG(4),param=LONGARG(0),resume=sp+4+bytes;
        unsigned size=api==W_ENUMFONTS?50:146;
        result=0;
        if(!lookup_dc(n,ARG(12))||n->depth>=NE_CALLBACKS||resume<n->stack+size+50||
           !code_address(p,fn>>16,(uint16_t)fn)) break;
        if(LONGARG(8)&&(checked_string(p,a+8,face,sizeof face)<0||(*face&&compare(face,"System")))) break;
        unsigned lf=resume-size,tm=lf-32,frame=tm-18;
        unsigned base=ne_address(p,n->data,frame,resume-frame,1);
        if(!base) return;
        memset(p->ram+base,0,resume-frame);
        unsigned font=base+50;
        putw16(p,font,16);putw16(p,font+2,8);putw16(p,font+8,400);
        memcpy(p->ram+font+18,"System",7);
        if(size>50) {memcpy(p->ram+font+50,"System",7);memcpy(p->ram+font+114,"Regular",8);}
        system_metrics(p,base+18);
        unsigned args[]={NE_RETURN,NE_GATE,param,param>>16,1,tm,n->data,lf,n->data};
        for(unsigned i=0;i<9;i++) putw16(p,base+2*i,args[i]);
        n->frame[n->depth++]=(NEFrame){cs,ret,tm,resume,p->s[DS],p->s[ES],0,0,1};
        p->r[SP]=frame;p->s[DS]=n->data;p->s[CS]=fn>>16;p->ip=(uint16_t)fn;
        n->callbacks++;return;
    }
    case W_LINEDDA:
        if(n->depth>=NE_CALLBACKS||!mapped(p,LONGARG(4),1,0)) {result=0;break;}
        n->dda[n->depth].line=line_start((int16_t)ARG(14),(int16_t)ARG(12),(int16_t)ARG(10),(int16_t)ARG(8));
        n->dda[n->depth].proc=LONGARG(4);n->dda[n->depth].arg=LONGARG(0);
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;next_point(p);return;
    case W_GETMESSAGEEXTRAINFO:result=0;break;
    case W_GETTEMPDRIVE:result='B';break;
    case W_GLOBALLRUNEWEST:
        result=0;
        for(unsigned i=0;i<NE_GLOBALS;i++)
            if(n->global[i].handle==ARG(0)) result=ARG(0);
        break;
    case W_OLEREGISTERSERVER:case W_OLEREVOKESERVER:case W_OLEBLOCKSERVER:
    case W_OLEUNBLOCKSERVER:case W_OLEREGISTERSERVERDOC:case W_OLEREVOKESERVERDOC:
    case W_OLERENAMESERVERDOC:case W_OLESAVEDSERVERDOC:
        result=5;break; /* OLE_ERROR_GENERIC, no server registered */
    case W_REGQUERYVALUE:case W_REGSETVALUE:case W_REGCREATEKEY:case W_REGOPENKEY:
    case W_REGCLOSEKEY:case W_REGDELETEKEY:case W_REGENUMKEY:
        result=registry_call(p,api,a,bytes);break;
    case W_OPENDRIVER:{
        char name[32];
        result=0;
        if(!n->driver&&!LONGARG(4)&&LONGARG(8)&&string(p,a+8,name,sizeof name)>0&&
           (!compare(name,"MMSYSTEM")||!compare(name,"MMSYSTEM.DLL"))) result=n->driver=0x510;
        break;
    }
    case W_CLOSEDRIVER:
        result=n->driver&&ARG(8)==n->driver;
        if(result) n->driver=0;
        break;
    case W_GETDRIVERMODULEHANDLE:result=n->driver&&ARG(0)==n->driver?0x207:0;break;
    case W_GETNEXTDRIVER:result=ARG(4)?0:n->driver;break;
    case W_SETSYSCOLORS:{
        unsigned count=ARG(8),ids=mapped(p,LONGARG(4),count*2,0),values=mapped(p,LONGARG(0),count*4,0);
        result=0;
        if(!count||count>21||!ids||!values) break;
        for(v=0;v<count;v++) if(word(p,ids+2*v)>=21) break;
        if(v<count) break;
        for(v=0;v<count;v++) system_colors[word(p,ids+2*v)]=farval(p,values+4*v)&0xffffff;
        for(PC *task=p;task;task=task==p?p->peer:0) {
            task->ne.dirty=1;
            if(task->ne.window.w&&!task->ne.modal) post(task,WINDOW,21,0,0,0);
        }
        result=1;break;
    }
    case W_GETCLIPBOARDVIEWER:case W_SETCLIPBOARDVIEWER:case W_CHANGECLIPBOARDCHAIN:
        result=clipboard_call(p,api,a);break;
    case W_DLGDIRLIST:case W_DLGDIRSELECT:result=directory_dialog(p,api,a);break;
    case W_GETMETAFILEBITS:case W_SETMETAFILEBITS:case W_DELETEMETAFILE:
        result=metafile_handle(p,api,ARG(0));break;
    case W_GETSYSTEMPALETTEUSE:case W_GETSYSTEMPALETTEENTRIES:
    case W_GRAYSTRING:case W_SETPARENT:
    case W_SETWINDOWSHOOKEX:case W_UNHOOKWINDOWSHOOKEX:case W_CALLNEXTHOOKEX:
    case W_DEFDLGPROC:case W_SYSTEMPARAMETERSINFO:
        result=0;break;
    case W_CALLMSGFILTER:{
        unsigned address=LONGARG(2),code=ARG(0);
        result=0;
        if(!n->filter_hook[0]||!mapped(p,address,18,1)||n->depth>=NE_CALLBACKS||sp+4+bytes<n->stack+12) break;
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
        keyboard_callback(p,n->filter_hook[0],code,0,address,FILTER_HOOK);
        return;
    }
    case W_SETWINDOWSHOOK:case W_UNHOOKWINDOWSHOOK:
        result=hook_change(p,ARG(4),LONGARG(0),api==W_UNHOOKWINDOWSHOOK);
        break;
    case W_DEFHOOKPROC:{
        result=0;
        unsigned b=mapped(p,LONGARG(0),4,0);
        if(!b||!n->depth) break;
        NEFrame *f=&n->frame[n->depth-1];
        unsigned *hooks=f->send==KEY_HOOK?n->keyboard_hook:f->send==FILTER_HOOK?n->filter_hook:0;
        if(!hooks||!hooks[1]||pack(f->ax,f->dx)!=hooks[0]||
           (farval(p,b)&&farval(p,b)!=hooks[0])) break;
        unsigned code=ARG(10),key=ARG(8),data=LONGARG(4);
        p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
        keyboard_callback(p,hooks[1],code,key,data,KEY_NEXT);
        return;
    }
    case W_WNETGETCONNECTION:result=1;break;
    case W_MAPVIRTUALKEY:result=virtual_key(ARG(2),ARG(0));break;
    case W_GETKEYNAMETEXT:{
        char buf[4];
        result=(int16_t)ARG(0)>0?copy_out(p,LONGARG(2),key_name(ARG(8),buf),ARG(0)):0;
        break;
    }
    case W_VKKEYSCAN:
        v=ARG(0);
        result=v>='a'&&v<='z'?v-32:v>='A'&&v<='Z'?v|256:
               v==' '||(v>='0'&&v<='9')?v:65535;
        break;
    case W_GETTEMPFILENAME:result=temp_name(p,a);break;
    case W_PLAYMETAFILE:case W_CREATEMETAFILE:case W_CLOSEMETAFILE:
    case W_GETCHARABCWIDTHS:case W_UPDATECOLORS:case W_ENUMOBJECTS:
    case W_CREATEPOLYGONRGN:case W_GLOBALNOTIFY:
        result=0;break;
    case W_SCROLLWINDOW:{
        unsigned id=ARG(12);
        result=0;
        if(!custom_child(n,id)) break;
        Box area=control_client(n->control+id-BUTTON);
        area.x=area.y=0;
        for(unsigned i=0;i<=4;i+=4) if(LONGARG(i)) {
            if(!ptr(p,a+i,8,0)) goto bad;
            WRect r=read_rect(p,a+i);
            area=intersect(area,(Box){r.x,r.y,r.r-r.x,r.b-r.y});
        }
        if(area.w<=0||area.h<=0) break;
        unsigned token=child_dc(n,id);
        WDC *dc=lookup_dc(n,token);
        if(!dc) break;
        int dx=(int16_t)ARG(10),dy=(int16_t)ARG(8);
        Box dst=intersect(area,(Box){area.x+dx,area.y+dy,area.w,area.h});
        Box src={dst.x-dx,dst.y-dy,dst.w,dst.h};
        result=!dst.w||!dst.h||blit(n,dc,dst,dc,src,0xcc);
        n->dc_live&=~(1u<<dc_index(token));
        if(result) post(p,id,WM_PAINT,0,0,0);
        break;
    }
    case W_EXCLUDECLIPRECT:
        result=0;break;
    case W_STRETCHDIBITS:result=65535;break;
    case W__FPMATH:{
        Numeric *f=&p->numeric;
        result=p->r[AX]|((unsigned)p->r[DX]<<16);
        switch(p->r[BX]) {
        case 0:case 1:case 2:
            if(!p->r[BX]) f->installed++;
            if(p->r[BX]==2&&f->installed) f->installed--;
            f->control=0x1332;f->status=f->depth=0;result=(result&0xffff0000)|f->control;break;
        case 3:f->handler=result;break; /* recorded only, no vector installation */
        case 12:f->interrupt=p->r[AX];break;
        case 4:f->control=p->r[AX];break;
        case 5:result=(result&0xffff0000)|f->control;break;
        case 8:result=(result&0xffff0000)|f->status;break;
        case 9:f->status=0;break;
        case 10:result=f->depth;break;
        case 11:result=!!f->installed;break;
        default:fault(p,BAD_API,api<<16|p->r[BX]);return;
        }
        break;
    }
    case W_OPENSOUND:result=n->sound_open?65535:1;n->sound_open=1;break;
    case W_CLOSESOUND:n->sound_open=0;n->beep=0;result=0;break;
    case W_STOPSOUND:n->beep=0;result=n->sound_open?0:65535;break;
    case W_STARTSOUND:case W_SETVOICENOTE:case W_SETVOICEACCENT:result=65535;break;
    case W_SETDIBITSTODEVICE:result=dib_device(p,a);break;
    case W_DRAGACCEPTFILES:
        if(ARG(2)==WINDOW) n->accept_files=!!ARG(0);
        result=0;break;
    case W_DRAGQUERYPOINT:case W_DRAGQUERYFILE:case W_DRAGFINISH:result=drop_call(p,api,a);break;
    case W_FINDEXECUTABLE:result=find_executable(p,a);break;
    case W_PRINTDLG:n->common_error=0x1008;result=0;break; /* PDERR_NODEFAULTPRN */
    case W_COMMDLGEXTENDEDERROR:result=n->common_error;break;
    case W_ESCAPE:result=0;break; /* no printer device */
    case W_ISDIALOGMESSAGE:
        v=mapped(p,LONGARG(0),18,0);
        result=n->find.ref&&ARG(4)==FIND_WINDOW&&v&&word(p,v)==FIND_WINDOW&&
            word(p,v+2)==256&&find_input(p,word(p,v+4),n->mx,n->my,0);
        break;
    case W_FINDTEXT:result=find_start(p,LONGARG(0));break;
    case W_CREATEDIALOG:case W_CREATEDIALOGPARAM:{
        unsigned extra=api==W_CREATEDIALOGPARAM?4:0;
        unsigned res=find_res(p,5,LONGARG(6+extra));
        if(api==W_CREATEDIALOG&&!LONGARG(0)) {
            if(!res||ARG(4)||n->window.w||!n->proc_cs||n->modal) {result=0;break;}
            unsigned base=n->res[res-1].base;
            if(!base||!dialog_template(p,base,n->res[res-1].size,1)) {
                n->children=n->focus=0;n->window=(Box){0};n->title[0]=0;result=0;break;
            }
            n->style=farval(p,base);n->focus=WINDOW;
            result=WINDOW;msg=WM_CREATE;
            break;
        }
        WClass *slot=other_class(n,"");
        result=0;
        if(!res||n->modal||!slot||!LONGARG(extra)||
           !code_address(p,ARG(2+extra),ARG(extra))) break;
        struct NEResource *t=n->res+res-1;
        if(!t->base||t->size<16) break;
        if(ARG(4+extra)) {
            unsigned first=n->children,focus=n->focus;
            if(ARG(4+extra)!=WINDOW||!n->window.w||first>=control_limit(n)||n->depth>=NE_CALLBACKS) break;
            unsigned style=farval(p,t->base);
            WControl *c=n->control+first;
            *c=(WControl){.edit=4,.cls=slot-n->classes,.style=style,.style_hi=style>>16,
                          .hidden=!(style&0x10000000),.parent=WINDOW};
            n->children++;n->focus=0;
            if(!dialog_template(p,t->base,t->size,3)) {
                n->children=first;n->focus=focus;break;
            }
            *slot=(WClass){.name="#32770"};
            for(unsigned j=0;j<4;j++) slot->raw[j+2]=p->ram[a+extra+j];
            receiver=result=BUTTON+first;msg=0x110;wp=n->focus;
            if(extra) {l=ARG(0);h=ARG(2);}
            n->focus=focus;n->dirty=1;break;
        }
        if(n->window.w) break;
        if(n->proc_cs) {
            memcpy(slot->name,n->class_name,sizeof slot->name);
            memcpy(slot->raw,n->cls,sizeof slot->raw);
        }
        if(!dialog_template(p,t->base,t->size,2)) {
            *slot=(WClass){0};n->children=n->focus=0;n->window=(Box){0};n->title[0]=0;
            break;
        }
        if(p->ram[t->base+13]) {
            unsigned token=t->sel;
            if(!token) t->sel=new_selector(n);
            unsigned name=p->ram[t->base+13]==255?word(p,t->base+14):pack(13,t->sel);
            n->menu=t->sel?load_menu(p,name,0):0;
            t->sel=token;
            if(n->menu) n->window.h+=16;
        }
        n->style=farval(p,t->base);n->proc=ARG(extra);n->proc_cs=ARG(2+extra);
        n->visible=!!(n->style&0x10000000);n->dirty=1;
        result=WINDOW;n->dialog_arg=extra?LONGARG(0):0;
        for(unsigned i=0;i<n->children;i++) if(custom_child(n,BUTTON+i)) n->paint_pending|=1ULL<<i;
        break;
    }
    case W_OPENFILE:result=open_file16(p,a);break;
    case W_ANSITOOEM:case W_OEMTOANSI:{
        unsigned src=LONGARG(4),span=readable_span(p,src),i=0;
        unsigned start=mapped(p,src,span,0);
        while(i<span&&p->ram[start+i]&&p->ram[start+i]<128) i++;
        if(i==span||p->ram[start+i]||!(v=mapped(p,LONGARG(0),i+1,1))) result=0;
        else move_bytes(p->ram+v,p->ram+start,i+1);
        break;
    }
    case W_WINHELP:result=ARG(4)==2;break; /* HELP_QUIT needs no viewer */
    case W_DOS3CALL:
        pc_win_dos(p);
        result=pack(p->r[AX],p->r[DX]);break;
    case W_GETWINFLAGS:result=NE_FLAGS;break;
    case W_GETEXEVERSION:case W_GETEXPWINVER:result=n->version;break;
    case W_GETEXEPTR:result=ARG(0)==n->task||ARG(0)==n->data?n->data:0;break;
    case W_GETCODEHANDLE:
        result=0;
        for(unsigned i=0;i<n->nseg;i++) if(n->seg[i].code&&n->seg[i].sel==ARG(2)&&ARG(0)<n->seg[i].file) result=ARG(2);
        break;
    case W_ACCESSRESOURCE:{
        unsigned r=ARG(0),limit=n->handles?n->handles-5:8;
        result=65535;
        if(ARG(2)!=n->data||!r||r>n->nres) break;
        for(unsigned i=0;i<limit;i++) if(!p->files[i].vol) {
            File *file=p->files+i;
            if(pc_open(p,file,n->path)) break;
            if(seek_file(file,n->res[r-1].offset)) result=i+5;
            else close_file(file);
            break;
        }
        break;
    }
    case W_GETINSTANCEDATA:
        result=0;
        if(ARG(4)==n->data&&ne_map(p,n->data,ARG(2),ARG(0),1)) result=ARG(0);
        else if(p->previous&&ARG(4)==p->previous&&p->peer&&!p->peer->stop) {
            unsigned count=ARG(0),off=ARG(2);
            unsigned src=ne_map(p->peer,p->peer->ne.data,off,count,0);
            unsigned dst=ne_map(p,n->data,off,count,1);
            if(src&&dst) {memcpy(p->ram+dst,p->peer->ram+src,count);result=count;}
        }
        break;
    case W_OUTPUTDEBUGSTRING:
        if(string(p,a,p->output,sizeof p->output)<0) goto bad;
        break;
    case W_LOADMENU:case W_LOADMENUINDIRECT:result=load_menu(p,LONGARG(0),api==W_LOADMENUINDIRECT);n->menu_created=result;break;
    case W_UNREGISTERCLASS:{
        char name[32];
        if(string(p,a+2,name,sizeof name)<=0) {result=0;break;}
        WClass *cls=other_class(n,name);
        if(cls) {
            for(unsigned i=0;i<n->children;i++)
                if(n->control[i].edit==4&&n->control[i].cls==cls-n->classes) result=0;
            if(result) *cls=(WClass){0};
            break;
        }
        if(compare(name,n->class_name)||n->visible) {result=0;break;}
        n->class_name[0]=0;n->proc_cs=n->proc=0;break;
    }
    case W_GETCLASSINFO:{
        char name[32];
        if(string(p,a+4,name,sizeof name)<=0) {result=0;break;}
        WClass *cls=other_class(n,name);
        if(cls) {
            v=ptr(p,a,26,1);if(!v) goto bad;
            memcpy(p->ram+v,cls->raw,26);putw16(p,v+22,ARG(4));putw16(p,v+24,ARG(6));break;
        }
        if(compare(name,n->class_name)) {result=0;break;}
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
        p->r[DI]=n->data;p->r[SI]=p->previous;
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
    case W_DIRECTRESALLOC:
        result=ARG(4)==n->data?heap_op(p,W_GLOBALALLOC,0,ARG(0),2):0;
        break;
    case W_LOADICONHANDLER:result=load_icon_masks(p,ARG(2),ARG(0));break;
    case W_DRAWICON:result=draw_masks(p,ARG(6),(int16_t)ARG(4),(int16_t)ARG(2),ARG(0));break;
    case W_SHOWSCROLLBAR:{
        unsigned id=ARG(4),bar=ARG(2),bits=bar==3?3:bar==1?2:1;
        result=valid_window(n,id)&&bar<=3;
        if(!result) break;
        if(bar==2) {
            if(id<BUTTON) {result=0;break;}
            n->control[id-BUTTON].hidden=!ARG(0);
        } else if(id==WINDOW) {
            n->style=(n->style&~(bits<<20))|(ARG(0)?bits<<20:0);
        } else {
            WControl *c=n->control+id-BUTTON;
            c->bars=(c->bars&~bits)|(ARG(0)?bits:0);
            c->style_hi=(c->style_hi&~(bits<<4))|(ARG(0)?bits<<4:0);
            n->resize_pending|=1ULL<<(id-BUTTON);
            n->paint_pending|=1ULL<<(id-BUTTON);
        }
        n->dirty=1;break;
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
        if(!v) goto bad;
        if(n->proc_cs) {
            char name[32]={0};
            WClass *cls=other_class(n,"");
            if(!cls||word(p,v+6)||word(p,v+8)>64||
               string(p,v+22,name,sizeof name)<=0||!compare(name,n->class_name)||other_class(n,name)||
               !((word(p,v+4)==NE_GATE&&word(p,v+2)==W_DEFDLGPROC&&ne_bound(&n->imports,W_DEFDLGPROC))||
                 executable_address(p,word(p,v+4),word(p,v+2)))) {result=0;break;}
            memcpy(cls->raw,p->ram+v,26);memcpy(cls->name,name,sizeof name);
            result=2+(cls-n->classes);break;
        }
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
        /* Class registration survives in a live earlier instance. Import
           only on demand and resolve its procedure in this task's code. */
        if(!n->proc_cs&&p->previous&&p->peer&&!p->peer->stop) {
            NE *first=&p->peer->ne;
            if(!compare(first->class_name,name)&&first->proc_cs&&
               executable_address(p,first->proc_cs,first->proc)) {
                memcpy(n->cls,first->cls,26);memcpy(n->class_name,first->class_name,sizeof n->class_name);
                n->proc=first->proc;n->proc_cs=first->proc_cs;
                n->extra_size=first->extra_size;
                if(riff_u32(n->cls+18)) n->menu=load_menu(p,riff_u32(n->cls+18),0);
            }
        }
        WClass *cls=other_class(n,name);
        /* A hidden, unowned message sink must not consume the sole
           visible frame. Keep its class and handle in the task namespace. */
        int sink=!ARG(8)&&!LONGARG(18)&&!ARG(6)&&b.w<=1&&b.h<=1;
        if((sink||ARG(8)==WINDOW||custom_child(n,ARG(8)))&&cls&&n->children<control_limit(n)) {
            unsigned i=n->children++;
            result=receiver=BUTTON+i;
            n->control[i]=(WControl){.box=b,.parent=sink?65535:ARG(8),.id=ARG(6),.style=ARG(18),.style_hi=ARG(20),.edit=4,.bars=(ARG(20)>>4)&3,.cls=cls-n->classes,.hidden=!(ARG(20)&0x1000)};
            if(LONGARG(22)&&string(p,a+22,window_text(n,result),64)<0) goto bad;
            msg=WM_CREATE;
        } else if(ARG(8)==WINDOW&&!compare(name,"MDICLIENT")) {
            unsigned params=mapped(p,LONGARG(0),4,0);
            if(!params||!n->window.w||n->children>=control_limit(n)) {result=0;break;}
            unsigned i=n->children++;
            n->control[i]=(WControl){.box=b,.parent=WINDOW,.id=ARG(6),.edit=7,
                .style=ARG(18),.style_hi=ARG(20),.hidden=!(ARG(20)&0x1000)};
            n->control[i].extra[0]=word(p,params+2);
            n->control[i].extra[1]=word(p,params+2)>>8;
            result=BUTTON+i;
        } else if((ARG(8)==WINDOW||custom_child(n,ARG(8)))&&(!compare(name,"BUTTON")||!compare(name,"EDIT")||!compare(name,"STATIC")||!compare(name,"LISTBOX")||!compare(name,"SCROLLBAR"))&&n->window.w&&n->children<control_limit(n)) {
            unsigned i=n->children++;
            n->control[i]=(WControl){.parent=ARG(8),.hidden=!(ARG(20)&0x1000)};
            result=BUTTON+i;n->control[i].box=b;n->control[i].id=ARG(6);n->control[i].style=ARG(18);
            n->control[i].edit=!compare(name,"EDIT")?1:!compare(name,"STATIC")?2:!compare(name,"LISTBOX")?6:!compare(name,"SCROLLBAR")?3:0;
            if(LONGARG(22)&&string(p,a+22,window_text(n,result),32)<0) goto bad;
            if(n->control[i].edit==1&&(ARG(18)&4)&&!n->edit.owner) {
                if(!edit_create(p,result)) {n->children--;result=0;break;}
                n->focus=result;
            }
            if(!i) {n->id=ARG(6);n->child=b;}
        } else if(!ARG(8)&&(cls||!compare(name,n->class_name))&&n->proc_cs&&!n->window.w) {
            if(cls) {
                uint8_t *raw=cls->raw;
                unsigned ip=raw[2]+256u*raw[3],cs=raw[4]+256u*raw[5];
                if(!executable_address(p,cs,ip)) return;
                WClass first;
                memcpy(first.raw,n->cls,sizeof first.raw);memcpy(first.name,n->class_name,sizeof first.name);
                memcpy(n->cls,raw,sizeof cls->raw);memcpy(n->class_name,cls->name,sizeof cls->name);
                *cls=first;n->proc_cs=cs;n->proc=ip;
                n->extra_size=smaller(n->cls[8]+256*n->cls[9],sizeof n->extra);
                unsigned menu=riff_u32(n->cls+18);
                if(menu) n->menu=load_menu(p,menu,0);
            }
            n->title[0]=0;
            if(LONGARG(22)&&string(p,a+22,n->title,sizeof n->title)<0) goto bad;
            /* A hidden frame can be created before the first sizing pass. */
            b.w=larger(48,b.w);b.h=larger(32,b.h);
            n->style=LONGARG(18);n->focus=WINDOW;
            if(b.w>512) {
                n->client_stride=80;
                if(b.x==32) b.x=0;
            }
            if(b.y+b.h>342&&b.y==36) b.y=larger(0,342-b.h);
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
            n->control[ARG(2)-BUTTON].hidden=!ARG(0);n->dirty=1;
            if(ARG(0)&&custom_child(n,ARG(2))) post(p,ARG(2),WM_PAINT,0,0,0);
            break;
        }
        if(ARG(2)!=WINDOW||!n->window.w) goto bad;
        result=n->visible;show_state(n,ARG(0));
        if(n->visible) {
            if(n->menu&&!result) post(p,WINDOW,5,0,n->window.w-8,n->window.h-40);
            enqueue(p,WM_PAINT);
        }
        break;
    case W_BEGINDEFERWINDOWPOS:
        if(n->deferring||ARG(0)>NE_CHILDREN) {result=0;break;}
        n->show_mask=n->hide_mask=n->deferred_mask=0;n->deferring=1;result=0x703;break;
    case W_DEFERWINDOWPOS:{
        if(!n->deferring||ARG(14)!=0x703) {result=0;break;}
        unsigned id=ARG(12),flags=ARG(0),i=id-BUTTON;
        if(i>=n->children||i>=NE_CHILDREN||(!(flags&1)&&(ARG(4)>32767||ARG(2)>32767))) {
            n->deferring=0;result=0;break;
        }
        if(!(n->deferred_mask>>i&1)) {
            n->deferred[i]=n->control[i].box;
            n->deferred_mask|=1u<<i;
        }
        if(flags&64) {n->show_mask|=1u<<i;n->hide_mask&=~(1u<<i);}
        if(flags&128) {n->hide_mask|=1u<<i;n->show_mask&=~(1u<<i);}
        Box *b=&n->deferred[i];
        if(!(flags&2)) {b->x=(int16_t)ARG(8);b->y=(int16_t)ARG(6);}
        if(!(flags&1)) {b->w=ARG(4);b->h=ARG(2);}
        result=0x703;break;
    }
    case W_ENDDEFERWINDOWPOS:
        if(!n->deferring||ARG(0)!=0x703) {result=0;break;}
        n->deferring=0;
        for(unsigned i=0;i<n->children&&i<NE_CHILDREN;i++) if(n->deferred_mask>>i&1) {
            WControl *c=n->control+i;
            Box b=n->deferred[i];
            if(n->show_mask>>i&1) c->hidden=0;
            if(n->hide_mask>>i&1) c->hidden=1;
            if(custom_child(n,BUTTON+i)) {
                if(c->box.w!=b.w||c->box.h!=b.h) n->resize_pending|=1ULL<<i;
                n->paint_pending|=1ULL<<i;
            }
            c->box=b;
        }
        n->dirty=1;break;
    case W_SETWINDOWPOS:case W_MOVEWINDOW:{
        unsigned flags=api==W_MOVEWINDOW?0:ARG(0);
        unsigned id=ARG(bytes-2);
        if(!valid_window(n,id)) {result=0;break;}
        if(id!=WINDOW) {
            Box *b=&n->control[id-BUTTON].box;
            if(!(flags&2)) {b->x=(int16_t)ARG(8);b->y=(int16_t)ARG(6);}
            if(!(flags&1)&&(b->w!=(int)ARG(4)||b->h!=(int)ARG(2))) {
                b->w=ARG(4);b->h=ARG(2);
                fit_dialog(n,id,b->w,b->h);
                if(custom_child(n,id)) {
                    Box client=control_client(n->control+id-BUTTON);
                    receiver=id;msg=5;l=client.w;h=client.h;
                }
            }
            if(custom_child(n,id)&&!(flags&8)) post(p,id,WM_PAINT,0,0,0);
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
        if(ARG(8)!=WINDOW) {result=0;break;}
        if(LONGARG(0)&&!executable_address(p,ARG(2),ARG(0))) return;
        n->timer_proc=LONGARG(0);
        n->interval=larger(ARG(4),10);n->deadline=n->time+n->interval;
        result=n->timer=ARG(6)?ARG(6):1;break;
    case W_KILLTIMER:
        result=ARG(2)==WINDOW&&n->interval&&n->timer==ARG(0);
        if(result) n->timer_proc=n->interval=0;
        break;
    case W_GETWINDOWTEXTLENGTH:
        result=is_editor(n,ARG(0))?n->edit.len:window_call(p,api,a);break;
    case W_GETWINDOWTEXT:
        result=is_editor(n,ARG(6))?edit_message(p,13,ARG(0),LONGARG(2)):window_call(p,api,a);break;
    case W_SETWINDOWTEXT:
        result=is_editor(n,ARG(4))?edit_message(p,12,0,LONGARG(0)):window_call(p,api,a);break;
    case W_TRANSLATEMDISYSACCEL:
        result=mdi_key(p,ARG(4),mapped(p,LONGARG(0),18,0));break;
    case W_DEFFRAMEPROC:{
        unsigned client=ARG(8);
        result=0;
        if(ARG(10)!=WINDOW) break;
        if(ARG(6)==WM_CLOSE) {n->visible=0;msg=WM_DESTROY;break;}
        if(!mdi_client(n,client)) break;
        if(ARG(6)==5&&ARG(4)!=1) {
            n->control[client-BUTTON].box=(Box){0,0,ARG(0),ARG(2)};n->dirty=1;
        } else if(ARG(6)==WM_COMMAND) {
            for(unsigned i=0;i<n->children;i++)
                if(n->control[i].id==ARG(4)&&mdi_owner(n,BUTTON+i)==client)
                    mdi_activate(n,client,BUTTON+i);
        }
        break;
    }
    case W_DEFMDICHILDPROC:
        result=0;
        if(!mdi_owner(n,ARG(8))) break;
        if(ARG(6)==7) mdi_activate(n,mdi_owner(n,ARG(8)),ARG(8));
        if(ARG(6)==WM_CLOSE&&dialog_suffix(n,ARG(8))) {receiver=ARG(8);msg=WM_DESTROY;}
        break;
    case W_SENDMESSAGE:case W_POSTMESSAGE:
        if(api==W_SENDMESSAGE&&ARG(8)>=BUTTON&&valid_window(n,ARG(8))&&
           n->control[ARG(8)-BUTTON].edit==6&&ARG(6)>=0x400) {
            result=directory_message(p,n->control+ARG(8)-BUTTON,ARG(6),ARG(4),LONGARG(0));break;
        }
        if(api==W_SENDMESSAGE&&mdi_client(n,ARG(8))) {
            unsigned client=ARG(8),child=ARG(4),command=ARG(6);
            result=0;
            if(command==0x220) {
                result=mdi_new(p,client,LONGARG(0),mdi_create);
                if(result) {receiver=result;msg=WM_CREATE;}
            } else if(command==0x221&&mdi_owner(n,child)==client&&dialog_suffix(n,child)) {
                receiver=child;msg=WM_DESTROY;
            } else if(command==0x222) mdi_activate(n,client,child);
            else if(command==0x224) mdi_next(n,client,child,ARG(0));
            else if(command>=0x226&&command<=0x228)
                result=!!arrange_children(n,command==0x226?W_TILECHILDWINDOWS:
                    command==0x227?W_CASCADECHILDWINDOWS:W_ARRANGEICONICWINDOWS,client,child);
            else if(command==0x229) result=n->control[client-BUTTON].checked;
            break;
        }
        if(is_editor(n,ARG(8))) {
            result=api==W_POSTMESSAGE?(unsigned)post(p,ARG(8),ARG(6),ARG(4),ARG(0),ARG(2)):
                edit_message(p,ARG(6),ARG(4),LONGARG(0));
            break;
        }
        if(ARG(8)!=WINDOW) {
            if(!valid_window(n,ARG(8))||n->control[ARG(8)-BUTTON].edit!=4) {result=0;break;}
            receiver=ARG(8);
        }
        if(api==W_POSTMESSAGE) {
            unsigned before=n->used;
            result=post(p,receiver,ARG(6),ARG(4),ARG(0),ARG(2));
            if(n->used>before) n->priority_post[before]=POSTED;
        }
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
        if(!n->quit&&n->journal.record&&n->event[j]==256&&!n->priority_post[j]&&(!skip||(ARG(0)&1))) {
            unsigned key=n->param[j][1]&255;
            if(journal_call(p,J_RECORD,256,key|(virtual_key(key,0)<<8),n->param[j][3],n->stamp[j])) {
                n->priority_post[j]=JOURNAL_PENDING;
                return;
            }
        }
        if(!n->quit&&n->keyboard_hook[0]&&n->event[j]==256&&
           (!n->priority_post[j]||n->priority_post[j]==JOURNALED)&&
           (!skip||(ARG(0)&1))) {
            for(unsigned i=0;i<n->used;i++) if(n->priority_post[i]==KEY_PENDING) goto deliver;
            n->priority_post[j]=KEY_PENDING;
            keyboard_callback(p,n->keyboard_hook[0],0,n->param[j][1],pack(n->param[j][2],n->param[j][3]),KEY_HOOK);
            return;
        }
deliver:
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
        result=0;
        if(v&&word(p,v+2)==256) {
            unsigned ch=word(p,v+4);
            if((n->keys[17]&128)&&ch>='A'&&ch<='Z') ch-=64;
            result=post(p,word(p,v),258,ch,1,0);
        }
        break;
    case DISPATCH:
        v=ptr(p,a,18,0);
        if(v&&is_editor(n,word(p,v))) {
            result=edit_message(p,word(p,v+2),word(p,v+4),farval(p,v+6));break;
        }
        if(!v) goto bad;
        receiver=word(p,v);
        if(receiver!=WINDOW&&(!valid_window(n,receiver)||n->control[receiver-BUTTON].edit!=4)) goto bad;
        msg=word(p,v+2);wp=word(p,v+4);l=word(p,v+6);h=word(p,v+8);
        if(msg==275&&pack(l,h)) {
            if(!n->interval||wp!=n->timer||pack(l,h)!=n->timer_proc) {msg=0;result=0;break;}
            if(!executable_address(p,h,l)) return;
            unsigned old=n->proc,cs_old=n->proc_cs;
            n->proc=l;n->proc_cs=h;
            p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
            p->r[AX]=p->r[DX]=0;
            callback(p,msg,wp,(uint16_t)n->time,n->time>>16,0);
            n->proc=old;n->proc_cs=cs_old;
            return;
        }
        result=0;break;
    case DEFAULT_PROC:
        if(ARG(6)==0x11) {result=1;break;}
        if(ARG(6)==WM_CLOSE) {n->visible=0;msg=WM_DESTROY;}
        result=0;break;
    case INVALIDATE:
        if(ARG(6)!=WINDOW) {
            result=valid_window(n,ARG(6))&&(!LONGARG(2)||mapped(p,LONGARG(2),8,0));
            if(result) {
                n->dirty=1;
                if(custom_child(n,ARG(6))) post(p,ARG(6),WM_PAINT,0,0,0);
            }
            break;
        }
        if(ARG(0)&&!LONGARG(2)) n->erase=1;
        enqueue(p,WM_PAINT);break;
    case BEGIN_PAINT:
        v=ptr(p,a,32,1);
        if(!v) goto bad;
        if(custom_child(n,ARG(4))) {
            unsigned id=ARG(4),j=find_event(n,id,WM_PAINT,WM_PAINT);
            if(j<n->used) remove_event(n,j);
            result=child_dc(n,id);
            if(result) {
                Box b=control_client(n->control+id-BUTTON);
                memset(p->ram+v,0,32);putw16(p,v,result);
                putw16(p,v+2,1);putw16(p,v+8,b.w);putw16(p,v+10,b.h);
            }
            break;
        }
        if(ARG(4)!=WINDOW||n->painting) goto bad;
        /* BeginPaint validates the update region, including invalidations
           posted between dispatch and the application's BeginPaint. */
        for(unsigned i=0;i<n->used;i++)
            if(n->event[i]==WM_PAINT&&n->param[i][0]==WINDOW) {remove_event(n,i);break;}
        for(int i=0;i<32;i++) p->ram[v+i]=0;
        putw16(p,v,DC);putw16(p,v+2,1);
        putw16(p,v+8,n->window.w-8);putw16(p,v+10,n->window.h-24);
        if(n->erase) {
            unsigned brush=n->cls[16]+256u*n->cls[17];
            memset(n->pixels,brush==0x104?255:0,ne_pitch(n)*342);
            n->erase=0;
        }
        n->painting=1;n->dc[0]=default_dc();n->dc[0].clip.w=ne_pitch(n)*8;n->dc_live|=1;n->runs=0;n->text[0]=0;result=DC;break;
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
        if(api==W_EXTTEXTOUT||ARG(10)!=DC) {
            unsigned ext=api==W_EXTTEXTOUT,flags=ext?ARG(14):0,count=ARG(ext?4:0);
            WDC *d=lookup_dc(n,ARG(ext?20:10));
            if(flags&~6u||count>=sizeof n->text||!d) goto bad;
            if(flags||(ext&&LONGARG(0))||d!=n->dc) {
                Box dev=device(n,d),clip=intersect(dev,d->clip);
                int ox=d->vx-d->wx,oy=d->vy-d->wy;
                Surface dst={n->pixels,ne_pitch(n)*8,342,ne_pitch(n),1};
                if(d->owner&&custom_child(n,d->owner)) {
                    Box b=ne_child_bounds(n,d->owner-BUTTON);
                    ox+=b.x;oy+=b.y;clip.x+=b.x;clip.y+=b.y;
                    clip=intersect(clip,device(n,n->dc));
                } else if(d->bitmap) {
                    WObject *o=object(n,d->bitmap);
                    if(!o||o->type!=BITMAP) {result=0;break;}
                    dst=(Surface){bitmap_data(n,o->base),dev.w,dev.h,(dev.w+15)/16*2,1};
                } else if(d!=n->dc) {result=0;break;}
                unsigned src=count?ptr(p,a+(ext?6:2),count,0):0;
                unsigned dx=ext&&LONGARG(0)?ptr(p,a,count*2,0):0;
                WRect r=flags?read_rect(p,a+10):(WRect){0};
                if(p->stop) return;
                Box rect={r.x+ox,r.y+oy,r.r-r.x,r.b-r.y};
                if(flags&2) fill(&dst,clip,rect,dark(d->bg)?INK:WHITE);
                if(flags&4) clip=intersect(clip,rect);
                int x=(int16_t)ARG(ext?18:8)+ox,y=(int16_t)ARG(ext?16:6)+oy;
                if(!ext&&d->mode==2)
                    fill(&dst,clip,(Box){x,y,count*8,16},dark(d->bg)?INK:WHITE);
                for(unsigned i=0;i<count;i++) {
                    char glyph[2]={p->ram[src+i],0};
                    label(&dst,clip,x,y+4,glyph,dark(d->fg)?INK:WHITE,1);
                    x+=dx?(int16_t)word(p,dx+i*2):8+d->extra;
                }
                n->dirty=n->has_pixels=1;break;
            }
            a+=4;
        }
        if(!lookup_dc(n,ARG(bytes==22?16:10))||ARG(bytes==22?16:10)!=DC||ARG(0)>=sizeof n->text) goto bad;
        v=ptr(p,a+2,ARG(0),0);
        if(!v) goto bad;
        for(unsigned i=0;i<ARG(0);i++) n->text[i]=p->ram[v+i];
        n->text[ARG(0)]=0;n->tx=(int16_t)ARG(bytes==22?14:8);n->ty=(int16_t)ARG(bytes==22?12:6);
        if(n->has_pixels||n->runs>=12) {
            Surface dst={n->pixels,ne_pitch(n)*8,342,ne_pitch(n),1};
            WDC *d=n->dc;
            Box clip=intersect(device(n,d),d->clip);
            for(unsigned i=0;i<n->runs;i++)
                label(&dst,device(n,d),n->run[i].x,n->run[i].y,n->run[i].text,INK,1);
            n->runs=0;
            if(d->mode==2) fill(&dst,clip,(Box){n->tx,n->ty,8*ARG(0),16},dark(d->bg)?INK:WHITE);
            for(unsigned i=0;i<ARG(0);i++) {
                char glyph[2]={n->text[i],0};
                label(&dst,clip,n->tx+i*(8+d->extra),n->ty+4,glyph,dark(d->fg)?INK:WHITE,1);
            }
            n->dirty=n->has_pixels=1;break;
        }
        n->run[n->runs].x=n->tx;n->run[n->runs].y=n->ty;
        for(unsigned i=0;i<=ARG(0);i++) n->run[n->runs].text[i]=n->text[i];
        n->runs++;n->dirty=1;break;
    case END_PAINT:
        if(custom_child(n,ARG(4))) {
            v=ptr(p,a,32,0);if(!v) goto bad;
            unsigned id=word(p,v);
            if(!lookup_dc(n,id)||n->dc[dc_index(id)].owner!=ARG(4)) {result=0;break;}
            n->dc_live&=~(1u<<dc_index(id));n->dc_saved&=~(1u<<dc_index(id));n->dirty=1;n->paints++;break;
        }
        if(!n->painting||ARG(4)!=WINDOW||!ptr(p,a,32,0)) goto bad;
        n->painting=0;if(!n->dc_refs[0]) n->dc_live&=~1u;n->dirty=1;n->paints++;break;
    case POST_QUIT:n->quit=1;n->exit_code=ARG(0);break;
    case W_GETOPENFILENAME:case W_GETSAVEFILENAME:
    case W_SHELLABOUT:case W_CHOOSEFONT:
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
        result=valid_window(n,ARG(0));
        if(ARG(0)==WINDOW||custom_child(n,ARG(0))) {
            unsigned i=find_event(n,ARG(0),WM_PAINT,WM_PAINT);
            if(i<n->used) {remove_event(n,i);msg=WM_PAINT;receiver=ARG(0);}
        }
        break;
    case W_DESTROYWINDOW:
        if(ARG(0)==FIND_WINDOW&&n->find.ref) {find_action(p,1);break;}
        if(ARG(0)!=WINDOW) {
            result=0;
            if(!dialog_suffix(n,ARG(0))||n->depth>=NE_CALLBACKS) break;
            for(v=0;v<n->depth;v++) if(n->frame[v].send==CHILD_DESTROY+ARG(0)) break;
            if(v<n->depth) break;
            receiver=ARG(0);msg=WM_DESTROY;break;
        }
        n->visible=0;msg=WM_DESTROY;break;
    default:
        if(api>=W_SNDPLAYSOUND&&api<=W_MMIOCREATECHUNK) result=multimedia(p,api,a);
        else if((api>=W_SETRECT&&api<=W_UNIONRECT)||api==W_EQUALRECT) result=rect_call(p,api,a);
        else if(import_dll(entry)[0]=='G'||(api>=W_GETDC&&api<=W_RELEASEDC)||(api>=W_FILLRECT&&api<=W_FRAMERECT))
            result=gdi_call(p,api,a,bytes);
        else result=window_call(p,api,a);
        break;
    }
    #undef ARG
    if(p->stop) return;
    p->r[SP]=sp+4+bytes;p->ip=ret;p->s[CS]=cs;
    p->r[AX]=result;p->r[DX]=api==INIT_TASK?p->show:result>>16;
    if((api==W_CREATEDIALOGPARAM||api==W_CREATEDIALOG)&&result&&!msg) {init_next(p,0);return;}
    if(msg) {
        if(receiver==WINDOW&&msg==WM_DESTROY&&api!=W_SENDMESSAGE) ne_shell_window(p,0);
        int mdi=receiver!=WINDOW&&mdi_owner(n,receiver)&&
            (api==W_DEFMDICHILDPROC||(api==W_SENDMESSAGE&&mdi_client(n,word(p,a+8))));
        callback(p,msg,wp,l,h,(api==CREATE||api==W_CREATEWINDOWEX)?p->ram+a:
            mdi&&msg==WM_CREATE?mdi_create:0);
        if(!p->stop&&receiver==WINDOW&&msg==WM_CREATE&&(api==CREATE||api==W_CREATEWINDOWEX))
            ne_shell_window(p,1);
        if(!p->stop&&receiver!=WINDOW) {
            const uint8_t *cls=n->classes[n->control[receiver-BUTTON].cls].raw;
            unsigned ip=cls[2]+256u*cls[3],sel=cls[4]+256u*cls[5];
            if(!executable_address(p,sel,ip)) return;
            putw16(p,ne_address(p,n->data,p->r[SP]+12,2,1),receiver);
            p->s[CS]=sel;p->ip=ip;
            if(api==W_DESTROYWINDOW||(mdi&&msg==WM_DESTROY)) n->frame[n->depth-1].send=CHILD_DESTROY+receiver;
        }
        if(!p->stop&&api==W_SENDMESSAGE&&!mdi) n->frame[n->depth-1].send=1;
    }
    return;
bad:
    fault(p,BAD_API,entry->ordinal);
}
int ne_step(PC *p) {
    if(p->ne.popup.handle) {p->waiting=1;return 0;}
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
    Box b=ne_child_bounds(n,i);
    b.x+=n->window.x+4;b.y+=n->window.y+20+(n->menu?16:0);return b;
}
Box ne_item(NE *n,unsigned i) {
    int pos=0;
    unsigned parent=n->item[i].parent;
    for(unsigned j=0;j<i;j++) pos+=n->item[j].parent==parent;
    int x=n->window.x+4,y=n->window.y+20;
    if(n->popup.handle==0x300+parent) return (Box){n->popup.x,n->popup.y+pos*16,144,16};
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
    if(n->popup.handle) {
        unsigned hit=0;
        for(unsigned i=0;i<n->menu_count;i++)
            if(n->popup.handle==0x300u+n->item[i].parent&&inside(ne_item(n,i),x,y)) {hit=i+1;break;}
        if(n->popup.selected!=hit) {n->popup.selected=hit;n->dirty=1;}
        int release=!down&&n->pressed;
        n->pressed=down;
        if(key==27||release||key==13) {
            if(key!=27&&hit) {
                WMenu *item=n->item+hit-1;
                if(item->flags&(3|16|0x800)) return;
                if(!post(p,WINDOW,WM_COMMAND,item->id,0,0)) p->r[AX]=0;
                else n->priority_post[n->used-1]=POSTED;
            }
            n->popup.handle=n->popup.selected=0;
            n->dirty=1;p->waiting=0;
        }
        return;
    }
    if(n->modal) {dialog_input(p,key,x,y,down);return;}
    if(n->find.ref&&find_input(p,key,x,y,down)) return;
    if(n->visible) {
        if(n->capture==60) {
            if(!down) {
                n->capture=0;
                w.w=larger(80,smaller(512-w.x,x-w.x+n->dx));
                w.h=larger(64,smaller(342-w.y,y-w.y+n->dy));
                n->window=w;n->dirty=n->erase=1;
                post(p,WINDOW,5,0,w.w-8,w.h-(n->menu?40:24));
                enqueue(p,WM_PAINT);
            }
            n->pressed=down;return;
        }
        if((n->captured||n->client_button)&&key!=27&&key!=-1) {
            int cx=x-w.x-4,cy=y-w.y-20-(n->menu?16:0);
            unsigned button=n->client_button?n->client_button:1;
            unsigned owner=n->captured?n->captured:n->mouse_owner;
            if(custom_child(n,owner)) {
                Box b=ne_control(n,owner-BUTTON);cx=x-b.x;cy=y-b.y;
            } else owner=WINDOW;
            if(move) post(p,owner,512,down?button:0,cx,cy);
            if(down!=n->pressed) post(p,owner,(button==2?516:513)+!down,down?button:0,cx,cy);
            if(!down) n->client_button=n->mouse_owner=0;
            n->pressed=down;return;
        }
        if(key==27) enqueue(p,WM_CLOSE);
        else if(key>0&&custom_child(n,n->focus)&&key!=9) post(p,n->focus,256,key,1,0);
        else if(key>0&&is_editor(n,n->focus)) edit_key(p,key);
        else if(key==9&&n->children) {
            n->focus=n->focus<BUTTON||n->focus+1>=BUTTON+n->children?BUTTON:n->focus+1;
            n->dirty=1;
        } else if(key>0&&n->focus>=BUTTON&&n->focus<BUTTON+n->children&&n->control[n->focus-BUTTON].edit==1) {
            edit_character(p,n->focus,key);
        } else if((key==13||key==' ')&&n->children) {
            unsigned id=n->focus>=BUTTON?n->focus:BUTTON;
            if(id<BUTTON+n->children&&!(n->disabled>>id&1)&&!ne_child_hidden(n,id-BUTTON)) {
                WControl *c=n->control+id-BUTTON;
                button_state(n,id-BUTTON);
                post(p,c->parent?c->parent:WINDOW,WM_COMMAND,c->id,id,0);
            }
        } else if(key>0) post(p,WINDOW,256,key,1,0);
        if(down&&!n->pressed) {
            if((n->style&0x40000)&&inside((Box){w.x+w.w-9,w.y+w.h-9,9,9},x,y)) {
                n->capture=60;n->dx=w.x+w.w-x;n->dy=w.y+w.h-y;
            } else if(inside(close,x,y)) n->capture=2;
            else if(inside((Box){w.x,w.y,w.w,20},x,y)) {
                n->capture=3;n->dx=x-w.x;n->dy=y-w.y;
            } else {
                int taken=0;
                for(unsigned i=0;i<n->menu_count;i++) {
                    if(n->item[i].parent&&n->item[i].parent!=n->menu_open) continue;
                    if(!inside(ne_item(n,i),x,y)) continue;
                    if(n->item[i].flags&16) {
                        n->menu_open=n->menu_open==i+1?0:i+1;
                        if(n->menu_open) {
                            unsigned pos=0;
                            for(unsigned j=0;j<i;j++) if(!n->item[j].parent) pos++;
                            post(p,WINDOW,0x116,n->menu,0,0);
                            post(p,WINDOW,0x117,0x301+i,pos,0);
                        }
                    }
                    else {
                        n->menu_open=0;
                        if(n->item[i].id&&!(n->item[i].flags&3)) n->capture=64+i;
                    }
                    taken=1;break;
                }
                if(!taken) {
                    int dismissed=n->menu_open!=0;
                    n->menu_open=0;
                    for(unsigned i=n->children;i--;) if(!ne_child_hidden(n,i)&&
                        (n->control[i].edit||(n->control[i].style&15)!=7)&&
                        !(n->disabled>>(BUTTON+i)&1)&&inside(ne_control(n,i),x,y)) {
                        n->focus=BUTTON+i;
                        taken=1;
                        if(custom_child(n,n->focus)) {
                            unsigned right=n->swapped!=n->alternate;
                            Box b=ne_control(n,i);
                            Box client=control_client(n->control+i);
                            if(n->control[i].bars&MDI_FRAME) {
                                mdi_activate(n,n->control[i].parent,BUTTON+i);
                                b.x+=2;b.y+=18;
                                if(x<b.x||y<b.y||x>=b.x+client.w||y>=b.y+client.h) break;
                            }
                            if(x>=b.x+client.w||y>=b.y+client.h) {
                                int vert=x>=b.x+client.w;
                                int pos=vert?y-b.y:x-b.x,len=vert?client.h:client.w;
                                if(pos<len) post(p,n->focus,0x114+vert,
                                    pos<12?0:pos>=len-12?1:pos<len/2?2:3,0,0);
                                break;
                            }
                            n->mouse_owner=n->focus;n->client_button=right?2:1;
                            post(p,n->focus,right?516:513,n->client_button,x-b.x,y-b.y);
                        }
                        if(is_editor(n,n->focus)) edit_click(n,x,y);
                        if(!n->control[i].edit) n->capture=i?4+i:1;
                        break;
                    }
                    Box client={w.x+4,w.y+20+(n->menu?16:0),w.w-8,w.h-(n->menu?40:24)};
                    if(!taken&&!dismissed&&inside(client,x,y)) {
                        unsigned right=n->swapped!=n->alternate;
                        n->client_button=right?2:1;
                        post(p,WINDOW,right?516:513,n->client_button,x-client.x,y-client.y);
                    }
                }
            }
            n->dirty=1;
        } else if(!down&&n->pressed) {
            if(n->capture>=64) {
                unsigned i=n->capture-64;
                if(i<n->menu_count&&inside(ne_item(n,i),x,y)) post(p,WINDOW,WM_COMMAND,n->item[i].id,0,0);
            } else if(n->capture==1||n->capture>=4) {
                unsigned i=n->capture==1?0:n->capture-4;
                if(i<n->children&&!ne_child_hidden(n,i)&&inside(ne_control(n,i),x,y)) {
                    unsigned note=directory_pick(n,i,y);
                    if(!note) button_state(n,i);
                    post(p,n->control[i].parent?n->control[i].parent:WINDOW,WM_COMMAND,n->control[i].id,BUTTON+i,note);
                }
            }
            if(n->capture==2&&inside(close,x,y)) enqueue(p,WM_CLOSE);
            n->capture=0;n->dirty=1;
        }
        if(down&&n->capture==3&&(x-n->dx!=w.x||y-n->dy!=w.y)) {
            n->window.x=larger(smaller(0,512-w.w),smaller(470,x-n->dx));n->window.y=larger(0,smaller(320,y-n->dy));
            n->dirty=1;
        }
    }
    n->pressed=down;
}
