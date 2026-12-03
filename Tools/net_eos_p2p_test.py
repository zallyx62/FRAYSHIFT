#!/usr/bin/env python3
"""EOS P2P join test through a private code, host in a Windows Sandbox VM (phase 3, Windows).

The VM gives the host its own machine, so its own EOS device id and product user id
(EOS P2P cannot connect a user to itself, so one PC cannot test it alone).

Prerequisites (owner, once per build): EOS settings and `rixe.net.EOSP2P=1` (optionally
`[SocketSubsystemEOS] RelayControl=ForceRelays`) in the build's
`fps/Saved/Config/Windows/Engine.ini`; the VM shares that folder, so host and client
read the same file. Credentials stay on this PC, outside the repository.

1. Start the VM host without listening (it must listen only after the EOS login):
   powershell -Command "& '.\\Tools\\net_vm_start.ps1' -Build <build> -HostCmdLine '<MAP> -nullrhi -nosound
     -unattended -ExecCmds=\\"rixe.test.host 30\\" -LogCmds=\\"LogSocketSubsystemEOS Verbose\\" -log=vm_host.log'"
   (see HOST_CMDLINE below; this script prints the exact command with --print-host-cmd).
2. python Tools/net_eos_p2p_test.py --build <build> --tag eos1

Checks (log based): the host logs `EOS P2P transport on`, `Create code: host transport EOS P2P`
and `code ready`; the client joins with the code from the shared file and is welcomed; after
--play seconds the host is stopped and the client must report it and stay alive.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
HOST_CMDLINE = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.host 30" '
                '-LogCmds="LogSocketSubsystemEOS Verbose" -log=vm_host.log')
CLIENT = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.join file" '
          '-LogCmds="LogSocketSubsystemEOS Verbose" -log={log}')
SCRIPT_ERRORS = re.compile(r"Blueprint Runtime Error|Accessed None|Fatal error|Unhandled Exception")
LOST = re.compile(r"NetworkFailure|ConnectionLost|ConnectionTimeout|Connection TIMED OUT|TravelFailure")


def text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def wait_for(cond, seconds: float, proc: subprocess.Popen | None = None) -> bool:
    deadline = time.time() + seconds
    while not cond():
        if time.time() > deadline or (proc is not None and proc.poll() is not None):
            return False
        time.sleep(1)
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--build", type=Path, help="Packaged Windows folder containing fps.exe")
    ap.add_argument("--play", type=int, default=45, help="Seconds the client stays in before the host stops")
    ap.add_argument("--timeout", type=int, default=240, help="Seconds allowed for each step")
    ap.add_argument("--tag", default="eos", help="Client log prefix")
    ap.add_argument("--print-host-cmd", action="store_true", help="Print the VM host command line and exit")
    args = ap.parse_args()
    if args.print_host_cmd:
        print(HOST_CMDLINE)
        return 0
    if not args.build:
        ap.error("--build is required")

    exe = args.build / "fps" / "Binaries" / "Win64" / "fps.exe"
    logs = args.build / "fps" / "Saved" / "Logs"
    host_log, client_log = logs / "vm_host.log", logs / f"{args.tag}_client.log"
    client_log.unlink(missing_ok=True)
    steps: list[str] = []
    client = None
    alive_after_host = False
    try:
        if not wait_for(lambda: "rixe.test.host:" in text(host_log), args.timeout):
            raise RuntimeError("the VM host never reported its EOS login (is the VM running with -HostCmdLine?)")
        if not wait_for(lambda: "rixe.test.host: code ready" in text(host_log)
                        or "gave up" in text(host_log) or "login failed" in text(host_log), args.timeout):
            raise RuntimeError("the VM host did not create a code")
        if "code ready" not in text(host_log):
            raise RuntimeError("the VM host could not create a code (see its log)")
        client = subprocess.Popen(f'"{exe}" ' + CLIENT.format(log=client_log.name))
        if not wait_for(lambda: "Welcomed by server" in text(client_log), args.timeout, client):
            raise RuntimeError("the client was not welcomed")
        time.sleep(args.play)
        mark = len(text(client_log).splitlines())
        (logs / "stop_host.flag").write_text("stop", encoding="ascii")
        noticed = wait_for(lambda: any(LOST.search(ln) for ln in text(client_log).splitlines()[mark:]), 90, client)
        time.sleep(5)
        alive_after_host = client.poll() is None
        if not noticed:
            steps.append("the client did not report the host leaving")
    except RuntimeError as exc:
        steps.append(str(exc))
    finally:
        if client is not None and client.poll() is None:
            subprocess.run(["taskkill", "/PID", str(client.pid), "/T", "/F"], capture_output=True)

    host, cl = text(host_log), text(client_log)
    checks = {
        "host_p2p_on": "EOS P2P transport on" in host,
        "host_code_eos": "host transport EOS P2P" in host,
        "client_p2p_on": "EOS P2P transport on" in cl,
        "client_joined_code": "Join with code" in cl,
        "client_welcomed": "Welcomed by server" in cl,
        "client_alive_after_host": alive_after_host,
    }
    print(" ".join(f"{k}={v}" for k, v in checks.items()))
    for ln in [ln for ln in (host + cl).splitlines() if re.search(r"EOS P2P transport|Create code|Join with code|"
                                                                  r"rixe.test|RelayControl|Welcomed", ln)][:12]:
        print("  " + ln[:200])
    bad = [ln for ln in (host + cl).splitlines() if SCRIPT_ERRORS.search(ln)]
    for ln in bad[:10]:
        print("  SCRIPT/CRASH: " + ln[:200])
    for s in steps:
        print("STEP FAILED: " + s)
    ok = not steps and not bad and all(checks.values())
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
