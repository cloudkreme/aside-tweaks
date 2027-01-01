# Aside 2.0.2653.51, English (US). Close Aside first. Run in an administrator PowerShell.
param([switch]$Undo)
$ErrorActionPreference='Stop'
$file='C:\Program Files\Aside\Application\2.0.2653.51\Locales\en-US.pak'
$backup=$file+'.before-inter'
if(Get-Process -Name Aside -ErrorAction SilentlyContinue){throw 'Fully exit Aside, including its tray icon, then retry.'}
$original='6DAAC934E56219F0FBA7304380988E69FC19AE625260A05A3494A49A26B9F2F3'
function HashBytes([byte[]]$data){$sha=[Security.Cryptography.SHA256]::Create();try{return [BitConverter]::ToString($sha.ComputeHash($data)).Replace('-','')}finally{$sha.Dispose()}}
$bytes=[IO.File]::ReadAllBytes($file)
$current=HashBytes $bytes
if($Undo -and $current -eq $original){Write-Output 'Already original.';return}
if($Undo){$bytes=[IO.File]::ReadAllBytes($backup)}
if((HashBytes $bytes) -ne $original){throw 'Unexpected file version or already patched. No changes made.'}
$enc=[Text.Encoding]::ASCII
if($enc.GetString($bytes,94142,30) -cne "'Segoe UI', Tahoma, sans-serif"){throw 'Font entry mismatch.'}
$enc.GetBytes("'Inter', Tahoma, sans-serif".PadRight(30)).CopyTo($bytes,94142)
$patched=HashBytes $bytes
if($Undo){
 if($current -ne $patched){throw 'Not the expected patched file. Stopping.'}
 [IO.File]::Copy($backup,$file,$true)
 if((Get-FileHash -LiteralPath $file).Hash -ne $original){throw 'Restore failed verification.'}
 Remove-Item -LiteralPath $backup; Write-Output 'Original restored.';return
}
if(Test-Path -LiteralPath $backup){throw 'Backup already exists. Stopping.'}
$tmp=$file+'.'+[guid]::NewGuid()
try{
 [IO.File]::WriteAllBytes($tmp,$bytes)
 if((Get-FileHash -LiteralPath $tmp).Hash -ne $patched -or (Get-FileHash -LiteralPath $file).Hash -ne $original){throw 'File changed. Stopping.'}
 [IO.File]::Copy($file,$backup,$false)
 if((Get-FileHash -LiteralPath $backup).Hash -ne $original){throw 'Backup mismatch.'}
 try{[IO.File]::Copy($tmp,$file,$true)}catch{if((Get-FileHash -LiteralPath $file).Hash -ne $original){[IO.File]::Copy($backup,$file,$true)};throw}
 if((Get-FileHash -LiteralPath $file).Hash -ne $patched -or (Get-FileHash -LiteralPath $backup).Hash -ne $original){throw 'Verification failed.'}
 Write-Output 'Inter font entry installed. Reopen Aside to check Settings.'
}finally{if(Test-Path -LiteralPath $tmp){Remove-Item -LiteralPath $tmp}}

