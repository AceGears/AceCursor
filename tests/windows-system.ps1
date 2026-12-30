# System test on real Windows: applies a 72 px cursor set, checks that another process
# sees it, kills the app without warning, and checks that the originals come back.
param([string]$Exe, [string]$Probe)
$ErrorActionPreference = 'Stop'; $env:ACECURSOR_DATA = Join-Path $env:TEMP 'acecursor-system'; $env:ACECURSOR_BENCH = '1'
Remove-Item -Recurse -Force $env:ACECURSOR_DATA -ErrorAction SilentlyContinue; New-Item -ItemType Directory $env:ACECURSOR_DATA | Out-Null
$log = Join-Path $env:TEMP 'bench.txt'; $before = (& $Probe) -join ''; "before     $before"
'{"profiles":[{"name":"General Desktop","look":{"mode":1,"cursor":"grid-runner","look":{"size":72}}}]}' | Out-File -Encoding ascii "$env:ACECURSOR_DATA\settings.json"
$p = Start-Process $Exe '--hidden' -PassThru -RedirectStandardOutput $log; Start-Sleep 7; $on = (& $Probe) -join ''; "applied    $on"; Get-Content $log | Select-Object -Last 2
if ($p.HasExited) { throw 'The app exited on its own' }
if ($on -notmatch '32512:72x72') { throw 'Another process does not see the new arrow' }
Stop-Process -Id $p.Id -Force; Start-Sleep 3; $after = (& $Probe) -join ''; "after kill $after"; if ($after -ne $before) { throw 'The original pointers did not come back after a crash' }
if (Get-Process AceCursor -ErrorAction SilentlyContinue) { throw 'The watchdog is still running' }
'{"profiles":[{"name":"General Desktop","look":{"mode":3}}]}' | Out-File -Encoding ascii "$env:ACECURSOR_DATA\settings.json"
$p = Start-Process $Exe '--hidden' -PassThru -RedirectStandardOutput $log; Start-Sleep 58; "companion at rest, sampled every 6 s on $env:NUMBER_OF_PROCESSORS processors:"; $i = 0; Get-Content $log | Where-Object { $i++ % 6 -eq 5 }
& $Exe --restore; Start-Sleep 1; if (Get-Process AceCursor -ErrorAction SilentlyContinue) { throw '--restore did not close the app' }; 'PASS'
