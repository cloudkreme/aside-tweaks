# Run from the extracted project's scripts folder. No administrator rights required.
[CmdletBinding()]
param([string]$ExtensionPath = (Join-Path $PSScriptRoot '..\extension'), [switch]$CheckOnly)
$ErrorActionPreference = 'Stop'
$repo = 'cloudkreme/tweaks-for-aside'
$root = (Resolve-Path -LiteralPath $ExtensionPath).ProviderPath
function Read-Version($folder) {
    $m = Get-Content -LiteralPath (Join-Path $folder 'manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($m.name -cne 'Tweaks for Aside' -or $m.manifest_version -ne 3 -or $m.version -notmatch '^\d+\.\d+\.\d+$') { throw 'Not a supported Tweaks for Aside folder.' }
    return [version]$m.version
}
$current = Read-Version $root
$headers = @{'User-Agent'='Tweaks-for-Aside-Updater'}
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
try { $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$repo/releases/latest" -Headers $headers }
catch { if ($_.Exception.Response.StatusCode -eq 404) { Write-Output 'No stable release published yet.'; return }; throw }
if ($release.tag_name -cnotmatch '^v(\d+\.\d+\.\d+)$') { throw 'Expected a stable vX.Y.Z release.' }
$next = [version]$Matches[1]
if ($next -le $current) { Write-Output "No newer release. Installed: $current"; return }
Write-Output "Available: $current to $next. https://github.com/$repo/releases/tag/v$next"
if ($CheckOnly) { return }
$asset = @($release.assets | Where-Object name -CEQ 'Tweaks-for-Aside.zip')
$url = "https://github.com/$repo/releases/download/v$next/Tweaks-for-Aside.zip"
if ($asset.Count -ne 1 -or $asset[0].browser_download_url -cne $url -or $asset[0].digest -notmatch '^sha256:[0-9a-f]{64}$' -or $asset[0].size -gt 20971520) { throw 'Expected one checksummed extension ZIP under 20 MB.' }
if ((Read-Host "Update $root to $next? Type YES to install") -cne 'YES') { return }
$names = 'config.js','deck.js','fallback.html','icon128.png','icon16.png','icon32.png','icon48.png','manifest.json','options.html','options.js','settings.jpg','worker.js'
$temp = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString())
$backup = Join-Path (Split-Path $root -Parent) ('Tweaks-backup-' + $current + '-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temp | Out-Null
try {
    $zip = Join-Path $temp 'release.zip'
    Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $zip -Headers $headers
    if (('sha256:' + (Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash) -ne $asset[0].digest) { throw 'SHA-256 mismatch.' }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [IO.Compression.ZipFile]::OpenRead($zip)
    try {
        if ($archive.Entries.Count -ne $names.Count) { throw 'Unexpected archive layout.' }
        foreach ($name in $names) {
            $entry = $archive.GetEntry($name)
            if (!$entry -or $entry.Length -gt 10485760) { throw "Missing or oversized: $name" }
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,(Join-Path $temp $name))
        }
    } finally { $archive.Dispose() }
    if ((Read-Version $temp) -ne $next) { throw 'Version mismatch.' }
    New-Item -ItemType Directory -Path $backup | Out-Null
    foreach ($name in $names) {
        $item = Get-Item -LiteralPath (Join-Path $root $name)
        if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unsafe destination: $name" }
        Copy-Item -LiteralPath $item.FullName -Destination $backup
    }
    Write-Output "Backup: $backup"
    try {
        foreach ($name in $names) { Copy-Item -LiteralPath (Join-Path $temp $name) -Destination $root -Force }
        foreach ($name in $names) {
            if ((Get-FileHash -LiteralPath (Join-Path $root $name)).Hash -ne (Get-FileHash -LiteralPath (Join-Path $temp $name)).Hash) { throw "Write failed: $name" }
        }
    } catch {
        foreach ($name in $names) { Copy-Item -LiteralPath (Join-Path $backup $name) -Destination $root -Force }
        throw
    }
    Write-Output "Installed $next. Open chrome://extensions, click Reload on Tweaks for Aside, then refresh your tabs."
} finally { Remove-Item -LiteralPath $temp -Recurse -Force }
