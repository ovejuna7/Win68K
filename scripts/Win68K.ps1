param([ValidateSet('setup','doctor','test','preview','color','build-cpu','build-mac','build-win16','run-se30','build-se30','build-private','boot-se30','test-se30','boot-hd','boot-hd720','test-hd','test-m5','test-m6','test-sol-win','test-m61','boot-desktop','test-desktop','test-m7-host','test-m7-se30','test-m7','test-m8','test-m81','test-m88','test-m89','test-m9','test-win16-host','bench-m79','bench-native','test-native','all')]
      [string]$Action='doctor',[string]$Artwork,[switch]$Isolated)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$tool="$root\local\tools"
if($Isolated -and $Action -ne 'build-se30') { throw 'Isolated builds require build-se30' }
if($Artwork -and $Action -ne 'build-private') { throw 'Only build-private accepts an artwork source' }
if($Action -eq 'build-private' -or $Isolated) {
    if(!$Isolated -and !$Artwork) { throw 'build-private needs a source BIN, installed Windows directory or supported VMDK' }
    if($Artwork) { $Artwork=(Resolve-Path -LiteralPath $Artwork -ErrorAction Stop).Path }
    $prefix=if($Isolated) {'trial'} else {'private'}
    $stage=New-Item -ItemType Directory -Path "$root\out\$prefix-$([guid]::NewGuid().ToString('N'))"
    if($Isolated) { Write-Output "Trial build $stage" }
    else { Write-Output "PRIVATE - do not distribute. Output: $stage\out\se30" }
    foreach($area in @('scripts','src','tests')) {
        Copy-Item -LiteralPath "$root\$area" -Destination $stage.FullName -Recurse
    }
    New-Item -ItemType Directory -Path "$stage\local\tools" -Force | Out-Null
    Copy-Item -LiteralPath "$tool\python" -Destination "$stage\local\tools" -Recurse
    $root=$stage.FullName
}
Push-Location $root
$oldPath=$env:Path
$oldInclude=$env:INCLUDE
$oldWatcom=$env:WATCOM
try {
    New-Item -Type Directory -Force -Path local/roms,local/disks,out/logs,out/mac,out/cpu,out/win16 | Out-Null
    $gcc="$tool\gcc\m68k-elf\bin\m68k-elf"
    $mame="$tool\mame\mame.exe"
    $qemu="$env:ProgramFiles\qemu\qemu-system-m68k.exe"
    if ($env:WIN68K_QEMU) { $qemu=$env:WIN68K_QEMU }
    $py=$env:WIN68K_PYTHON
    if (!$py) {
        $py=Get-ChildItem "$env:APPDATA\uv\python\cpython-3.*\python.exe","$env:LOCALAPPDATA\Programs\Python\Python*\python.exe" -ErrorAction SilentlyContinue |
            Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
    }
    if (!$py) { $py='python.exe' }
    $vswhere=[Environment]::GetFolderPath('ProgramFilesX86')+'\Microsoft Visual Studio\Installer\vswhere.exe'
    $cmake='cmake.exe'
    $ctest='ctest.exe'
    if (Test-Path $vswhere) {
        $vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        $bin="$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
        if(Test-Path "$bin\cmake.exe") { $cmake="$bin\cmake.exe"; $ctest="$bin\ctest.exe" }
    }
    function Invoke-Checked($program,[string[]]$options) {
        & $program @options
        if($LASTEXITCODE -ne 0) { throw "$program failed ($LASTEXITCODE)" }
    }
    function Build-HostPreview {
        Invoke-Checked $cmake @('-S','.','-B','out/host','-A','x64')
        Invoke-Checked $cmake @('--build','out/host','--config','Release')
    }
    function Build-GuestMedia {
        New-Item -ItemType Directory -Force -Path out/m7 | Out-Null
        Push-Location out/m7
        try {
            foreach($base in @('read','vector','device','output','memory','string','native')) {
                $fmt=if($base -eq 'read') { @('dos') } else { @('dos','com') }
                $ext=if($base -eq 'read') { 'EXE' } else { 'COM' }
                Invoke-Checked "$tool/watcom/binnt64/wasm.exe" @('-q','-0',"../../tests/fixtures/$base.asm")
                Invoke-Checked "$tool/watcom/binnt64/wlink.exe" (@('option','quiet','option','dosseg','format')+$fmt+@('name',"$base.$ext",'file',"$base.obj"))
            }
        } finally { Pop-Location }
        Build-Win16
        Invoke-Checked $py @('-I','scripts/m7_media.py')
    }
    function Test-Desktop {
        Build-GuestMedia
        Invoke-Checked $py @('-I','-B','tests/conformance/pin.py','before')
        Build-HostPreview
        Invoke-Checked $ctest @('--test-dir','out/host','-C','Release','-V')
    }
    function Build-Target([string]$platform) {
        $isApp=$platform -eq 'mac68k'
        $options=@('-m68030','-msoft-float','-ffreestanding','-nostdlib','-Os','-Wall','-Wextra','-Werror','-Isrc/core',
          'src/core/user.c','src/core/gdi.c','src/platform/m68k/memory.c')
        if ($isApp) {
            $stem='out/mac/app'
            # Macintosh Toolbox calls may change D2. A5 points to the app's globals.
            $options+=@('-mpcrel','-ffixed-a5','-fcall-used-d2','-fno-jump-tables','-Wl,--emit-relocs','-T','src/platform/mac68k/mac.ld',
                         'src/platform/mac68k/traps.S','src/platform/mac68k/main.c')
        } elseif ($platform -eq 'se30') {
            New-Item -ItemType Directory -Force -Path out/se30 | Out-Null
            $stem='out/se30/kernel'
            Invoke-Checked $py @('-I','-B','scripts/se30_layout.py','--check')
            foreach($ld in @('src/platform/se30/kernel.ld','src/sol/module.ld')) {
                $name=Split-Path $ld -Leaf
                Invoke-Checked "$gcc-gcc.exe" @('-E','-P','-x','c','-Isrc/core',$ld,'-o',"out/se30/$name")
            }
            Build-Win16
            $artArgs=@('-I','-B','scripts/pm_resources.py')
            if($Action -eq 'build-private') { $artArgs+=@('--private-art',$Artwork) }
            Invoke-Checked $py $artArgs
            Invoke-Checked $py @('-I','-B','scripts/compact_imports.py')
            Invoke-Checked "$gcc-gcc.exe" @('-m68030','-msoft-float','-ffreestanding','-nostdlib','-ffixed-a5','-O2',
                '-Wall','-Wextra','-Werror','-Isrc/core','-T','out/se30/module.ld',
                'src/sol/game.c','src/sol/table.c','src/sol/atlas.S','src/core/gdi.c','src/platform/m68k/memory.c',
                '-o','out/se30/sol.elf')
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','out/se30/sol.elf','out/se30/SOL.68K')
            Invoke-Checked $py @('-I','-B','scripts/sol_media.py','--enabled')
            Invoke-Checked "$gcc-gcc.exe" @('-m68030','-nostdlib','-Wl,-Ttext=0','src/platform/se30/boot.S','-o','out/se30/boot.elf')
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','out/se30/boot.elf','out/se30/boot.bin')
            Invoke-Checked "$gcc-gcc.exe" @('-m68030','-DEXTERNAL_FLOPPY','-nostdlib','-Wl,-Ttext=0','src/platform/se30/boot.S','-o','out/se30/external.elf')
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','out/se30/external.elf','out/se30/external.bin')
            Invoke-Checked "$gcc-gcc.exe" @('-m68030','-nostdlib','-Wl,-Ttext=0','src/platform/se30/hdboot.S','-o','out/se30/hdboot.elf')
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','out/se30/hdboot.elf','out/se30/hdboot.bin')
            $options+=@('-O2','-ffixed-a5','-T','out/se30/kernel.ld','src/platform/se30/entry.S','src/platform/se30/main.c','src/core/display.c','src/platform/quadra700/dafb.c','src/platform/quadra700/mode.S')
            $options+=@('-Isrc/x86','-Isrc/dos','-Isrc/winfile','src/platform/se30/drive.c','src/platform/se30/rom_io.S','src/platform/se30/native.S')
            $options+=@('src/winfile/wfdir.c','src/dos/command.c','-Isrc/apps','src/apps/assets.S')
            $options+=@('-Isrc/progman','src/progman/manager.c','src/progman/paint.c','src/progman/profile.c')
            $options+=@('-Isrc/sol','-Iout/se30')
            $rowMode=switch ($env:WIN68K_ROW) {
                'scalar' {0}
                'asm' {2}
                'c' {1}
                default {if ($env:WIN68K_ROW) {throw 'WIN68K_ROW must be scalar, c or asm'}; 2}
            }
            $glyphMode=switch ($env:WIN68K_GLYPH) {
                'scalar' {0}
                'c' {1}
                'asm' {2}
                default {if ($env:WIN68K_GLYPH) {throw 'WIN68K_GLYPH must be scalar, c or asm'}; 2}
            }
            $options+="-DWIN68K_GLYPH_MODE=$glyphMode"
            if ($env:WIN68K_GLYPH_BENCH -eq '1') { $options+='-DWIN68K_GLYPH_BENCH' }
            $bitsMode=switch ($env:WIN68K_BITS) {
                'scalar' {0}
                'c' {1}
                'asm' {2}
                default {if ($env:WIN68K_BITS) {throw 'WIN68K_BITS must be scalar, c or asm'}; 2}
            }
            $rowFlag="-DWIN68K_ROW_MODE=$rowMode"
            $options+='-Wl,-Map=out/se30/kernel.map'
            if ($env:WIN68K_MEMORY_TEST -eq '1') {
                if(!$Isolated) { throw 'Memory probe requires an isolated image' }
                $options+='-DWIN68K_MEMORY_TEST'
                Invoke-Checked "$gcc-gcc.exe" @('-m68030','-msoft-float','-ffreestanding','-nostdlib','-ffixed-a5',
                    '-Os','-Wall','-Wextra','-Werror','-Isrc/core','-Isrc/sol','-c','tests/module_target.c',
                    '-o','out/se30/module-test-desk.o')
                $options+='out/se30/module-test-desk.o'
            }
            if ($env:WIN68K_ROW_BENCH -eq '1') { $options+='-DWIN68K_ROW_BENCH' }
            foreach($source in @('x86/cpu','x86/dos','x86/ne','x86/win16','x86/bios','x86/video','platform/se30/sound','platform/se30/modules','platform/se30/sol_load','x86/guest','dos/fs','winfile/main','apps/ui','apps/calculator','apps/notepad','apps/tasks')) {
                $opt=if($source -eq 'x86/cpu') { '-O3' } else { '-Os' }
                $profile=if($env:WIN68K_M7_REFERENCE -eq '1') {'-DM7_REFERENCE'} else {'-DM7_FAST'}
                if ($env:WIN68K_ROW_BENCH -eq '1' -and $source -eq 'x86/win16') { $profile='-DWIN68K_ROW_BENCH' }
                if ($env:WIN68K_GLYPH_BENCH -eq '1' -and $source -eq 'x86/win16') {
                    $profile='-DWIN68K_GLYPH_BENCH'
                    $rowFlag="-DWIN68K_GLYPH_MODE=$glyphMode"
                }
                if ($env:WIN68K_BITS_BENCH -eq '1' -and $source -eq 'x86/win16') {
                    $profile='-DWIN68K_BITS_BENCH'
                    $rowFlag='-DWIN68K_ROW_BENCH'
                }
                $unroll=[int]($env:WIN68K_ROW_UNROLL -eq '1' -and $profile -eq '-DWIN68K_ROW_BENCH')
                if ($env:WIN68K_DDB_BENCH -eq '1' -and $source -eq 'x86/win16') {
                    if ($env:WIN68K_ROW_BENCH -ne '1') {throw 'DDB benchmark needs the row harness'}
                    $profile='-DWIN68K_ROW_BENCH'
                    $rowFlag="-DWIN68K_DDB_MODE=$rowMode"
                    $options+='-DWIN68K_DDB_BENCH'
                }
                if ($env:WIN68K_LOOKUP_BENCH -eq '1' -and $source -in @('x86/ne','x86/win16')) {
                    if ($env:WIN68K_ROW_BENCH -ne '1') {throw 'Lookup benchmark needs the row harness'}
                    $profile='-DWIN68K_LOOKUP_BENCH'
                    $rowFlag="-DWIN68K_LOOKUP_MODE=$rowMode"
                }
                $obj='out/se30/'+$source.Split('/')[-1]+'-desk.o'
                Invoke-Checked "$gcc-gcc.exe" @('-m68030','-msoft-float','-ffreestanding','-nostdlib','-ffixed-a5',$opt,$profile,$rowFlag,"-DWIN68K_DDB_BENCH_ENABLED=$([int]($env:WIN68K_DDB_BENCH -eq '1'))","-DWIN68K_ROW_UNROLL=$unroll","-DWIN68K_BITS_MODE=$bitsMode",
                    '-Wall','-Wextra','-Werror','-Isrc/core','-Isrc/x86','-Isrc/dos','-Isrc/winfile','-Isrc/progman','-Isrc/apps','-Isrc/sol',
                    '-Iout/se30','-c',"src/$source.c",'-o',$obj)
                $options+=$obj
            }
            $options+='-lgcc'
        } else {
            $stem='out/cpu/probe'
            $options+=@('-T','src/platform/virt/virt.ld','src/platform/virt/entry.S','src/platform/virt/smoke.c')
        }
        Invoke-Checked "$gcc-gcc.exe" ($options+@('-o',"$stem.elf"))
        Invoke-Checked "$gcc-size.exe" @("$stem.elf")
        Invoke-Checked "$gcc-objdump.exe" @('-dr',"$stem.elf") | Set-Content "$stem.asm" -Encoding ASCII
        if ($isApp) {
            $relocs=Invoke-Checked "$gcc-objdump.exe" @('-r',"$stem.elf")
            if ($relocs -match 'R_68K_(?!PC(16|32)\s)') { throw 'Mac segment needs runtime relocation' }
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary',"$stem.elf",'out/mac/segment.raw')
            Invoke-Checked $py @('-I','scripts/package_mac.py')
        } elseif ($platform -eq 'se30') {
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','-R','.desk',"$stem.elf","$stem.bin")
            Invoke-Checked "$gcc-objcopy.exe" @('-O','binary','-j','.desk',"$stem.elf",'out/se30/desktop.bin')
            Invoke-Checked $py @('-I','-B','scripts/compact_imports.py','--verify','out/se30','--nm',"$gcc-nm.exe")
            Invoke-Checked $py @('-I','scripts/se30_image.py')
            Invoke-Checked $py @('-I','-B','scripts/m4_media.py')
            Invoke-Checked $py @('-I','-B','scripts/se30_layout.py','--verify')
        } else {
            Invoke-Checked $py @('-I','scripts/check_cpu.py',$qemu)
        }
    }
    function Test-Native {
        Require-GuestPrograms
        Build-GuestMedia
        Invoke-Checked $py @('-I','-B','scripts/compact_imports.py','--native')
        Invoke-Checked "$gcc-gcc.exe" @('-m68030','-msoft-float','-ffreestanding','-nostdlib','-ffixed-a5','-O3','-DM7_FAST','-Iout/cpu',
            '-Wall','-Wextra','-Werror','-Isrc/core','-Isrc/x86','-Isrc/dos','-T','src/platform/virt/virt.ld',
            'src/platform/virt/entry.S','src/platform/se30/native.S','src/platform/m68k/memory.c','src/dos/fs.c',
            'src/x86/cpu.c','src/x86/dos.c','src/x86/ne.c','src/x86/win16.c','src/x86/bios.c','src/core/gdi.c','tests/native.c','-lgcc','-o','out/cpu/native.elf')
        Invoke-Checked $py @('-I','scripts/check_cpu.py',$qemu,'--native')
    }
    function Build-Win16 {
        $env:WATCOM="$tool\watcom"
        $env:INCLUDE="$env:WATCOM\h;$env:WATCOM\h\win"
        $env:Path="$env:WATCOM\binnt64;$env:WATCOM\binnt;$oldPath"
        Push-Location out/win16
        try {
            Invoke-Checked 'wcl.exe' @('-q','-bt=windows','-l=windows','-ml','-2','..\..\tests\fixtures\click.c')
            Invoke-Checked 'wdump.exe' @('-e','click.exe') | Set-Content click.txt -Encoding ASCII
        } finally { Pop-Location }
        Invoke-Checked $py @('-I','scripts/check_ne.py','out/win16/click.exe')
    }
    function Test-Win16Services {
        Invoke-Checked $py @('-I','-B','tests/conformance/run.py')
        $env:WATCOM="$tool\watcom"
        $env:INCLUDE="$env:WATCOM\h;$env:WATCOM\h\win"
        $env:Path="$env:WATCOM\binnt64;$env:WATCOM\binnt;$oldPath"
        New-Item -ItemType Directory -Force -Path out/m82 | Out-Null
        Push-Location out/m82
        try {
            Invoke-Checked 'wasm.exe' @('-q','../../tests/fixtures/math.asm')
            Invoke-Checked 'wlink.exe' @('option','quiet','format','windows','dll','name','math.dll','file','math.obj','export','TWICE.7','resident')
            Invoke-Checked 'wcl.exe' @('-q','-bt=windows','-l=windows','-ml','-2','../../tests/fixtures/lab.c')
        } finally { Pop-Location }
        Invoke-Checked $py @('-I','-B','scripts/m7_media.py','--win16-trials')
        Invoke-Checked '.\out\host\Release\trials.exe' @('out/m82/M7.dsk') | Set-Content out/m82/services.log -Encoding ASCII
        Invoke-Checked '.\out\host\Release\trials.exe' @('out/m82/M7.dsk','glass.exe','trial.exe','pipe.exe','nov.exe','par.exe','net.exe','dde.exe','heaps.exe','sample.exe')
        Invoke-Checked $py @('-I','-B','scripts/win16_ledger.py','out/m82/services.log')
    }
    function Read-ImageDigest([string]$file) {
        $stream=[IO.File]::OpenRead((Resolve-Path -LiteralPath $file).Path)
        $hash=[Security.Cryptography.SHA256]::Create()
        try { return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','') }
        finally { $stream.Dispose(); $hash.Dispose() }
    }
    function Start-HardDisk([string]$mode) {
        $session=New-Item -Type Directory -Path ("out/hd-"+[guid]::NewGuid().ToString('N'))
        Write-Output "SE/30 SCSI session $session"
        $options=@('macse30','-noreadconfig','-skip_gameinfo','-ramsize','8M','-rompath',"$root\local\roms",'-mouse')
        $winning=$mode -eq 'test-sol-win'
        $testing=$mode -eq 'test-hd' -or $winning
        if($testing) {
            $disk="$session\Win68K.hd"
            $phases=@('1440','720','reboot')
            # Allow for longer ADB pointer travel at the 40% default.
            $seconds='320'
            if($winning) {
                $phases=@('win')
                $seconds='1400'
                Copy-Item -LiteralPath tests/sol_win.lua -Destination $session.FullName
            }
            $options+=@('-video','none','-sound','none','-numprocessors','2','-nothrottle','-seconds_to_run',$seconds,
                '-autoboot_delay','1','-autoboot_script',"$root\tests\m4.lua",'-snapview','native')
        } else {
            # Identical builds reuse the same writable disk. Never patch another build's media.
            $id=(Read-ImageDigest out/se30/kernel.bin).Substring(0,12)
            $id+='-'+(Read-ImageDigest out/se30/pm.bin).Substring(0,8)
            $id+='-'+(Read-ImageDigest out/se30/desktop.bin).Substring(0,8)
            $disk="$root\local\disks\Win68K-M61-$id.hd"
            $phases=if($mode -eq 'boot-hd720') { @('720') } else { @('1440') }
            $options+='-window'
        }
        if(!(Test-Path -LiteralPath $disk)) { [IO.File]::Copy("$root\out\se30\Win68K.hd",$disk) }
        Write-Output "Writable disk $disk"
        Push-Location $session.FullName
        try {
            foreach($phase in $phases) {
                $media=@('-hard',$disk)
                if($phase -ne 'reboot' -and !$winning) {
                    $name="DOS$phase.dsk"
                    Copy-Item -LiteralPath "$root\out\se30\$name" -Destination $name
                    (Get-Item -LiteralPath $name).IsReadOnly=$true
                    $media+=@('-flop1',$name)
                }
                if($testing) { Set-Content phase.txt -Encoding ASCII -Value $phase }
                Invoke-Checked $mame ($options+$media)
                if($testing -and !(Test-Path "$phase.ok")) { throw "MAME failure in phase $phase. See $session\snap" }
            }
            if($winning) {
                foreach($name in @('cascade','won')) {
                    Copy-Item -LiteralPath "snap\$name.png" -Destination "$root\out\se30\M6-$name.png"
                }
            } elseif($testing) {
                Invoke-Checked $py @('-I',"$root\scripts\check_m4.py",$session.FullName)
                foreach($name in @('files','notes','sample','mac','dos','dos720','reboot')) {
                    Copy-Item -LiteralPath "snap\$name.png" -Destination "$root\out\se30\M4-$name.png"
                }
                foreach($name in @('progman','filemenu','new','properties','tools','groups','mousecontrol','startup')) {
                    Copy-Item -LiteralPath "snap\$name.png" -Destination "$root\out\se30\M5-$name.png"
                }
                foreach($name in @('games','solitaire','backs','options','drag','played')) {
                    Copy-Item -LiteralPath "snap\$name.png" -Destination "$root\out\se30\M6-$name.png"
                }
                Write-Output "PASS M6 Solitaire"
                if(Test-Path snap/hercules.png) {
                    Copy-Item -LiteralPath snap/hercules.png -Destination "$root\out\se30\M5-hercules.png"
                }
                Write-Output "PASS M5 and M4, verified FAT12 exchange image at $session\Exchange.dsk"
            }
        } finally { Pop-Location }
    }
    function Start-DesktopDisk([string]$phase) {
        $session=New-Item -Type Directory -Path ("out/apps-"+[guid]::NewGuid().ToString('N'))
        $options=@('macse30','-noreadconfig','-skip_gameinfo','-ramsize','4M','-rompath',"$root\local\roms",'-mouse')
        $testing=$phase -ne 'boot'
        if($testing) {
            $options+=@('-video','none','-sound','none','-numprocessors','2','-nothrottle','-seconds_to_run','320',
                '-autoboot_delay','1','-autoboot_script',"$root\tests\m4.lua",'-snapview','native')
        } else { $options+='-window' }
        Write-Output "Desktop $phase session $session"
        Push-Location $session.FullName
        try {
            if($phase -eq 'apps') {
                Copy-Item "$root\out\se30\Win68K.hd" Win68K.hd
                $options+=@('-hard','Win68K.hd')
                $passes=@('apps','saved')
            } else {
                $file='Win68K-Desktop.dsk'
                $slot='-flop1'
                if($phase -eq 'external') { $file='Win68K-External.dsk'; $slot='-flop2' }
                Copy-Item "$root\out\se30\$file" $file
                (Get-Item $file).IsReadOnly=$true
                $options+=@($slot,$file)
                $passes=@('floppy')
            }
            foreach($pass in $passes) {
                if($testing) { Set-Content phase.txt -Encoding ASCII -Value $pass }
                Invoke-Checked $mame $options
                if($testing -and !(Test-Path "$pass.ok")) { throw "Desktop failure in $pass. See $session\snap" }
            }
            if($phase -eq 'apps') {
                Invoke-Checked $py @('-I',"$root\scripts\check_apps.py",$session.FullName)
                foreach($name in @('browser','viewmenu','properties61','accessories','calculator','scientific','notepad','find','saveas')) {
                    Copy-Item "snap\$name.png" "$root\out\se30\M61-$name.png"
                }
            } elseif($testing) {
                if((Read-ImageDigest $file) -ne (Read-ImageDigest "$root\out\se30\$file")) { throw 'Boot floppy changed' }
                foreach($name in @('drives','prompt','groupmenu')) {
                    Copy-Item "snap\$name.png" "$root\out\se30\M61-$phase-$name.png"
                }
                Copy-Item snap/floppysol.png "$root\out\se30\M61-$phase-solitaire.png"
                Copy-Item snap/browser.png "$root\out\se30\M61-$phase-files.png"
                Write-Output "PASS $file unchanged after boot and application tests, no SCSI disk attached"
            }
        } finally { Pop-Location }
    }
    function Require-GuestPrograms {
        foreach($file in @('CGTRIS.EXE','LICENSE','HELLO.COM','LICENSE.md')) {
            if(!(Test-Path "local/m7/$file" -PathType Leaf)) { throw "Missing local/m7/$file. See docs/M7.md." }
        }
    }
    function Test-Guest {
        Require-GuestPrograms
        Build-GuestMedia
        Build-Target se30
        foreach($config in @('4M:1','4M:2','128M:1')) {
            $ram,$port=$config.Split(':')
            $dir=New-Item -Type Directory -Path ("out/m7/run-"+[guid]::NewGuid().ToString('N'))
            $boot=if($port -eq '1') {'Win68K-Desktop.dsk'} else {'Win68K-External.dsk'}
            Write-Output "M7 SE/30 $ram port $port in $dir"
            Copy-Item "out/se30/$boot","out/m7/M7.dsk","tests/m7.lua","tests/m81.lua" $dir.FullName
            Push-Location $dir.FullName
            try {
                foreach($file in @($boot,'M7.dsk')) { (Get-Item $file).IsReadOnly=$true }
                Set-Content phase.txt -Encoding ASCII -Value 'm81full'
                Invoke-Checked $mame @('macse30','-noreadconfig','-skip_gameinfo','-ramsize',$ram,'-rompath',"$root\local\roms",'-mouse',
                    '-video','none','-sound','none','-numprocessors','2','-wavwrite','se30.wav','-nothrottle','-seconds_to_run','420','-autoboot_delay','1',
                    '-autoboot_script',"$root\tests\m4.lua",'-snapview','native',"-flop$port",$boot)
                if(!(Test-Path 'm7.ok')) { throw "M7 assertions failed in $dir" }
                Invoke-Checked $py @('-I',"$root/scripts/check_m7.py")
                foreach($file in @($boot,'M7.dsk')) {
                    $src=if($file -eq $boot) {"$root/out/se30/$file"} else {"$root/out/m7/$file"}
                    $hash=Read-ImageDigest $file
                    if($hash -ne (Read-ImageDigest $src)) { throw "$file changed" }
                    Write-Output "$hash $file"
                }
            } finally { Pop-Location }
        }
    }
    function Start-SE30([string]$mode) {
        $source="$root\local\disks\System7.chd"
        & $mame -noreadconfig -rompath "$root\local\roms" -verifyroms macse30
        if($LASTEXITCODE) { throw 'SE/30 ROM verification failed. Run Win68K.cmd doctor for required files and see README.md.' }
        $session=New-Item -Type Directory -Path ("out/boot-"+[guid]::NewGuid().ToString('N'))
        $display=@('-window')
        if ($mode -ne 'hosted') {
            Copy-Item -LiteralPath out/se30/Win68K-SE30.dsk -Destination "$session\Win68K-SE30.dsk"
            (Get-Item "$session\Win68K-SE30.dsk").IsReadOnly=$true
            $media=@('-mouse','-flop1','Win68K-SE30.dsk')
            if ($mode -eq 'test') {
                $display=@('-video','none','-sound','none','-numprocessors','2','-nothrottle','-seconds_to_run','75',
                    '-autoboot_delay','1','-autoboot_script',"$root\tests\se30.lua",'-snapview','native')
            }
        } elseif (Test-Path -LiteralPath $source -PathType Leaf) {
            Copy-Item -LiteralPath $source -Destination "$session\System7.chd"
            (Get-Item "$session\System7.chd").IsReadOnly=$false
            Copy-Item -LiteralPath out/mac/Win68K.dsk -Destination "$session\Win68K.dsk"
            $media=@('-hard','System7.chd','-flop1','Win68K.dsk')
        } elseif (Test-Path local/disks/System71.dsk -PathType Leaf) {
            Invoke-Checked $py @('-I','scripts/boot_floppy.py',"$session\Startup.dsk")
            (Get-Item "$session\Startup.dsk").IsReadOnly=$true
            $media=@('-flop1','Startup.dsk')
        } else {
            throw 'Missing local/disks/System71.dsk or local/disks/System7.chd'
        }
        Push-Location $session.FullName
        try {
            Write-Output "SE/30 session $session"
            Invoke-Checked $mame (@('macse30','-noreadconfig','-skip_gameinfo','-ramsize','8M','-rompath',"$root\local\roms")+$display+$media)
            if ($mode -eq 'test') {
                if (!(Test-Path counter.raw -PathType Leaf)) { throw 'Standalone boot or input test failed. Check the MAME log above.' }
                $frame=[IO.File]::ReadAllBytes("$session\counter.raw")
                $expected=[IO.File]::ReadAllBytes("$root\out\host\counter.raw")
                if ($frame.Length -ne 21888 -or ![Linq.Enumerable]::SequenceEqual($frame,$expected)) {
                    throw 'SE/30 framebuffer mismatch'
                }
                Copy-Item -LiteralPath snap/counter.png -Destination "$root\out\se30\Win68K-SE30.png"
                Copy-Item -LiteralPath snap/mouse.png -Destination "$root\out\se30\Win68K-Mouse.png"
                Copy-Item -LiteralPath snap/drag.png -Destination "$root\out\se30\Win68K-Drag.png"
                Write-Output 'PASS standalone SE/30 floppy, counter 3, all 21888 video bytes match the host replay'
            }
        } finally { Pop-Location }
    }
    function Show-Configuration {
        foreach ($app in @($cmake,$py,"$gcc-gcc.exe",$qemu,$mame,"$tool\watcom\binnt64\wcl.exe")) {
            if (!(Get-Command $app -ErrorAction SilentlyContinue)) { Write-Output "MISSING $app"; continue }
            $flag=if($app -eq $mame){'-version'}else{'--version'}
            if($app -like '*\wcl.exe') { Write-Output "Found Win16 compiler $app" }
            else { @(& $app $flag)[0] }
        }
        if(Test-Path $mame) {
            & $mame -listfull macse30 maciifx macqd800
            & $mame macse30 -listmedia | Set-Content out/logs/media.txt
            & $mame macse30 -listslots | Set-Content out/logs/slots.txt
            & $mame -listroms macse30 | Tee-Object out/logs/roms.txt
            & $mame -rompath local/roms -verifyroms macse30
            if ($LASTEXITCODE) { Write-Output 'SKIP guest boot - missing or invalid ROMs in local/roms' }
        }
        Write-Output 'Standalone boot-se30 builds its own floppy without System 7.'
        if (Test-Path local/reference/msdos-4.0/src/BOOT/MSBOOT.ASM) {
            Invoke-Checked $py @('-I','scripts/import_dos.py','--verify')
        }
        if (Test-Path local/disks/System7.chd -PathType Leaf) { Write-Output 'Boot media: System7.chd' }
        elseif (Test-Path local/disks/System71.dsk -PathType Leaf) { Write-Output 'Boot media: System71.dsk (private startup copy)' }
        else { Write-Output 'Hosted run-se30 only: missing local/disks/System71.dsk or local/disks/System7.chd' }
    }
    switch($Action) {
        'setup' { & "$PSScriptRoot\setup.ps1" }
        'doctor' { Show-Configuration }
        'test-m7-host' { Require-GuestPrograms; Test-Desktop }
        'test-m7-se30' { Test-Guest }
        'test-native' { Test-Native }
        'bench-native' {
            Require-GuestPrograms
            Build-GuestMedia
            Build-Target se30
            Invoke-Checked $py @('-I','scripts/m79_bench.py','--alpha5','--compare','4','128')
        }
        'bench-m79' {
            Require-GuestPrograms
            Build-GuestMedia
            Build-Target se30
            Invoke-Checked $py @('-I','scripts/m79_bench.py','--compare','4','5','8','128')
        }
        'test-win16-host' { Require-GuestPrograms; Test-Desktop; Test-Win16Services }
        { $_ -in @('test-m7','test-m8','test-m81','test-m88','test-m89','test-m9') } {
            Require-GuestPrograms
            Test-Desktop
            Test-Native
            Invoke-Checked $py @('-I','-B','scripts/check_win16_exports.py')
            Test-Guest
            if($Action -in @('test-m88','test-m89','test-m9')) {
                Test-Win16Services
                Invoke-Checked $py @('-I','-B','scripts/test_win16.py','--all')
                Invoke-Checked $py @('-I','-B','scripts/win16_ledger.py','out/m82/services.log','--gates','out/m82/gates.txt')
            }
            Start-DesktopDisk 'apps'
            Start-DesktopDisk 'internal'
            Start-DesktopDisk 'external'
            Start-HardDisk 'test-hd'
            if($Action -in @('test-m89','test-m9')) {
                Invoke-Checked $py @('-I','-B','tests/ledger.py')
                Invoke-Checked $py @('-I','-B','tests/independence.py')
                Invoke-Checked $py @('-I','-B','tests/layout.py')
                Start-HardDisk 'test-sol-win'
            }
            if($Action -eq 'test-m9') {
                # All shared SE/30 tests have run, including the M6.1 sessions.
                $roms=$env:WIN68K_QUADRA_ROMS
                if(!$roms -and ((Test-Path 'local/roms/macqd700') -or (Test-Path 'local/roms/macqd700.zip'))) {
                    $roms='local/roms'
                }
                if($roms) {
                    Invoke-Checked $py @('-I','-B','scripts/test_retail.py','--shared','--quadra-roms',$roms)
                } else { Write-Output 'SKIP Quadra 700. No local ROM set.' }
                Invoke-Checked $py @('-I','-B','scripts/test_retail.py')
                if($roms -and (Test-Path 'local/retail31/manifest.csv')) {
                    Invoke-Checked $py @('-I','-B','scripts/test_retail.py','--quadra-roms',$roms)
                }
            }
        }
        'test' { Test-Desktop }
        'build-cpu' { Test-Desktop; Build-Target virt }
        'build-mac' { Build-Target mac68k }
        'build-win16' { Build-Win16 }
        'run-se30' { Build-Target mac68k; Start-SE30 hosted }
        'build-se30' { Build-Target se30 }
        'build-private' { Build-Target se30 }
        'boot-se30' { Build-Target se30; Start-SE30 standalone }
        'test-se30' { Test-Desktop; Build-Target se30; Start-SE30 test }
        'boot-hd' { Build-Target se30; Start-HardDisk $Action }
        'boot-hd720' { Build-Target se30; Start-HardDisk $Action }
        'test-hd' { Build-Target se30; Start-HardDisk $Action }
        'test-m5' { Build-Target se30; Start-HardDisk 'test-hd' }
        'test-sol-win' {
            Build-Target se30
            Start-HardDisk $Action
        }
        'boot-desktop' { Build-Target se30; Start-DesktopDisk 'boot' }
        'test-desktop' {
            Build-Target se30
            Start-DesktopDisk 'internal'
            Start-DesktopDisk 'external'
        }
        'test-m61' {
            Test-Desktop
            Build-Target se30
            Start-DesktopDisk 'apps'
            Start-DesktopDisk 'internal'
            Start-DesktopDisk 'external'
            Start-HardDisk 'test-hd'
        }
        'test-m6' {
            Test-Desktop
            Build-Target se30
            Start-HardDisk 'test-hd'
        }
        'all' { Test-Desktop; Build-Target virt; Build-Target mac68k; Build-Target se30; Build-Win16 }
        default {
            Build-HostPreview
            Start-Process -FilePath "$root\out\host\Release\Win68K.exe" -ArgumentList $Action
        }
    }
} finally {
    $env:Path=$oldPath
    $env:INCLUDE=$oldInclude
    $env:WATCOM=$oldWatcom
    Pop-Location
}
