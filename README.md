# Win68K for Macintosh SE/30 and Quadra 700

**0.1.0-alpha11 | Source-only prerelease**

Win68K boots a 512 × 342 monochrome desktop on a 68030 Macintosh with 4 MiB of RAM. No System 7 installation or Windows media is needed for the default build. The desktop includes Program Manager, File Manager, a DOS prompt, Calculator, Notepad, Solitaire and two counter demos.

The original Win16 ClickCount program runs in the checked x86 interpreter. Its Windows calls dispatch to native 68030 services. Selected DOS loops also have a translator. This is an experimental compatibility layer. General Windows 3.1 application compatibility is still a development goal.

[Wine 10.0](third_party/README.md) is the primary reference for the Win16 interfaces. The host tools check KERNEL, USER and GDI against the bundled Wine specifications. The Macintosh runs Win68K's own 68030 implementations. No Wine installation is required.

## New in alpha11

The same disk now boots in MAME on the SE/30 and Quadra 700. The SE/30 keeps its 4 MiB minimum. The Quadra displays the desktop centered in a 640 by 480 indexed color mode. Win16 client surfaces remain monochrome and x86 code runs through the interpreter on the 68040.

Local tests exercised original Win16 versions of Winver, Clock, Notepad, Minesweeper, Solitaire, Calculator, Paintbrush with its companion DLL, Sound Recorder and Media Player. These applications, Microsoft artwork, sounds and Macintosh firmware are separate user inputs. The default disk contains the project's own desktop programs and fixtures.

The 28-program panel reached guest code in eight cases per RAM configuration. Paintbrush ran separately with its DLL. Application tests covered selected actions, including text editing, bitmap save and reopen, and measured WAV playback on the emulated SE/30. Expect incomplete dialogs, slow redraw, limited file handling and some graphical defects. Quadra audio and general color GDI remain open. No Win32 applications are supported.

## Build on Windows

Install Python 3.11 or later and 64-bit 7-Zip. If needed, set WIN68K_PYTHON to the full Python executable path. Double-click `Build-Win68K.cmd` without dropping a file onto it. On first use the setup script downloads and verifies the pinned tools. From a terminal, use the following commands.

```powershell
.\Win68K.cmd setup
.\Win68K.cmd build-se30
```

With the tools installed, build-se30 works offline. Use out/se30/Win68K-Desktop.dsk for the internal drive or out/se30/Win68K-External.dsk for drive 2. Both are 1,474,560-byte floppy images. Use disposable copies for experiments. The standalone desktop runs from RAM. Edits disappear at reset.

## Try the desktop

For MAME, supply your own firmware files under local/roms. Use macse30/97221136.rom, macse30/se30vrom.uk6 and adbmodem/342s0440-b.bin. Run Win68K.cmd boot-desktop. Open Accessories and double-click Win16 Counter. Click Add and try Calculator alongside it. Games contains Solitaire. Command-period acts as Escape or aborts a guest. To switch data floppies use File Manager, Disk, Eject Floppy. Browse the boot floppy on `A:`.

## Optional private artwork

The standard build always generates original monochrome art. After setup, use the following command to make a separate personalized image from an installed copy of Windows 3.1.

```powershell
.\Win68K.cmd build-private "D:\WINDOWS"
```

The builder prints the new folder under `out/private-…/out/se30`. This keeps the standard images separate. Use only media you are authorized to use. See [artwork options](docs/ARTWORK.md) for supported formats and limits. Keep personalized images, extracted data, screenshots and ROMs private.

## Verification and origins

The development build passed test-m61 and test-m89 on rerun. Some earlier attempts crashed in the host emulator. SE/30 tests used 4 and 128 MiB. Quadra 700 tests used 4 and 68 MiB. These are emulator results. Hardware verification of this release is pending.

Expected SHA-256 for locally built default images with the tested tools:

- Win68K-Desktop.dsk — `68fe44f091415dc1194f8a31f5d67841390c1acb929cdbe8adb6ac5a3f1ae795`
- Win68K-External.dsk — `680005e5f3c22ce27cba89471de639387c88cfed9eede1659ca8f6e138461f25`

Run `Win68K.cmd test-desktop` to replay both drive configurations in MAME. The full Win68K.cmd test-m89 also needs the Visual Studio C++ toolchain with CMake and the Windows SDK, QEMU with qemu-system-m68k, the SE/30 firmware and the four external DOS fixture files listed in [tests](docs/TESTS.md).

Read the [source and license notes](docs/ORIGINS.md) before redistribution. Historical Windows source was consulted during development. This project makes no clean-room claim. The Wine reference files are used only in host checks. The supplied art license does not cover imported artwork.
