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
& $Exe --restore; Start-Sleep 1; if (Get-Process AceCursor -ErrorAction SilentlyContinue) { throw '--restore did not close the app' }
# A picture of the desktop with the window and the companion, for people reading the log.
$p = Start-Process $Exe -PassThru -RedirectStandardOutput $log; Start-Sleep 6; Add-Type -AssemblyName System.Windows.Forms, System.Drawing; $b = [System.Windows.Forms.SystemInformation]::VirtualScreen
$bm = New-Object System.Drawing.Bitmap $b.Width, $b.Height; $g = [System.Drawing.Graphics]::FromImage($bm)
try { $g.CopyFromScreen($b.X, $b.Y, 0, 0, $bm.Size); $m = New-Object IO.MemoryStream; $e = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object MimeType -eq 'image/jpeg'; $q = New-Object System.Drawing.Imaging.EncoderParameters 1; $q.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter ([System.Drawing.Imaging.Encoder]::Quality, 60L); $bm.Save($m, $e, $q); 'SHOT-BEGIN'; [Convert]::ToBase64String($m.ToArray()) -split '(.{200})' | Where-Object { $_ }; 'SHOT-END' } catch { "No screenshot: $_" }
"window open:"; Get-Content $log | Select-Object -Last 2; & $Exe --restore; 'PASS'
