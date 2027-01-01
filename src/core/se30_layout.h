/* Fixed M9.1 address and disk anchors. Exclusive ends. Keep these plain
   integer literals for assembly, linker preprocessing and the host reader. */
#ifndef WIN68K_SE30_LAYOUT_H
#define WIN68K_SE30_LAYOUT_H
#define SE30_LAYOUT_VERSION 1
/* Published probe ABI, word offsets from TRACE except GUEST_WORDS. */
#define SE30_TRACE 0xf0000
#define SE30_TRACE_BYTES 1024
#define SE30_TRACE_USED 68
#define SE30_TRACE_SCENE 69
#define SE30_TRACE_DESKTOP 76
#define SE30_TRACE_RESERVED 77
#define SE30_TRACE_GUEST 78
#define SE30_TRACE_FULL_CACHE 79
#define SE30_TRACE_TASK 80
#define SE30_TRACE_GUEST_WORDS 86
#define SE30_KERNEL 0x100000
#define SE30_TRANSFER 63488
#define SE30_SCENE 0x110000
#define SE30_CACHE 0x140000
#define SE30_STACK 0x160000
#define SE30_STACK_GUARD 0x17e000
#define SE30_GUEST 0x180000
#define SE30_PEER 0x1c0000
#define SE30_GLOBALS 0x200000
#define SE30_NATIVE 0x300000
#define SE30_NATIVE_FILE 0x20000
#define SE30_DESKTOP 0x330000
#define SE30_RESERVED 0x380000
#define SE30_EXPANDED 0x400000
#define SE30_LARGE_END 0x4c0000
#define SE30_LARGE_BUFPTR 0x4f0000
#define SE30_LARGE_MIN_TOP 0x500000
#define SE30_FULL_CACHE 0x500000
#define SE30_CACHE_BUFPTR 0x700000
#define SE30_ROM 0x800000
#define SE30_CACHE_SLOTS 256
#define SE30_SECTOR 512
#define SE30_FLOPPY 2880
#define SE30_BOOT_BYTES 1024
#define SE30_MAP 126
#define SE30_BODY 130
#define SE30_SLOTS 960
/* 67 new mapped sectors in the bitmap save/reopen test plus five spare. */
#define SE30_WRITE_RESERVE 72
#define SE30_DRIVER 64
#define SE30_ART 256
#define SE30_HEADER 320
#define SE30_SYSTEM 2048
#define SE30_HFS 18432
#define SE30_EXCHANGE 22528
#define SE30_SECTORS 25408
#endif
