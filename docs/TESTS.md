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

## Integration and performance checks

Run `Win68K.cmd test-m9` for the test-m89 phases and additional hardware and local checks. The optional Quadra 700 test needs the MAME macqd700 and adbmodem firmware sets under local/roms or a directory specified by WIN68K_QUADRA_ROMS. After test-m89, use the following command for the Quadra checks with shared fixtures only.

```powershell
python -I -B scripts/test_retail.py --quadra-roms local/roms --shared
```

The Quadra tests use 4 and 68 MiB. The SE/30 trials use 4 and 128 MiB. Optional retail checks require a separately prepared private manifest and matching inputs. Missing optional inputs produce skips. A skip carries no compatibility credit. Do not distribute local media or captures.

For paired 68030 comparisons run `python -I -B scripts/bench_rows.py` for packed rows. Add `--glyph` for text or `--bits` for unaligned transfers. Compare optimized C with the corresponding assembly on the same machine, using identical workloads. Keep application timing separate from the primitive benchmark.

## Memory and module tests

After a normal build, run the following from the repository root. The first three checks use the installed build tools and generated default images.

```powershell
python -I -B scripts/se30_layout.py --verify
python -I -B tests/layout.py
python -I -B tests/backing.py
```

The layout test checks both sides of the size limits, stale output, sparse maps and writable headroom. The backing test compares two storage models under pressure. The proposed sharing scheme saved no guaranteed peak memory, so the existing sparse disk remains in use.

For the machine tests, supply MAME and your own SE/30 firmware. Set WIN68K_QUADRA_ROMS to your Quadra firmware directory to add those runs. Use `python -I -B tests/memory_machine.py` to build a separate instrumented image. It exercises allocation failure, reuse, Solitaire and executable replacement. The shipping desktop excludes the test module.

## Win16 probes

After setup, run `Win68K.cmd test-win16-host` with Python, Open Watcom, Visual Studio C++, CMake and the Windows SDK available. Supply the four local/m7 files listed under Full regression first. The host test builds the probes required by the machine tests. For the machine tests, build the default images and supply MAME and SE/30 firmware. For example, run the following from the repository root.

```powershell
python -I -B tests/conformance/machine.py --case Q000
python -I -B tests/conformance/machine.py --case Q007
python -I -B tests/conformance/machine.py --case Q008 --case Q009
python -I -B tests/conformance/machine.py --case Q010 --case Q011 --case Q012 --case Q013
```

These runs exercise Win68K at 4 and 128 MiB. Comparing against Windows 3.1 requires separately captured matching reference data and `--reference`. Keep reference installations, executables and captures private. Q002 still has differences in the font inventory. The Q003 cancellation comparison excludes a casing difference. Alpha14 passed the target assertions for Q000 through Q013 at both sizes. Q008 keyboard hooks, the revised Q009 launch cases and Q012 invalid hook types matched the Windows reference on the tested fields. Q010 preserved contents and lock counts but reported different local heap sizes. Q011 tests launch failure and recovery. Q013 tests journal hooks. Neither has a paired Windows result here.

For additional paired measurements, use `python -I -B scripts/bench_rows.py --ddb` for bitmap conversion or `--lookup` for API lookup.

## Interpreting the results

The inventory in out/m82/wine-ledger.csv includes 1,425 numbered Wine entries across KERNEL, USER and GDI. Alpha14 recorded 570 bindings, including 532 with partial behavior evidence and 38 diagnostic entries. The remaining 855 slots are unbound. The 75 auxiliary entries are counted separately. No API is certified complete. Compare the claims with the tests run locally. A host-only ledger omits machine observations.
