# Desktop resources

## Default floppy

Use Build-Win68K.cmd with no argument, or run the following after setup.

```powershell
.\Win68K.cmd build-se30
```

The output in out/se30 always uses original Win68K resources. The build does not scan the machine for Windows installations, use files under local/reference, or reuse a previous resource pack. The original-art generator uses the standard Python library and the project's small alphabet. No host fonts are rasterized. Both disk images contain Calculator, Notepad, File Manager and Solitaire.

## Owner-supplied artwork

Use just one of these examples. Replace the example path with a file or directory you are authorized to use. Close software that could be updating the installation before reading it.

```powershell
.\Win68K.cmd build-private "D:\WINDOWS"
.\Win68K.cmd build-private "D:\Images\Windows 3.1-cl1.vmdk"
.\Win68K.cmd build-private "D:\Images\Win31.bin"
```

Dragging the file or directory onto Build-Win68K.cmd is equivalent. The compatibility PowerShell entry point also accepts -Image and -Offline. Running build-private with no path fails. Only use trusted media. Keep private inputs out of Git, for example under local/disks.

Each invocation creates a fresh out/private-.../out/se30 directory. The launcher prints its location before building. Use the internal or external DSK in that folder directly in MAME. The standard boot-desktop command rebuilds the generic version. The options are deliberately separate because desktop graphics are linked into the desktop payload, the cards are linked into SOL.68K, and the shell graphics live in disk sectors. A C preprocessor switch alone would miss two of those paths.

| Owner input | What is read |
| --- | --- |
| Installed Windows 3.1 folder | Uncompressed 16-bit application and font resources in the selected directory and SYSTEM. A folder of selected supported EXEs works too. |
| VMDK | Standalone, uncompressed monolithic sparse version 1, up to 512 MiB on disk. One FAT16 partition with one of WINDOWS, WIN31 or WIN311. No parent, snapshots, split disks or external extents. |
| Source CD BIN | Mode 1 track, 2,352 bytes per sector, ISO 9660 with the supported WIN31/WIN31 tree. The filename is immaterial. A different layout named Win311.bin is not automatically compatible. |

The installed-file importer recognizes the tested numeric Windows 3.1 resources in PROGMAN, WINFILE, CONTROL, MAIN.CPL, NOTEPAD, CALC and SOL. It can supply ten monochrome icons, the File Manager strip, three raster fonts from VGASYS.FON, SSERIFE.FON and VGAFIX.FON, and 67 card graphics. It keeps the Win68K boot screen, pointer, frame controls and calculator symbols. Missing optional files retain generic art. Malformed input or no recognized assets fails the build. Other languages and versions can have different IDs. Compressed setup floppies are not supported directly.

The source-disc reader uses the existing bitmap, font, icon, cursor, splash and card resource layout. It reads a card resource list as data. No Windows system DLL, program or source file is used to implement an API. Neither importer mounts or modifies the originals or runs Windows programs. The builder never writes a physical floppy.

Personalized builds contain third-party graphics. Keep them private, including their images, linked modules, logs and screenshots. The [original-art license](../scripts/ART-LICENSE.txt) covers only the project's original assets.
