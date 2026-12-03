#!/usr/bin/env python3
"""Public lobby prototype test (phase 4 item 1): /jouer on a VM and on this PC meet, count down and launch.

Both machines need the local EOS settings and `rixe.net.EOSP2P=1` (the prototype is EOS P2P only).
The VM runs /jouer first (no lobby exists, so it creates one and becomes the host); the PC then runs
/jouer, must find and join that lobby, see the countdown (rixe.mm.Countdown 15 on the VM) end in a
launch, and be welcomed in the VM's match through the published private code.

1. powershell -Command "& '.\\Tools\\net_vm_start.ps1' -Build <build> -HostCmdLine '<HOST_CMDLINE>'"
   (exact command: --print-host-cmd)
2. python Tools/net_eos_public_lobby_test.py --build <build> --tag mm1
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

HOST_CMDLINE = ('/Game/Variant_Shooter/Lvl_ArenaShooter -nullrhi -nosound -unattended '
                '-ExecCmds="rixe.mm.Countdown 15, rixe.test.chat 0 /jouer" -log=vm_host.log')
CLIENT = '-nullrhi -nosound -unattended -ExecCmds="rixe.test.chat 0 /jouer" -log={log}'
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
    ap.add_argument("--tag", default="mm", help="Client log prefix")
    ap.add_argument("--simultaneous", action="store_true",
                    help="Start the PC's /jouer as soon as the VM is logged in, so both may create a lobby; the "
                         "two lone lobbies must merge (the joiner is then either machine)")
    ap.add_argument("--print-host-cmd", action="store_true", help="Print the VM command line and exit")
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
    try:
        started = "rixe.test.chat /jouer" if args.simultaneous else "Public lobby created"
        if not wait_for(lambda: started in text(host_log), args.timeout):
            raise RuntimeError("the VM did not start /jouer (is it running with this -HostCmdLine?)")
        client = subprocess.Popen(f'"{exe}" ' + CLIENT.format(log=client_log.name))
        if not wait_for(lambda: "Public lobby joined" in text(client_log) + text(host_log), args.timeout, client):
            raise RuntimeError("no machine joined the other's public lobby")
        if not wait_for(lambda: "Welcomed by server" in text(client_log) + text(host_log), args.timeout, client):
            raise RuntimeError("the joiner was not welcomed in the launched match")
        wait_for(lambda: "leaving the lobby" in text(client_log), 15, client)
        time.sleep(5)
    except RuntimeError as e:
        steps.append(str(e))
    finally:
        if client is not None and client.poll() is None:
            subprocess.run(["taskkill", "/PID", str(client.pid), "/T", "/F"], capture_output=True)

    h, c = text(host_log), text(client_log)
    if args.simultaneous:
        both = h + c
        checks = {
            "both_p2p": "EOS P2P transport on" in h and "EOS P2P transport on" in c,
            "one_joined_the_other": "Public lobby joined (2/12)" in both,
            "launched": "Public lobby: launching (2 players)" in both,
            "joiner_welcomed": "Welcomed by server" in both,
            "merge_seen": "moving to it" in both or both.count("Public lobby created") == 1,
            "no_script_errors": not SCRIPT_ERRORS.search(both),
        }
        print(" ".join(f"{k}={v}" for k, v in checks.items()))
        for s in steps:
            print(f"STEP FAILED: {s}")
        ok = all(checks.values()) and not steps
        print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
        return 0 if ok else 1
    checks = {
        "both_p2p": "EOS P2P transport on" in h and "EOS P2P transport on" in c,
        "vm_lobby_created": "Public lobby created" in h,
        "pc_lobby_joined": "Public lobby joined (2/12)" in c,
        "vm_countdown": "Public lobby: countdown 15 s (2 players)" in h,
        "vm_launched": "Public lobby: launching (2 players)" in h,
        "vm_code_p2p": "Create code: host transport EOS P2P" in h,
        "vm_code_published": "match code published to the members" in h,
        "pc_followed": "the match is launched, joining it" in c,
        "pc_welcomed": "Welcomed by server" in c,
        "pc_left_lobby": "in the match, leaving the lobby" in c,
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
