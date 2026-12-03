#!/usr/bin/env python3
"""Packaged listen-host match-restart regression test (audit item 15, Windows).

Launches a packaged Development build as a command-line listen host and a
loopback client, lets the bots play until the host has run N server travels,
then checks the logs:

  * the host listens on port 7777 again after every ProcessServerTravel;
  * the client is "Welcomed by server" once initially and once per travel;
  * no network failure, travel failure, Blueprint runtime error or
    Accessed None appears in either log.

It only proves loopback behaviour on one machine. It does not test separate
machines, Internet latency, the in-game "Heberger" button or a dedicated server.

Example:
  python Tools/packaged_listen_restart_test.py --build D:/RIXE_Builds/dev-<sha>/Windows
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
# Standard matches go to 100 eliminations or 10 minutes (owner decision of 3 Dec 2026). This test needs
# match restarts, so its host plays to 20 instead (test-only override, Development builds only).
SHORT_MATCH = "-ini:Engine:[ConsoleVariables]:rixe.match.ScoreLimit=20"
BAD = re.compile(r"NetworkFailure|TravelFailure|Connection TIMED OUT|Blueprint Runtime Error|Accessed None")


def count(path: Path, pattern: str) -> int:
    if not path.is_file():
        return 0
    return len(re.findall(pattern, path.read_text(encoding="utf-8", errors="replace")))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--build", required=True, type=Path, help="Packaged Windows folder containing fps.exe")
    ap.add_argument("--travels", type=int, default=2, help="Server travels to wait for (default 2)")
    ap.add_argument("--timeout", type=int, default=900, help="Seconds before giving up (default 900)")
    ap.add_argument("--tag", default="restart_test", help="Log file prefix")
    args = ap.parse_args()

    # Launch the real game binary: the root fps.exe is a bootstrap that spawns it and
    # exits, so killing the bootstrap would leave the game running on port 7777.
    exe = args.build / "fps" / "Binaries" / "Win64" / "fps.exe"
    if not exe.is_file():
        print(f"FAILED: {exe} not found", file=sys.stderr)
        return 2
    logs = args.build / "fps" / "Saved" / "Logs"
    host_log, client_log = logs / f"{args.tag}_host.log", logs / f"{args.tag}_client.log"
    for old in (host_log, client_log):
        old.unlink(missing_ok=True)

    busy = subprocess.run(["tasklist", "/FI", "IMAGENAME eq fps.exe"], capture_output=True, text=True).stdout
    if "fps.exe" in busy:
        print("FAILED: another fps.exe is already running (it may hold port 7777); close it first", file=sys.stderr)
        return 2

    host = subprocess.Popen([str(exe), "fps", f"{MAP}?listen", "-windowed", "-ResX=640", "-ResY=360",
                             "-WinX=0", "-WinY=0", SHORT_MATCH, f"-log={host_log.name}"])
    client = None
    try:
        deadline = time.time() + args.timeout
        while count(host_log, r"listening on port 7777") < 1:
            if time.time() > deadline or host.poll() is not None:
                print("FAILED: host never listened", file=sys.stderr)
                return 1
            time.sleep(2)
        client = subprocess.Popen([str(exe), "fps", "127.0.0.1", "-windowed", "-ResX=640", "-ResY=360",
                                   "-WinX=660", "-WinY=0", f"-log={client_log.name}"])
        while count(host_log, r"ProcessServerTravel") < args.travels or \
                count(client_log, r"Welcomed by server") < args.travels + 1:
            if time.time() > deadline or host.poll() is not None or client.poll() is not None:
                break
            time.sleep(5)
        time.sleep(10)
    finally:
        for proc in (client, host):
            if proc is not None and proc.poll() is None:
                subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)
        time.sleep(2)

    travels = count(host_log, r"ProcessServerTravel")
    listens = count(host_log, r"listening on port 7777")
    welcomes = count(client_log, r"Welcomed by server")
    bad = [line for p in (host_log, client_log) if p.is_file()
           for line in p.read_text(encoding="utf-8", errors="replace").splitlines() if BAD.search(line)]
    print(f"travels={travels} host_listens={listens} client_welcomes={welcomes} bad_lines={len(bad)}")
    for line in bad[:10]:
        print("  " + line[:200])
    short_match = "Match rules: first team to 20," in host_log.read_text(encoding="utf-8", errors="replace")         if host_log.is_file() else False
    print(f"short_match_override={short_match}")
    ok = (travels >= args.travels and listens >= travels + 1 and welcomes >= travels + 1 and not bad
          and short_match)
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
