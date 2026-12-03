#!/usr/bin/env python3
"""EOS invitation test: VM host invites the PC player, who accepts and joins (phase 3 item 1, Windows).

The host runs in a Windows Sandbox VM, so it has its own EOS identity (an invitation to oneself is
not a real test). EOS Custom Invites work with the anonymous identity: no Epic account is needed.
The build needs the local EOS settings (Tools/eos_local_config.py); EOS P2P may be on or off.

1. Start the VM host (prints the exact command with --print-host-cmd):
   powershell -Command "& '.\\Tools\\net_vm_start.ps1' -Build <build> -HostCmdLine '<HOST_CMDLINE>'"
2. python Tools/net_eos_invite_test.py --build <build> --tag inv1

Flow: the PC client writes its EOS product user id to Saved/Logs/rixe_puid.txt (shared with the VM)
and waits for an invitation; the host creates a private code, reads that id and sends the invitation
(`rixe.test.invite`); the client accepts (`rixe.test.accept`, the /accepter path) and must be
welcomed by the host. Checks are log based.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
HOST_CMDLINE = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.host 30, rixe.test.invite" '
                '-log=vm_host.log')
CLIENT = '-nullrhi -nosound -unattended -ExecCmds="rixe.test.writepuid, rixe.test.accept" -log={log}'
SCRIPT_ERRORS = re.compile(r"Blueprint Runtime Error|Accessed None|Fatal error|Unhandled Exception")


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
    ap.add_argument("--timeout", type=int, default=240, help="Seconds allowed for each step")
    ap.add_argument("--tag", default="inv", help="Client log prefix")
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
    (logs / "rixe_puid.txt").unlink(missing_ok=True)
    steps: list[str] = []
    client = None
    try:
        client = subprocess.Popen(f'"{exe}" ' + CLIENT.format(log=client_log.name))
        if not wait_for(lambda: "rixe.test.writepuid: written" in text(client_log), args.timeout, client):
            raise RuntimeError("the client did not log in to EOS")
        if not wait_for(lambda: "rixe.test.invite:" in text(host_log), args.timeout):
            raise RuntimeError("the VM host never tried to invite (is the VM running with this -HostCmdLine?)")
        if not wait_for(lambda: "Invitation received" in text(client_log), 60, client):
            raise RuntimeError("the client did not receive the invitation")
        if not wait_for(lambda: "Welcomed by server" in text(client_log), args.timeout, client):
            raise RuntimeError("the client was not welcomed after accepting")
        time.sleep(10)
    except RuntimeError as e:
        steps.append(str(e))
    finally:
        if client is not None and client.poll() is None:
            subprocess.run(["taskkill", "/PID", str(client.pid), "/T", "/F"], capture_output=True)

    h, c = text(host_log), text(client_log)
    checks = {
        "host_code": "rixe.test.host: code ready" in h,
        "host_invite_sent": "rixe.test.invite: sent" in h,
        "host_eos_send_ok": "Invitation sent: EOS_Success" in h,
        "client_listening": "Invitations: listening (ok)" in c,
        "client_received": "Invitation received" in c,
        "client_accepted": "rixe.test.accept: Connexion" in c,
        "client_welcomed": "Welcomed by server" in c,
        "no_script_errors": not SCRIPT_ERRORS.search(h + c),
    }
    print(" ".join(f"{k}={v}" for k, v in checks.items()))
    for s in steps:
        print(f"STEP FAILED: {s}")
    ok = all(checks.values()) and not steps
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
