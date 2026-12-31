# Invoked from Win68K.ps1 in the project root. Never use the reference tree.
function Get-ToolDigest([string]$filePath) {
    $stream=[IO.File]::OpenRead((Resolve-Path -LiteralPath $filePath).Path)
    $hash=[Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','') }
    finally { $stream.Dispose(); $hash.Dispose() }
}
$zip = "$env:ProgramFiles\7-Zip\7z.exe"
if (!(Test-Path $zip)) { throw "7-Zip required at $zip" }
New-Item -ItemType Directory -Path local/cache -Force | Out-Null
foreach ($item in (Get-Content -Raw scripts/tools.lock.json | ConvertFrom-Json)) {
    $path = $item.dest
    if (!$item.archive -and (Test-Path $path) -and (Get-ToolDigest $path) -eq $item.sha256) { continue }
    $file = Split-Path $item.url -Leaf
    $cache = "local/cache/$($item.sha256)"
    if ($item.archive -and (Test-Path "$HOME/Downloads/$file")) {
        $cache = "$HOME/Downloads/$file"
    } elseif (!(Test-Path $cache)) {
        Invoke-WebRequest -Uri $item.url -UseBasicParsing -OutFile "$cache.partial"
        Move-Item -LiteralPath "$cache.partial" -Destination $cache
    }
    if ((Get-ToolDigest $cache) -ne $item.sha256) { throw "Unexpected SHA256 for $cache" }
    if (!$item.archive) {
        New-Item -ItemType Directory -Force -Path (Split-Path $path) | Out-Null
        Copy-Item -LiteralPath $cache -Destination $path
    } else {
        $opts = @('x',$cache,"-o$path",'-aoa','-bso0')
        if ($path -eq 'local/tools/gcc') {
            # Replace two Unix symlinks with copies for standard Windows accounts.
            $opts += @('-x!m68k-elf\bin\m68k-elf-cc.exe','-x!m68k-elf\lib\bfd-plugins\liblto_plugin.dll')
        }
        & $zip @opts
        if ($LASTEXITCODE) { throw "Extraction failed for $path" }
        if ($path -eq 'local/tools/gcc') {
            Copy-Item "$path/m68k-elf/bin/m68k-elf-gcc.exe" "$path/m68k-elf/bin/m68k-elf-cc.exe" -Force
            Copy-Item "$path/m68k-elf/libexec/gcc/m68k-elf/14.2.0/liblto_plugin.dll" "$path/m68k-elf/lib/bfd-plugins/liblto_plugin.dll" -Force
        }
    }
    Write-Host "Verified and installed $path"
}
