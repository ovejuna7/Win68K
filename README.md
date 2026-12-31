# Win68K for Macintosh SE/30 and Quadra 700

**0.1.0-alpha12 | Source-only prerelease**

Win68K boots a 512 × 342 monochrome desktop on a 68030 Macintosh with 4 MiB of RAM. No System 7 installation or Windows media is needed for the default build. The desktop includes Program Manager, File Manager, a DOS prompt, Calculator, Notepad, Solitaire and two counter demos.

The original Win16 ClickCount program runs in the checked x86 interpreter. Its Windows calls dispatch to native 68030 services. Selected DOS loops also have a translator. This is an experimental compatibility layer. General Windows 3.1 application compatibility is still a development goal.

[Wine 10.0](third_party/README.md) is the primary reference for the Win16 interfaces. The host tools check KERNEL, USER and GDI against the bundled Wine specifications. The Macintosh runs Win68K's own 68030 implementations. No Wine installation is required.

## New in alpha12

More Windows 3.1 programs now enter guest code on the emulated SE/30. At both 4 and 128 MiB, 17 of the 28 unmodified executables in the local test panel reached that point, up from eight in alpha11. The nine additions are Calendar, Character Map, Clipboard Viewer, Control Panel, PIF Editor, Registration Editor, System Configuration Editor, Task Manager and Windows Tutorial.

Paintbrush and Windows Recorder also reached guest code in separate runs with their companion DLLs. Reaching guest code is a startup measurement. Windows Recorder can open its options, for example, but keyboard recording remains unfinished. Bring your own applications and dependencies for these tests.

Eight original Win16 probes now exercise selected behaviors against Windows 3.1. Native 68030 improvements include bitmap conversion and API lookup. The same disk supports the Quadra 700 in indexed color. Win16 client surfaces remain monochrome. Win32 applications are unsupported.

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

The development test-m9 run passed with no skipped phases after rerunning Clock and Calendar following host emulator crashes. SE/30 tests used 4 and 128 MiB. Quadra 700 tests used 4 and 68 MiB. Hardware verification of this release is pending.

Expected SHA-256 for locally built default images with the tested tools

- Win68K-Desktop.dsk - `54f0334a3e72eb79c3fad53549e795e7c61d3e34b37f19409d01f2de0b8a2432`
- Win68K-External.dsk - `5bb92f155e1f59f20bfb020c5448ecb39c8d54b64d833137a3c3e871715ef116`

Run `Win68K.cmd test-desktop` to replay both drive configurations in MAME. The full Win68K.cmd test-m89 also needs the Visual Studio C++ toolchain with CMake and the Windows SDK, QEMU with qemu-system-m68k, the SE/30 firmware and the four external DOS fixture files listed in [tests](docs/TESTS.md).

Read the [source and license notes](docs/ORIGINS.md) before redistribution. Historical Windows source was consulted during development. This project makes no clean-room claim. The Wine reference files are used only in host checks. The supplied art license does not cover imported artwork.
