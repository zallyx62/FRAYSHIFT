#!/usr/bin/env python3
"""EOS group test: the PC player joins the VM leader's group and follows them into two matches (phase 3 item 3).

The leader runs in a Windows Sandbox VM (its own EOS identity); no Epic account is needed. The build needs
the local EOS settings (Tools/eos_local_config.py).

1. Start the VM leader (exact command: --print-host-cmd):
   powershell -Command "& '.\\Tools\\net_vm_start.ps1' -Build <build> -HostCmdLine '<HOST_CMDLINE>'"
2. python Tools/net_eos_party_test.py --build <build> --tag party1

Leader: creates a group (/groupe), invites the PC player into it, hosts a match with a private code; after
--rehost s it leaves to the offline map (the player is dropped), then hosts again with a new code.
Player: accepts the group invitation, follows the leader into the first match, and must follow them again
into the second one without any new invitation (group continuity). Checks are log based.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
REHOST = 150
HOST_CMDLINE = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.chat 0 /groupe, rixe.test.invite party, '
                f'rixe.test.host 30, rixe.test.rehost {REHOST} 15" -log=vm_host.log')
CLIENT = '-nullrhi -nosound -unattended -ExecCmds="rixe.test.writepuid, rixe.test.accept" -log={log}'
SCRIPT_ERRORS = re.compile(r"Blueprint Runtime Error|Accessed None|Fatal error|Unhandled Exception")
FOLLOW = "Group: following the leader"


def text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def wait_for(cond, seconds: float, proc: subprocess.Popen | None = None) -> bool:
    deadline = time.time() + seconds
    while not cond():
        if time.time() > deadline or (proc is not None and proc.poll() is not None):
            return False
        time.sleep(1)
    return True


def welcomed_after_follow(log: str, n: int) -> bool:
    """True when the client was welcomed after its n-th 'following the leader' line."""
    idx = -1
    for _ in range(n):
        idx = log.find(FOLLOW, idx + 1)
        if idx < 0:
            return False
    return "Welcomed by server" in log[idx:]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--build", type=Path, help="Packaged Windows folder containing fps.exe")
    ap.add_argument("--timeout", type=int, default=300, help="Seconds allowed for each step")
    ap.add_argument("--tag", default="party", help="Client log prefix")
    ap.add_argument("--print-host-cmd", action="store_true", help="Print the VM leader command line and exit")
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
        if not wait_for(lambda: "Group joined" in text(client_log), args.timeout, client):
            raise RuntimeError("the client did not join the group")
        if not wait_for(lambda: welcomed_after_follow(text(client_log), 1), args.timeout, client):
            raise RuntimeError("the client did not follow the leader into the first match")
        if not wait_for(lambda: welcomed_after_follow(text(client_log), 2), REHOST + args.timeout, client):
            raise RuntimeError("the client did not follow the leader into the second match")
        time.sleep(10)
    except RuntimeError as e:
        steps.append(str(e))
    finally:
        if client is not None and client.poll() is None:
            subprocess.run(["taskkill", "/PID", str(client.pid), "/T", "/F"], capture_output=True)

    h, c = text(host_log), text(client_log)
    checks = {
        "leader_group_created": "Group created (leader)" in h,
        "leader_invite_sent": "rixe.test.invite: sent" in h and "Invitation sent: EOS_Success" in h,
        "leader_code_published_twice": h.count("leader match code published") >= 2,
        "leader_rehosted": "rixe.test.rehost: new code requested" in h,
        "client_group_joined": "Group joined" in c,
        "client_followed_match1": welcomed_after_follow(c, 1),
        "client_followed_match2": welcomed_after_follow(c, 2),
        "client_alive": client is not None,
        "no_script_errors": not SCRIPT_ERRORS.search(h + c),
    }
    print(" ".join(f"{k}={v}" for k, v in checks.items()))
    print(f"follows={c.count(FOLLOW)} welcomes={c.count('Welcomed by server')}")
    for s in steps:
        print(f"STEP FAILED: {s}")
    ok = all(checks.values()) and not steps
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
