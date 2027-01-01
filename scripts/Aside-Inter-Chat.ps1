# Inter for Aside's chat, Settings window, new tab, side panel and mini popup.
# Quit Aside (chrome://quit), then run in an administrator PowerShell. Use -Undo to restore.
# Run again after every Aside update.
param([switch]$Undo)
$ErrorActionPreference='Stop'
if(Get-Process -Name Aside -ErrorAction SilentlyContinue){throw 'Quit Aside first (type chrome://quit in the address bar), then retry.'}
$app='C:\Program Files\Aside\Application'
$version=Get-ChildItem $app -Directory | Where-Object Name -match '^\d+(\.\d+){3}$' | Sort-Object {[version]$_.Name} | Select-Object -Last 1
$files=Get-ChildItem (Join-Path $version.FullName 'AsideAgentManager\assets') -Filter *.css
$utf8=New-Object Text.UTF8Encoding($false)
$changed=0
foreach($f in $files){
    $backup=$f.FullName+'.before-inter'
    if($Undo){
        if(Test-Path -LiteralPath $backup){Copy-Item -LiteralPath $backup $f.FullName -Force; Remove-Item -LiteralPath $backup; $changed++}
        continue
    }
    $css=[IO.File]::ReadAllText($f.FullName)
    # Drop the bundled Timeless faces, then point every remaining reference at the installed Inter.
    $new=[regex]::Replace($css,'@font-face\s*\{[^{}]*Timeless Sans[^{}]*\}','')
    $new=[regex]::Replace($new,'(["'']?)Timeless Sans( Grotesk)?\1(?=\s*[,;}!])','"Inter"')
    if($new -ceq $css){continue}
    if(!(Test-Path -LiteralPath $backup)){Copy-Item -LiteralPath $f.FullName $backup}
    [IO.File]::WriteAllText($f.FullName,$new,$utf8)
    $changed++
}
if($Undo){Write-Output "Restored $changed file(s). Reopen Aside."}
elseif($changed){Write-Output "Inter set in $changed file(s). Reopen Aside."}
else{Write-Output 'Nothing to change: already done, or this Aside version uses different files.'}
