# Runs INSIDE the test VM (Windows Sandbox logon command, see net_vm_start.ps1).
# Starts a headless RIXE listen host from the mapped packaged build, writes the VM's
# address next to the host log, and stops the host when the PC test script asks
# (stop_host.flag). Phase 2 item 5 test tooling; nothing here is shipped with the game.
param([string]$LogName = "vm_host.log", [string]$ExtraArgs = "")

$ErrorActionPreference = "Continue"
$desktop = "C:\Users\WDAGUtilityAccount\Desktop"
$exe = Get-ChildItem $desktop -Recurse -Filter fps.exe -ErrorAction SilentlyContinue |
    Where-Object { $_.FullName -like "*\fps\Binaries\Win64\fps.exe" } | Select-Object -First 1
if (-not $exe) { exit 1 }
$root = $exe.Directory.Parent.Parent.Parent.FullName          # ...\Windows
$logs = Join-Path $root "fps\Saved\Logs"
New-Item -ItemType Directory -Force $logs | Out-Null
$trace = Join-Path $logs "vm_host_script.txt"
"start $(Get-Date -Format o) exe=$($exe.FullName)" | Out-File $trace -Encoding utf8
Remove-Item (Join-Path $logs "stop_host.flag"), (Join-Path $logs "host_exited.flag"), (Join-Path $logs "vm_ip.txt") -ErrorAction SilentlyContinue

# Unreal prerequisites (VC++ runtime) are not in a fresh sandbox.
$prereq = Join-Path $root "Engine\Extras\Redist\en-us\UEPrereqSetup_x64.exe"
if (Test-Path $prereq) {
    $p = Start-Process $prereq -ArgumentList "/quiet", "/norestart" -Wait -PassThru
    "prereq exit=$($p.ExitCode)" | Out-File $trace -Append -Encoding utf8
}

# Root certificates exported by net_vm_start.ps1 (EOS web sockets need them, see there).
$rootsSst = Join-Path $logs "vm_roots.sst"
if (Test-Path $rootsSst) {
    $n = (Import-Certificate -FilePath $rootsSst -CertStoreLocation Cert:\LocalMachine\Root | Measure-Object).Count
    "roots imported=$n" | Out-File $trace -Append -Encoding utf8
}

# Allow the game in the VM's own firewall (the sandbox is thrown away on close). A port rule alone was not
# enough on 3 Dec 2026: Windows may add a block rule for a new program that listens (unanswered firewall
# prompt), and block rules win over allow rules, so direct IP joins to the VM timed out. The disposable VM's
# firewall is switched off; the PC's own firewall is not touched.
New-NetFirewallRule -DisplayName "RIXE test UDP 7777" -Direction Inbound -Protocol UDP -LocalPort 7777 -Action Allow -Profile Any | Out-Null
try {
    Set-NetFirewallProfile -Profile Domain,Public,Private -Enabled False
    "vm firewall=off" | Out-File $trace -Append -Encoding utf8
} catch {
    "vm firewall=unchanged ($($_.Exception.Message))" | Out-File $trace -Append -Encoding utf8
}

$ip = (Get-NetIPAddress -AddressFamily IPv4 | Where-Object { $_.IPAddress -notlike "127.*" -and $_.IPAddress -notlike "169.254.*" } | Select-Object -First 1).IPAddress
"ip=$ip" | Out-File $trace -Append -Encoding utf8

$argsFile = Join-Path $logs "vm_host_args.txt"   # written by net_vm_start.ps1 -HostArgs
if (-not $ExtraArgs -and (Test-Path $argsFile)) { $ExtraArgs = (Get-Content $argsFile -Raw).Trim() }
"extra=$ExtraArgs" | Out-File $trace -Append -Encoding utf8

$gameArgs = "/Game/Variant_Shooter/Lvl_ArenaShooter?listen -nullrhi -nosound -unattended " +
          "-ExecCmds=`"rixe.net.LogStats 2`" -log=$LogName"
if ($ExtraArgs) { $gameArgs += " $ExtraArgs" }
# net_vm_start.ps1 -HostCmdLine replaces the whole game command line (e.g. the EOS P2P test, where the
# host must not listen before the EOS login: "<map> ... -ExecCmds=\"rixe.test.host 30\"").
$cmdFile = Join-Path $logs "vm_host_cmdline.txt"
if (Test-Path $cmdFile) { $gameArgs = (Get-Content $cmdFile -Raw).Trim() }
"args=$gameArgs" | Out-File $trace -Append -Encoding utf8
$hostProc = Start-Process $exe.FullName -ArgumentList $gameArgs -PassThru
$ip | Out-File (Join-Path $logs "vm_ip.txt") -Encoding ascii -NoNewline

while (-not $hostProc.HasExited) {
    if (Test-Path (Join-Path $logs "stop_host.flag")) {
        "stop requested $(Get-Date -Format o)" | Out-File $trace -Append -Encoding utf8
        Stop-Process -Id $hostProc.Id -Force
        break
    }
    Start-Sleep -Milliseconds 500
}
Start-Sleep 1
"host exited $(Get-Date -Format o)" | Out-File $trace -Append -Encoding utf8
"exited" | Out-File (Join-Path $logs "host_exited.flag") -Encoding ascii
