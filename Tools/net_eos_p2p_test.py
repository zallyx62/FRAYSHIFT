#!/usr/bin/env python3
"""EOS P2P join test through a private code, host in a Windows Sandbox VM (phase 3, Windows).

The VM gives the host its own machine, so its own EOS device id and product user id
(EOS P2P cannot connect a user to itself, so one PC cannot test it alone).

Prerequisites (owner, once per build): EOS settings and `rixe.net.EOSP2P=1` (optionally
`[SocketSubsystemEOS] RelayControl=ForceRelays`) in the build's
`fps/Saved/Config/Windows/Engine.ini`; the VM shares that folder, so host and client
read the same file. Credentials stay on this PC, outside the repository.

1. Start the VM host without listening (it must listen only after the EOS login), with the command
   line this script prints (--print-host-cmd, HOST_CMDLINE below; it also makes the host play to 20
   so a match restart comes within --timeout):
   powershell -Command "& '.\\Tools\\net_vm_start.ps1' -Build <build> -HostCmdLine '<printed command>'"
2. python Tools/net_eos_p2p_test.py --build <build> --tag eos1

Checks (log based): the host logs `EOS P2P transport on`, `Create code: host transport EOS P2P`
and `code ready`; the client joins with the code from the shared file and is welcomed; after
the host's next match restart (seamless travel) the client must follow it into the next match
without a new welcome; a fresh client
then joins with the same code (reconnect); after --play seconds the host is stopped and that
client must report it and stay alive.
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
# The host plays to 20 (test-only override; standard matches go to 100 or 10 minutes) so a match restart
# comes within --timeout: following the host across that server travel is what this test checks.
HOST_CMDLINE = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.host 30" '
                '-ini:Engine:[ConsoleVariables]:rixe.match.ScoreLimit=20 '
                '-LogCmds="LogSocketSubsystemEOS Verbose" -log=vm_host.log')
CLIENT = (f'{MAP} -nullrhi -nosound -unattended -ExecCmds="rixe.test.join file,rixe.test.report 3" '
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
    host_log = logs / "vm_host.log"
    client_log, client2_log = logs / f"{args.tag}_client.log", logs / f"{args.tag}_client2.log"
    for old in (client_log, client2_log):
        old.unlink(missing_ok=True)
    steps: list[str] = []
    client = client2 = None
    restart_followed = reconnect_welcomed = alive_after_host = False
    marks: dict[str, float] = {}

    def start_client(log: Path) -> subprocess.Popen:
        return subprocess.Popen(f'"{exe}" ' + CLIENT.format(log=log.name))

    def welcomes(log: Path) -> int:
        return text(log).count("Welcomed by server")

    try:
        if not wait_for(lambda: "rixe.test.host:" in text(host_log), args.timeout):
            raise RuntimeError("the VM host never reported its EOS login (is the VM running with -HostCmdLine?)")
        if not wait_for(lambda: "rixe.test.host: code ready" in text(host_log)
                        or "gave up" in text(host_log) or "login failed" in text(host_log), args.timeout):
            raise RuntimeError("the VM host did not create a code")
        if "code ready" not in text(host_log):
            raise RuntimeError("the VM host could not create a code (see its log)")
        client = start_client(client_log)
        if not wait_for(lambda: welcomes(client_log) >= 1, args.timeout, client):
            raise RuntimeError("the client was not welcomed")

        # Match restart over EOS P2P: seamless travel, so the client must follow the host into the
        # next match on the same connection (no new welcome).
        travels = text(host_log).count("ProcessServerTravel")
        if not wait_for(lambda: text(host_log).count("ProcessServerTravel") > travels, args.timeout, client):
            raise RuntimeError("no match restart seen on the host")
        def alive_in_new_match() -> bool:
            after = text(client_log).partition("----SeamlessTravel finished")[2]
            return bool(re.search(r"Report: \S+ mode=client \S+ \S+ pawn=(?!none)", after))

        # A pawn after the client's own travel is replicated by the host: the connection is live. Then play on
        # for 20 s (shorter than a match) without any network failure.
        restart_followed = wait_for(alive_in_new_match, 120, client)
        if restart_followed:
            mark = len(text(client_log).splitlines())
            time.sleep(20)
            restart_followed = (client.poll() is None and welcomes(client_log) == 1
                                and not any(LOST.search(ln) for ln in text(client_log).splitlines()[mark:]))
        if not restart_followed:
            steps.append("the client did not follow the match restart")

        # Reconnect: a fresh client process joins with the same code.
        subprocess.run(["taskkill", "/PID", str(client.pid), "/T", "/F"], capture_output=True)
        t_reconnect = time.time()
        travels_before = text(host_log).count("ProcessServerTravel")
        client2 = start_client(client2_log)
        reconnect_welcomed = wait_for(lambda: welcomes(client2_log) >= 1, args.timeout, client2)
        marks["reconnect_s"] = round(time.time() - t_reconnect, 1)
        marks["restarts_during_reconnect"] = text(host_log).count("ProcessServerTravel") - travels_before
        if not reconnect_welcomed:
            raise RuntimeError("the reconnecting client was not welcomed")
        time.sleep(args.play)

        # Host leaves without warning.
        mark = len(text(client2_log).splitlines())
        (logs / "stop_host.flag").write_text("stop", encoding="ascii")
        noticed = wait_for(lambda: any(LOST.search(ln) for ln in text(client2_log).splitlines()[mark:]), 90, client2)
        time.sleep(5)
        alive_after_host = client2.poll() is None
        if not noticed:
            steps.append("the client did not report the host leaving")
    except RuntimeError as exc:
        steps.append(str(exc))
    finally:
        for proc in (client, client2):
            if proc is not None and proc.poll() is None:
                subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)

    host, cl, cl2 = text(host_log), text(client_log), text(client2_log)
    checks = {
        "host_p2p_on": "EOS P2P transport on" in host,
        "host_code_eos": "host transport EOS P2P" in host,
        "client_p2p_on": "EOS P2P transport on" in cl,
        "client_joined_code": "Join with code" in cl,
        "client_welcomed": "Welcomed by server" in cl,
        "restart_followed": restart_followed,
        "restart_without_reconnect": welcomes(client_log) == 1,
        "reconnect_welcomed": reconnect_welcomed,
        "client_alive_after_host": alive_after_host,
        "host_short_match": "Match rules: first team to 20," in host,
    }
    cl = cl + cl2
    print(" ".join(f"{k}={v}" for k, v in checks.items()))
    print(f"reconnect_s={marks.get('reconnect_s')} restarts_during_reconnect={marks.get('restarts_during_reconnect')} "
          f"host_stale_closed={host.count('closing their silent game connection')} "
          f"client_retries={(cl).count('retry ')}")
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
