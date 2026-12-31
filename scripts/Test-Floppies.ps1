param([Parameter(Mandatory=$true)][string]$Mame, [Parameter(Mandatory=$true)][string]$Roms)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$exe=(Resolve-Path -LiteralPath $Mame).Path
$romPath=(Resolve-Path -LiteralPath $Roms).Path
foreach ($target in 'Desktop','External') {
    $slot=if ($target -eq 'Desktop') {'-flop1'} else {'-flop2'}
    $file="Win68K-$target.dsk"
    $session=New-Item -ItemType Directory -Path "$root\out\test-$([guid]::NewGuid().ToString('N'))"
    Copy-Item -LiteralPath "$root\out\se30\$file" -Destination $session.FullName
    Push-Location $session.FullName
    try {
        (Get-Item -LiteralPath $file).IsReadOnly=$true
        Set-Content phase.txt -Encoding ASCII -Value floppy
        & $exe macse30 -noreadconfig -skip_gameinfo -ramsize 4M -rompath $romPath -mouse -video none -sound none -nothrottle -seconds_to_run 320 -autoboot_delay 1 -autoboot_script "$root\tests\m4.lua" -snapview native $slot $file
        if ($LASTEXITCODE -or !(Test-Path floppy.ok)) {throw "$file failed. Inspect $session\snap"}
        $before=[IO.File]::ReadAllBytes("$root\out\se30\$file")
        $after=[IO.File]::ReadAllBytes("$($session.FullName)\$file")
        if (![Linq.Enumerable]::SequenceEqual($before,$after)) { throw "$file changed during test" }
        Write-Host "PASS $file"
    } finally {Pop-Location}
}
