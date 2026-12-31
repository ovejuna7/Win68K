param([switch]$SelfTest, [switch]$WriteA, [switch]$VerifyA)
$ErrorActionPreference='Stop'
try {
    if (($SelfTest -and ($WriteA -or $VerifyA)) -or ($WriteA -and $VerifyA)) {
        throw 'Choose a single mode.'
    }
    $root=Split-Path -Parent $PSScriptRoot
    Add-Type -Path (Join-Path $PSScriptRoot 'SE30Floppy.cs')
    $image=[IO.File]::ReadAllBytes((Join-Path $root 'out\se30\Win68K-Desktop.dsk'))
    [SE30Floppy]::ValidateImage($image)
    Write-Host 'Checked Win68K-Desktop.dsk kernel and RAM disk.'
    if ($SelfTest) {
        [SE30Floppy]::SelfTest($image)
        Write-Host 'PASS temporary file write and verification. A: was not opened.'
    } elseif ($WriteA -or $VerifyA) {
        $launcher=if ($VerifyA) { 'Verify-SE30-Floppy.cmd' } else { 'Write-SE30-Floppy.cmd' }
        $principal=[Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())
        if (!$principal.IsInRole([Security.Principal.WindowsBuiltinRole]::Administrator)) {
            throw "Right-click $launcher and choose Run as administrator."
        }
        Write-Host 'Decline any Windows format prompt. Leave the disk in place until verification finishes.'
        if ($VerifyA) {
            Write-Host 'READ ONLY - comparing the floppy in A: with Win68K-Desktop.dsk.'
            [SE30Floppy]::VerifyA($image)
        } else {
            Write-Host 'This will ERASE the 1.44 MB floppy in A: and write the SE/30 internal boot disk.'
            if ((Read-Host 'Type YES to write, or press Enter to cancel') -cne 'YES') {
                Write-Host 'Cancelled. No write attempted.'
                exit 1
            }
            [SE30Floppy]::WriteA($image)
        }
        Write-Host 'VERIFIED - all 2,880 sectors on A: match Win68K-Desktop.dsk.' -ForegroundColor Green
        Write-Host 'Eject the floppy, write-protect it and insert it in the SE/30 before power-on.'
        Write-Host 'Decline any Windows format or Macintosh initialization prompt.'
    } else {
        Write-Host 'Image check only. A: was not opened.'
    }
} catch {
    Write-Host ('FAILED - ' + $_.Exception.GetBaseException().Message) -ForegroundColor Red
    if ($WriteA) {
        Write-Host 'If writing completed, eject and reinsert the disk and run Verify-SE30-Floppy.cmd before rewriting.'
    } elseif ($VerifyA) {
        Write-Host 'No data was written. Use only a disk that passes the full comparison.'
    }
    exit 1
}
