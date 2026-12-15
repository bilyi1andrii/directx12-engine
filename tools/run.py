"""Runs a benchmark series: every config of a series file, repeated in alternating order (A B, B A, ...), each run
under PresentMon (frame times) and typeperf (process memory).

usage: python tools/run.py tools/series/<name>.json [--repeats N] [--presentmon PATH]

Writes results/compare/<series>/<YYYYMMDD-HHMMSS>/series.json and <config>/<run>/{presentmon.csv, memory.csv,
presentmon.log, run.json}. run.json is written last, so a folder without it is a failed run.
"""
import argparse
import datetime
import json
import math
import os
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def nvidia_smi():
    try:
        out = subprocess.run(["nvidia-smi", "--query-gpu=name,driver_version", "--format=csv,noheader"],
                             capture_output=True, text=True, check=True).stdout
        name, driver = out.splitlines()[0].split(", ")
        return {"gpu": name, "driver": driver}
    except (OSError, subprocess.CalledProcessError, ValueError):
        return {}


def new_folder(path):
    candidate, n = path, 1
    while candidate.exists():
        n += 1
        candidate = path.with_name(f"{path.name}-{n}")
    candidate.mkdir(parents=True)
    return candidate


def wait_first_frame(csv_path, procs, timeout_s):
    deadline = time.monotonic() + timeout_s
    while time.monotonic() < deadline:
        if csv_path.exists() and csv_path.read_text(errors="ignore").count("\n") >= 2:
            return
        for name, proc in procs.items():
            if proc.poll() is not None:
                raise RuntimeError(f"{name} exited with {proc.returncode} before the first frame")
        time.sleep(0.25)
    raise RuntimeError(f"no frame within {timeout_s} s")


def start_typeperf(pid, exe_stem, out_path, seconds):
    counters = [f"\\GPU Process Memory(pid_{pid}_*)\\Dedicated Usage",
                f"\\GPU Process Memory(pid_{pid}_*)\\Shared Usage",
                f"\\Process V2({exe_stem}:{pid})\\Working Set - Private"]
    return subprocess.Popen(["typeperf", *counters, "-si", "1", "-sc", str(seconds), "-f", "CSV", "-o", str(out_path),
                             "-y"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def close(proc, timeout_s=15):
    subprocess.run(["taskkill", "/PID", str(proc.pid)], capture_output=True, check=False)
    try:
        proc.wait(timeout_s)
    except subprocess.TimeoutExpired:
        proc.kill()
        proc.wait()


def run_once(cfg, settings, run_dir, presentmon):
    run_dir.mkdir(parents=True)
    exe = ROOT / cfg["exe"]
    command = [str(exe), *(a.format(run_dir=run_dir) for a in cfg.get("args", []))]
    window_s = settings["warmup_s"] + settings["measure_s"]
    csv_path = run_dir / "presentmon.csv"
    started = datetime.datetime.now().isoformat(timespec="seconds")

    app = subprocess.Popen(command, cwd=exe.parent)
    with open(run_dir / "presentmon.log", "w", encoding="utf-8") as log:
        pm = subprocess.Popen([presentmon, "--process_id", str(app.pid), "--output_file", str(csv_path),
                               "--v2_metrics", "--no_console_stats", "--stop_existing_session",
                               "--terminate_on_proc_exit"], stdout=log, stderr=log)
    try:
        wait_first_frame(csv_path, {"app": app, "PresentMon": pm}, settings["load_timeout_s"])
        memory = start_typeperf(app.pid, exe.stem, run_dir / "memory.csv", math.ceil(window_s) + 1)
        if cfg.get("self_exit", False):
            app.wait(window_s + settings["load_timeout_s"])
            if app.returncode != 0:
                raise RuntimeError(f"app exited with {app.returncode}")
        else:
            time.sleep(window_s + 1)
            close(app)
        pm.wait(15)
        memory.wait(15)
    finally:
        for proc in (app, pm):
            if proc.poll() is None:
                proc.kill()

    (run_dir / "run.json").write_text(json.dumps(
        {"config": cfg["name"], "engine": cfg["engine"], "command": command, "started": started,
         "exit_code": app.returncode}, indent=2))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("series", type=Path)
    parser.add_argument("--repeats", type=int)
    parser.add_argument("--presentmon", default=os.environ.get("PRESENTMON", "PresentMon.exe"))
    args = parser.parse_args()

    series = json.loads(args.series.read_text())
    settings = series["settings"]
    repeats = args.repeats or settings["repeats"]
    out = new_folder(ROOT / "results" / "compare" / args.series.stem / datetime.datetime.now().strftime("%Y%m%d-%H%M%S"))
    (out / "series.json").write_text(json.dumps({"name": args.series.stem, **series, "repeats": repeats, **nvidia_smi()}, indent=2))

    configs = series["configs"]
    for rep in range(repeats):
        for cfg in configs if rep % 2 == 0 else reversed(configs):
            run_dir = out / cfg["name"] / f"{rep + 1:02d}"
            print(f"[{rep + 1}/{repeats}] {cfg['name']}", flush=True)
            try:
                run_once(cfg, settings, run_dir, args.presentmon)
            except (RuntimeError, subprocess.TimeoutExpired) as e:
                sys.exit(f"run failed: {run_dir}: {e}")
    print(out)


if __name__ == "__main__":
    main()
