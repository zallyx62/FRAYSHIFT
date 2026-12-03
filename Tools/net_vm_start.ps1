# Starts a Windows Sandbox VM (Hyper-V, uses this PC's own Windows image, no ISO)
# that runs a headless RIXE listen host from a packaged build (net_vm_host.ps1),
# then waits for the VM's address. Phase 2 item 5 test tooling.
# Requires the optional feature Containers-DisposableClientVM (admin + reboot once).
# Usage: powershell -File Tools\net_vm_start.ps1 -Build D:\RIXE_Builds\dev-<sha>\Windows
# -HostArgs: extra game arguments for the VM host, e.g. a shorter connection time-out:
#   -HostArgs "-ini:Engine:[/Script/OnlineSubsystemUtils.IpNetDriver]:ConnectionTimeout=30"
param([Parameter(Mandatory = $true)][string]$Build, [int]$MemoryMB = 4096, [int]$TimeoutS = 300,
      [string]$HostArgs = "", [string]$HostCmdLine = "")

$ErrorActionPreference = "Stop"
$Build = (Resolve-Path $Build).Path
$tools = $PSScriptRoot
$logs = Join-Path $Build "fps\Saved\Logs"
New-Item -ItemType Directory -Force $logs | Out-Null
Remove-Item (Join-Path $logs "vm_ip.txt"), (Join-Path $logs "vm_logon.txt"), (Join-Path $logs "stop_host.flag"), (Join-Path $logs "host_exited.flag") -ErrorAction SilentlyContinue

# A fresh sandbox has no VC++ runtime and the build has no prerequisite installer:
# copy this PC's runtime next to the game (local test copy only, never distributed).
$bin = Join-Path $Build "fps\Binaries\Win64"
foreach ($dll in "msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll") {
    $src = Join-Path $env:WINDIR "System32\$dll"
    if ((Test-Path $src) -and -not (Test-Path (Join-Path $bin $dll))) { Copy-Item $src $bin }
}

# A fresh sandbox has an almost empty root certificate store and the EOS SDK's web sockets do not
# fetch missing roots ("SSL error: unable to get local issuer certificate"): hand the VM this PC's
# trusted root certificates (public certificates only; the sandbox is thrown away on close).
$rootsSst = Join-Path $logs "vm_roots.sst"
Get-ChildItem Cert:\LocalMachine\Root | Export-Certificate -FilePath $rootsSst -Type SST -Force | Out-Null

# Windows 10 maps folders to the sandbox user's desktop under their own name.
$hostCmd = "powershell -NoProfile -ExecutionPolicy Bypass -File C:\Users\WDAGUtilityAccount\Desktop\$(Split-Path $tools -Leaf)\net_vm_host.ps1"
# Host arguments go through a file: powershell -File reads a value starting with "-" as a parameter name.
$argsFile = Join-Path $logs "vm_host_args.txt"
if ($HostArgs) { $HostArgs | Out-File $argsFile -Encoding ascii -NoNewline } else { Remove-Item $argsFile -ErrorAction SilentlyContinue }
# -HostCmdLine: the whole host command line instead of the default listen host (same file mechanism).
$cmdFile = Join-Path $logs "vm_host_cmdline.txt"
if ($HostCmdLine) { $HostCmdLine | Out-File $cmdFile -Encoding ascii -NoNewline } else { Remove-Item $cmdFile -ErrorAction SilentlyContinue }
# Trace the logon step into the mapped build folder (the sandbox window is not visible to scripts).
$vmLogs = "C:\Users\WDAGUtilityAccount\Desktop\$(Split-Path $Build -Leaf)\fps\Saved\Logs"
$hostCmd = "cmd.exe /c `"dir C:\Users\WDAGUtilityAccount\Desktop > $vmLogs\vm_logon.txt 2>&1 & $hostCmd >> $vmLogs\vm_logon.txt 2>&1`""
$wsb = @"
<Configuration>
  <VGpu>Disable</VGpu>
  <Networking>Enable</Networking>
  <MemoryInMB>$MemoryMB</MemoryInMB>
  <MappedFolders>
    <MappedFolder><HostFolder>$Build</HostFolder><ReadOnly>false</ReadOnly></MappedFolder>
    <MappedFolder><HostFolder>$tools</HostFolder><ReadOnly>true</ReadOnly></MappedFolder>
  </MappedFolders>
  <LogonCommand>
    <Command>$([System.Security.SecurityElement]::Escape($hostCmd))</Command>
  </LogonCommand>
</Configuration>
"@
$wsbPath = Join-Path $env:TEMP "rixe_net_vm.wsb"
$wsb | Out-File $wsbPath -Encoding utf8
Start-Process (Join-Path $env:WINDIR "System32\WindowsSandbox.exe") -ArgumentList "`"$wsbPath`""

$deadline = (Get-Date).AddSeconds($TimeoutS)
while (-not (Test-Path (Join-Path $logs "vm_ip.txt"))) {
    if ((Get-Date) -gt $deadline) { Write-Output "FAILED: no VM address after $TimeoutS s"; exit 1 }
    Start-Sleep 2
}
Write-Output ("VM_IP=" + (Get-Content (Join-Path $logs "vm_ip.txt") -Raw).Trim())
Write-Output ("HOST_LOG=" + (Join-Path $logs "vm_host.log"))
