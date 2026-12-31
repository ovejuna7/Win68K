# Compatibility with the original build shortcut. No automatic media lookup.
param([string]$Image, [switch]$Offline)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
if (!$Offline -and (!(Test-Path "$root\local\tools\gcc\m68k-elf\bin\m68k-elf-gcc.exe") -or
    !(Test-Path "$root\local\tools\watcom\binnt64\wcl.exe") -or
    !(Test-Path "$root\local\tools\python\machfs\main.py"))) {
    & "$PSScriptRoot\Win68K.ps1" setup
}
if ($Image) {
    & "$PSScriptRoot\Win68K.ps1" build-private -Artwork $Image
} else {
    & "$PSScriptRoot\Win68K.ps1" build-se30
    Write-Output "Original Win68K artwork. Images in $root\out\se30"
}
