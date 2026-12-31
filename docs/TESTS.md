# Reproducing the SE/30 checks

For a normal build, install the pinned tools with Win68K.cmd setup on Windows. The default build and the Win16 interface checker are offline once the tools are installed. The three Wine 10.0 specification files are included in the source tree. Do not substitute a generated table from a Windows disc.

## Quick checks

```powershell
.\Win68K.cmd build-se30
python -I -B scripts/check_wine16.py
python -I -B tests/independence.py
.\Win68K.cmd test-desktop
```

The artwork test compares generated resources with the linked desktop, card module, SCSI image and both sparse floppy maps. It verifies checksums, negative cases for the importers and isolation of a synthetic icon. The desktop test requires the three firmware files listed in README.md. It replays disposable copies in MAME and confirms that neither floppy was changed.

## Full regression

Use a fresh checkout with no prior out directory, Windows installation, source CD, private assets or ledger. In addition to the build tools, provide Visual Studio C++ Build Tools with CMake, the Windows SDK, QEMU with qemu-system-m68k and the three firmware files. WIN68K_QEMU and WIN68K_PYTHON can override the executable paths. Supply these separate DOS inputs with their notices. They are not part of the boot floppies.

| Local input | Upstream and required notice | Expected executable SHA-256 |
| --- | --- | --- |
| local/m7/HELLO.COM | [Susam Pal](https://github.com/susam/hello) with LICENSE.md in local/m7 | d05f210487a15efc6154a9612ba8a3f2b94c6e131ee593b08c88e3ad8b0cbaa6 |
| local/m7/CGTRIS.EXE | [DosWorld](https://github.com/DosWorld/tetris) with LICENSE in local/m7 | 619273ddc819ae36a7037e678e7443a6e039fef24898715fe46b2259ce86793f |

Run Win68K.cmd test-m89. This runs the host suite and QEMU differential test, the service table checks, DOS and Win16 tests on MAME, a fresh trial disk with Open Watcom samples, two simultaneous guests, desktop and storage tests, the evidence ledger checks, original-art checks and a complete game of Solitaire. Run builds in the same folder sequentially. Tests use disposable media and no physical devices. A trial program that reaches only its startup diagnostic does not count as a working application.

## Interpreting the results

The inventory is out/m82/wine-ledger.csv. It includes 1,425 numeric entries across the three pinned Wine files, including later interfaces, constants and stubs. It is not a Windows 3.1 feature count. The interface checker verifies names, ordinals and total cleanup for 478 of 481 current bindings. The remaining three are Wine stubs. The tests separately check argument order, return values, clipping, selector access, stack preservation, display output and callbacks on exercised paths. Partial evidence is not certification of a whole API.

The optional benchmark commands referencing earlier private archives are for historical comparisons only. They are not prerequisites for test-m89.
