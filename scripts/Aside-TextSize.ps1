# Size of Aside's native interface text (menus, toolbar). Layout and web pages are not scaled.
# Quit Aside (chrome://quit), then run in an administrator PowerShell. -Percent 100 restores normal size.
# Run again after every Aside update.
param([ValidateRange(70,130)][int]$Percent=90)
$ErrorActionPreference='Stop'
if(Get-Process -Name Aside -ErrorAction SilentlyContinue){throw 'Quit Aside first (type chrome://quit in the address bar), then retry.'}
$app='C:\Program Files\Aside\Application'
$version=Get-ChildItem $app -Directory | Where-Object Name -match '^\d+(\.\d+){3}$' | Sort-Object {[version]$_.Name} | Select-Object -Last 1
$file=Join-Path $version.FullName 'Locales\en-US.pak'
$bytes=[IO.File]::ReadAllBytes($file)
if([BitConverter]::ToUInt32($bytes,0) -ne 5){throw 'Unknown file format. No changes made.'}
function Read-Entry([int]$wanted){
    for($i=0;$i -lt [BitConverter]::ToUInt16($bytes,8);$i++){
        $o=12+6*$i
        if([BitConverter]::ToUInt16($bytes,$o) -ne $wanted){continue}
        $start=[BitConverter]::ToUInt32($bytes,$o+2); $end=[BitConverter]::ToUInt32($bytes,$o+8)
        return @{Start=$start; Text=[Text.Encoding]::UTF8.GetString($bytes,$start,$end-$start)}
    }
}
# Chromium's UI font entries: 398 = family ("default"), 399 = size in percent, 400 = minimum size.
$family=Read-Entry 398; $size=Read-Entry 399
if($family.Text -cne 'default' -or $size.Text -notmatch '^\d{3}$'){throw 'This Aside version uses different entries. No changes made.'}
$backup=$file+'.before-textsize'
if(!(Test-Path -LiteralPath $backup)){Copy-Item -LiteralPath $file $backup}
[Text.Encoding]::ASCII.GetBytes($Percent.ToString('000')).CopyTo($bytes,[int]$size.Start)
[IO.File]::WriteAllBytes($file,$bytes)
Write-Output "Interface text set to $Percent%. Reopen Aside."
