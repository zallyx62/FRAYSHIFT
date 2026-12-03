#!/usr/bin/env python3
"""Packaged match-rules test: score limit, match clock, end on time (win or draw), restart (Windows).

Launches a packaged Development build as a command-line listen host (with bots) and a loopback client.

  --case standard   no override: the host must log "Match rules: first team to 100, time limit 600 s."
                    and the client must be welcomed (the standard team deathmatch of 3 Dec 2026).
  --case time       test overrides rixe.match.ScoreLimit=1000 and rixe.match.TimeLimit=<--time-limit>:
                    the host must log "Match time up: red R, blue B, <result>" with the result matching
                    the scores (higher wins, equal = draw), then restart the match (ProcessServerTravel),
                    start a new clock, and the client must follow it without reconnecting.

A short --time-limit (for example 2) ends the match before any elimination, so the result is a draw;
a longer one (for example 60) usually gives a win on time.

Example:
  python Tools/match_rules_test.py --build D:/RIXE_Builds/dev-<sha>/Windows --case time --time-limit 2
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
from pathlib import Path

MAP = "/Game/Variant_Shooter/Lvl_ArenaShooter"
BAD = re.compile(r"NetworkFailure|TravelFailure|Connection TIMED OUT|Blueprint Runtime Error|Accessed None|"
                 r"LogRixeMatch: (Error|Warning)|LogOutputDevice: Error")
RULES = re.compile(r"Match rules: first team to (\d+), time limit (\d+) s\.")
TIME_UP = re.compile(r"Match time up: red (\d+), blue (\d+), (red wins|blue wins|draw)\.")
# Test overrides go through the command-line ini (no spaces, so the same text works in a list or a string).
OVERRIDE = "-ini:Engine:[ConsoleVariables]:rixe.match.{}={}"


def text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def count(path: Path, pattern: str) -> int:
    return len(re.findall(pattern, text(path)))


def wait_for(cond, seconds: float, *procs) -> bool:
    deadline = time.time() + seconds
    while not cond():
        if time.time() > deadline or any(p is not None and p.poll() is not None for p in procs):
            return False
        time.sleep(1)
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--build", required=True, type=Path, help="Packaged Windows folder containing fps.exe")
    ap.add_argument("--case", choices=["standard", "time"], default="time")
    ap.add_argument("--time-limit", type=int, default=2, help="Seconds, for --case time (default 2)")
    ap.add_argument("--timeout", type=int, default=180, help="Seconds allowed for each step (default 180)")
    ap.add_argument("--tag", default="rules", help="Log file prefix")
    ap.add_argument("--windowed", action="store_true", help="Render the client in a window (for screenshots)")
    args = ap.parse_args()

    exe = args.build / "fps" / "Binaries" / "Win64" / "fps.exe"
    if not exe.is_file():
        print(f"FAILED: {exe} not found", file=sys.stderr)
        return 2
    if "fps.exe" in subprocess.run(["tasklist", "/FI", "IMAGENAME eq fps.exe"], capture_output=True, text=True).stdout:
        print("FAILED: another fps.exe is already running (it may hold port 7777); close it first", file=sys.stderr)
        return 2
    logs = args.build / "fps" / "Saved" / "Logs"
    host_log, client_log = logs / f"{args.tag}_host.log", logs / f"{args.tag}_client.log"
    for old in (host_log, client_log):
        old.unlink(missing_ok=True)

    host_args = [str(exe), "fps", f"{MAP}?listen", "-nullrhi", "-nosound", "-unattended", f"-log={host_log.name}"]
    if args.case == "time":
        host_args += [OVERRIDE.format("ScoreLimit", 1000), OVERRIDE.format("TimeLimit", args.time_limit)]
    client_view = (["-windowed", "-ResX=960", "-ResY=540", "-WinX=40", "-WinY=40"] if args.windowed
                   else ["-nullrhi"])
    client_args = [str(exe), "fps", "127.0.0.1", *client_view, "-nosound", "-unattended", f"-log={client_log.name}"]

    steps: list[str] = []
    host = client = None
    try:
        host = subprocess.Popen(host_args)
        if not wait_for(lambda: RULES.search(text(host_log)), args.timeout, host):
            raise RuntimeError("the host never logged its match rules")
        client = subprocess.Popen(client_args)
        if not wait_for(lambda: count(client_log, r"Welcomed by server") >= 1, args.timeout, host, client):
            raise RuntimeError("the client was not welcomed")
        if args.case == "time":
            if not wait_for(lambda: TIME_UP.search(text(host_log)), args.time_limit + args.timeout, host, client):
                raise RuntimeError("the match did not end on time")
            if not wait_for(lambda: count(host_log, r"ProcessServerTravel") >= 1, 30, host, client):
                raise RuntimeError("no match restart after the end on time")
            if not wait_for(lambda: len(RULES.findall(text(host_log))) >= 2
                            and count(client_log, r"----SeamlessTravel finished") >= 1, args.timeout, host, client):
                raise RuntimeError("no new match clock or the client did not follow the restart")
        time.sleep(5)
    except RuntimeError as e:
        steps.append(str(e))
    finally:
        for proc in (client, host):
            if proc is not None and proc.poll() is None:
                subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)
        time.sleep(2)

    h, c = text(host_log), text(client_log)
    rules = RULES.findall(h)
    checks: dict[str, bool] = {}
    if args.case == "standard":
        checks["rules_100_600"] = bool(rules) and rules[0] == ("100", "600")
    else:
        checks["rules_override"] = bool(rules) and rules[0] == ("1000", str(args.time_limit))
        up = TIME_UP.search(h)
        if up:
            red, blue, result = int(up.group(1)), int(up.group(2)), up.group(3)
            expected = "red wins" if red > blue else ("blue wins" if blue > red else "draw")
            checks["result_matches_scores"] = result == expected
            print(f"time up: red {red}, blue {blue}, {result}")
        else:
            checks["result_matches_scores"] = False
        checks["restarted"] = "ProcessServerTravel" in h and len(rules) >= 2
        checks["client_followed_restart"] = "----SeamlessTravel finished" in c
        checks["client_stayed_connected"] = c.count("Welcomed by server") == 1
    checks["client_welcomed"] = "Welcomed by server" in c
    bad = [ln for ln in (h + c).splitlines() if BAD.search(ln)]
    checks["no_errors"] = not bad
    print(" ".join(f"{k}={v}" for k, v in checks.items()))
    for ln in bad[:10]:
        print("  " + ln[:200])
    for s in steps:
        print(f"STEP FAILED: {s}")
    ok = all(checks.values()) and not steps
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {client_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
