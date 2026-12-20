"""Runs a benchmark series: every config of a series file, repeated in alternating order (A B, B A, ...), each run
under PresentMon (frame times) and typeperf (process memory).

usage: python tools/run.py tools/series/<name>.json [--repeats N] [--presentmon PATH]

A series' exe, args, cwd and texture_dds may name environment variables (${MINIENGINE}) and the run's folder
({run_dir}). texture_dds names the folder of DDS files an engine loads its textures from; their pixel bytes go to the
run's textures.txt (engines that write it themselves get --out {run_dir}).

Writes results/compare/<series>/<YYYYMMDD-HHMMSS>/series.json and <config>/<run>/{presentmon.csv, memory.csv,
run.json}, plus what the engine writes under --out {run_dir} (moved up into <run>), and presentmon.log when PresentMon
warned about more than missing admin rights (e.g. dropped events). run.json is written last, so a folder without it
is a failed run.
"""
import argparse
import datetime
import json
import math
import os
import subprocess
import sys
import threading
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


def copy_csv(stream, csv_path, first_frame):
    with open(csv_path, "w", encoding="utf-8", newline="") as csv:
        for i, line in enumerate(stream):
            csv.write(line)
            if i == 1:
                first_frame.set()


def wait_first_frame(first_frame, procs, timeout_s):
    deadline = time.monotonic() + timeout_s
    while not first_frame.wait(0.25):
        for name, proc in procs.items():
            if proc.poll() is not None:
                raise RuntimeError(f"{name} exited with {proc.returncode} before the first frame")
        if time.monotonic() > deadline:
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


def expand(text, run_dir):
    expanded = os.path.expandvars(text)
    if "${" in expanded:
        raise RuntimeError(f"set the environment variable in '{text}'")
    return expanded.replace("{run_dir}", str(run_dir))


def write_dds_textures(folder, out_path):
    files = sorted(folder.glob("*.dds"))
    if not files:
        raise RuntimeError(f"no DDS files in '{folder}'")
    total = 0
    for path in files:
        with open(path, "rb") as dds:
            header = dds.read(148)
        if header[:4] != b"DDS ":
            raise RuntimeError(f"not a DDS file: '{path}'")
        total += path.stat().st_size - (148 if header[84:88] == b"DX10" else 128)
    out_path.write_text(f"textures: {len(files)}\ntexture_bytes: {total}\n", encoding="utf-8")


def keep_log(log):
    raw = log.read_bytes() if log.exists() else b""
    text = raw.decode("utf-16") if raw.startswith(b"\xff\xfe") else raw.decode("utf-8", errors="replace")
    text = "\n".join(line.rstrip() for line in text.splitlines() if line.strip())
    if "requires elevated privilege" in text:
        text = text.split("--terminate_on_proc_exit.", 1)[-1]
    if text.strip():
        log.write_text(text.lstrip(), encoding="utf-8")
        print(f"  warning: PresentMon: {text.strip().splitlines()[0]}", flush=True)
    elif log.exists():
        log.unlink()


def flatten(run_dir):
    for path in sorted(p for p in run_dir.rglob("*") if p.is_file() and p.parent != run_dir):
        path.replace(run_dir / path.name)
    for folder in sorted((p for p in run_dir.rglob("*") if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
        folder.rmdir()


def run_once(cfg, settings, run_dir, presentmon):
    run_dir.mkdir(parents=True)
    if "texture_dds" in cfg:
        write_dds_textures(ROOT / expand(cfg["texture_dds"], run_dir), run_dir / "textures.txt")
    exe = ROOT / expand(cfg["exe"], run_dir)
    command = [str(exe), *(expand(a, run_dir) for a in cfg.get("args", []))]
    cwd = ROOT / expand(cfg["cwd"], run_dir) if "cwd" in cfg else exe.parent
    window_s = settings["warmup_s"] + settings["measure_s"]
    started = datetime.datetime.now().isoformat(timespec="seconds")

    app = subprocess.Popen(command, cwd=cwd)
    with open(run_dir / "presentmon.log", "w", encoding="utf-8") as log:
        pm = subprocess.Popen([presentmon, "--process_id", str(app.pid), "--output_stdout", "--v2_metrics",
                               "--no_console_stats", "--stop_existing_session", "--set_circular_buffer_size", "65536"],
                              stdout=subprocess.PIPE, stderr=log, text=True)
    first_frame = threading.Event()
    copier = threading.Thread(target=copy_csv, args=(pm.stdout, run_dir / "presentmon.csv", first_frame))
    copier.start()
    try:
        wait_first_frame(first_frame, {"app": app, "PresentMon": pm}, settings["load_timeout_s"])
        memory = start_typeperf(app.pid, exe.stem, run_dir / "memory.csv", math.ceil(window_s) + 1)
        if cfg.get("self_exit", False):
            app.wait(window_s + settings["load_timeout_s"])
            if app.returncode != 0:
                raise RuntimeError(f"app exited with {app.returncode}")
        else:
            time.sleep(window_s + 1)
            close(app)
        subprocess.run([presentmon, "--terminate_existing_session"], capture_output=True, check=False)
        pm.wait(15)
        memory.wait(15)
    finally:
        for proc in (app, pm):
            if proc.poll() is None:
                proc.kill()
        copier.join()
        keep_log(run_dir / "presentmon.log")

    flatten(run_dir)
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
