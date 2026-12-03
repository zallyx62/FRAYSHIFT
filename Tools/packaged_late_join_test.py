#!/usr/bin/env python3
"""Packaged late-join and reconnect test (phase 2 item 5, Windows, one PC).

Scenario, on a packaged Development build:

  1. a command-line listen host starts the pilot map; bots play alone for
     --warmup seconds, so the match is already in progress;
  2. client A joins late and plays for --play seconds;
  3. client A is killed without a clean disconnect (crash / cable pulled);
  4. after --gap seconds a fresh client B joins and plays for --play-after
     seconds, long enough to cross at least one match restart (server travel).

The report gives, for every join the host accepted, how many seconds after
the start of the current match (the last "Match rules:" line) it came,
so a join right after a restart can be told apart from a real late join.

Checks (from the logs):

  * the host process is still running at the end and kept listening;
  * the host accepted both joins ("Join succeeded" twice);
  * client A and client B are each "Welcomed by server";
  * no Blueprint runtime error or Accessed None on any machine;
  * no network or travel failure on client B, nor on client A before it was
    killed; on the host, only a time-out of A's dropped connection is allowed
    (reported separately; on Windows loopback the host usually closes it at
    once instead, because the dead port is reported unreachable).

It only proves loopback behaviour on one machine. It does not test separate
machines, Internet latency or packet loss, EOS, the in-game "Heberger" button
or a dedicated server. Run it with no other fps.exe open (port 7777).

Example:
  python Tools/packaged_late_join_test.py --build D:/RIXE_Builds/dev-<sha>/Windows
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
SCRIPT_ERRORS = re.compile(r"Blueprint Runtime Error|Accessed None")
NET_ERRORS = re.compile(r"NetworkFailure|TravelFailure|Connection TIMED OUT")
WINDOW = ["-windowed", "-ResX=640", "-ResY=360"]


def text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def count(path: Path, pattern: str) -> int:
    return len(re.findall(pattern, text(path)))


def lines(path: Path, regex: re.Pattern[str]) -> list[str]:
    return [line for line in text(path).splitlines() if regex.search(line)]


STAMP = re.compile(r"^\[(\d{4})\.(\d\d)\.(\d\d)-(\d\d)\.(\d\d)\.(\d\d):(\d{3})\]")


def stamp(line: str) -> float | None:
    """Seconds since midnight of a log line's UTC time stamp (None if absent)."""
    m = STAMP.match(line)
    if not m:
        return None
    hh, mm, ss, ms = (int(g) for g in m.groups()[3:])
    return hh * 3600 + mm * 60 + ss + ms / 1000


def joins_into_match(host_log: Path) -> list[float]:
    """For each accepted join, seconds since the current match started (its "Match rules:" line)."""
    out, start = [], None
    for ln in text(host_log).splitlines():
        t = stamp(ln)
        if t is None:
            continue
        if "Match rules: first team to" in ln:
            start = t
        elif "Join succeeded" in ln and start is not None:
            out.append(round((t - start) % 86400, 1))
    return out


def kill(proc: subprocess.Popen | None) -> None:
    if proc is not None and proc.poll() is None:
        subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"], capture_output=True)


def wait_for(cond, seconds: float, *alive: subprocess.Popen) -> bool:
    """Poll cond() every 2 s; False on time-out or if a watched process exits."""
    deadline = time.time() + seconds
    while not cond():
        if time.time() > deadline or any(p.poll() is not None for p in alive):
            return False
        time.sleep(2)
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--build", required=True, type=Path, help="Packaged Windows folder containing fps.exe")
    ap.add_argument("--warmup", type=int, default=30, help="Seconds of bots-only play before client A joins")
    ap.add_argument("--play", type=int, default=30, help="Seconds client A plays before it is killed")
    ap.add_argument("--gap", type=int, default=5, help="Seconds between killing A and starting B")
    ap.add_argument("--play-after", type=int, default=90,
                    help="Seconds client B plays (long enough to cross a match restart)")
    ap.add_argument("--timeout", type=int, default=240, help="Seconds allowed for each start/join step")
    ap.add_argument("--tag", default="latejoin", help="Log file prefix")
    args = ap.parse_args()

    # Launch the real game binary: the root fps.exe is a bootstrap that spawns it and
    # exits, so killing the bootstrap would leave the game running on port 7777.
    exe = args.build / "fps" / "Binaries" / "Win64" / "fps.exe"
    if not exe.is_file():
        print(f"FAILED: {exe} not found", file=sys.stderr)
        return 2
    logs = args.build / "fps" / "Saved" / "Logs"
    host_log, a_log, b_log = (logs / f"{args.tag}_{n}.log" for n in ("host", "clientA", "clientB"))
    for old in (host_log, a_log, b_log):
        old.unlink(missing_ok=True)

    busy = subprocess.run(["tasklist", "/FI", "IMAGENAME eq fps.exe"], capture_output=True, text=True).stdout
    if "fps.exe" in busy:
        print("FAILED: another fps.exe is already running (it may hold port 7777); close it first", file=sys.stderr)
        return 2

    def client(log: Path) -> subprocess.Popen:
        return subprocess.Popen([str(exe), "fps", "127.0.0.1", *WINDOW, "-WinX=660", "-WinY=0", f"-log={log.name}"])

    steps: list[str] = []
    host = subprocess.Popen([str(exe), "fps", f"{MAP}?listen", *WINDOW, "-WinX=0", "-WinY=0", SHORT_MATCH,
                             f"-log={host_log.name}"])
    a = b = None
    a_lines_at_kill = 0
    try:
        if not wait_for(lambda: count(host_log, r"listening on port 7777") >= 1, args.timeout, host):
            steps.append("host never listened")
            raise RuntimeError
        time.sleep(args.warmup)
        if host.poll() is not None:
            steps.append("host exited during warm-up")
            raise RuntimeError

        a = client(a_log)
        if not wait_for(lambda: count(a_log, r"Welcomed by server") >= 1, args.timeout, host, a):
            steps.append("client A was not welcomed")
            raise RuntimeError
        time.sleep(args.play)
        a_lines_at_kill = len(text(a_log).splitlines())
        kill(a)  # hard drop: no clean disconnect message reaches the host
        time.sleep(args.gap)

        b = client(b_log)
        if not wait_for(lambda: count(b_log, r"Welcomed by server") >= 1, args.timeout, host, b):
            steps.append("client B was not welcomed")
            raise RuntimeError
        followed_b = count(b_log, "----SeamlessTravel finished")
        time.sleep(args.play_after)
        if count(b_log, "----SeamlessTravel finished") <= followed_b:
            steps.append("client B did not follow a match restart")
        if host.poll() is not None:
            steps.append("host exited while client B played")
        if b.poll() is not None:
            steps.append("client B exited while playing")
    except RuntimeError:
        pass
    finally:
        host_alive = host.poll() is None
        for proc in (b, a, host):
            kill(proc)
        time.sleep(2)

    joins = count(host_log, r"Join succeeded")
    travels = count(host_log, r"ProcessServerTravel")
    listens = count(host_log, r"listening on port 7777")
    welcomes_a, welcomes_b = count(a_log, r"Welcomed by server"), count(b_log, r"Welcomed by server")
    a_before_kill = "\n".join(text(a_log).splitlines()[:a_lines_at_kill])
    script_bad = [ln for p in (host_log, a_log, b_log) for ln in lines(p, SCRIPT_ERRORS)]
    client_net_bad = lines(b_log, NET_ERRORS) + [ln for ln in a_before_kill.splitlines() if NET_ERRORS.search(ln)]
    host_net = lines(host_log, NET_ERRORS)
    # The only host-side network error expected is the time-out of client A's dropped connection.
    host_timeouts = [ln for ln in host_net if "TIMED OUT" in ln or "ConnectionTimeout" in ln]
    host_net_bad = [ln for ln in host_net if ln not in host_timeouts]

    print(f"host_alive={host_alive} host_listens={listens} host_travels={travels} host_joins={joins} "
          f"welcomes_A={welcomes_a} welcomes_B={welcomes_b}")
    print(f"script_errors={len(script_bad)} client_net_errors={len(client_net_bad)} "
          f"host_net_errors={len(host_net_bad)} host_timeouts_of_A={len(host_timeouts)}")
    print("join_seconds_into_match=" + ",".join(str(x) for x in joins_into_match(host_log)))
    for ln in (script_bad + client_net_bad + host_net_bad)[:10]:
        print("  " + ln[:200])
    for ln in host_timeouts[:2]:
        print("  (expected) " + ln[:200])
    for s in steps:
        print("STEP FAILED: " + s)
    short_match = "Match rules: first team to 20," in text(host_log)
    print(f"short_match_override={short_match}")
    ok = (not steps and host_alive and listens >= 1 and joins >= 2 and welcomes_a >= 1 and welcomes_b == 1
          and short_match and travels >= 1
          and not script_bad and not client_net_bad and not host_net_bad)
    print("PASSED" if ok else "FAILED", f"(logs: {host_log}, {a_log}, {b_log})")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
