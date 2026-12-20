"""Captures one frame of each engine with PIX and reads the GPU's hardware counters for every pass: GPU time, how
full the shader cores are (occupancy), registers per pixel-shader thread, cache hit rates and pixel-shader runs.
Writes the captures and summary.csv into results/occupancy/<time>.
"""
import argparse
import datetime
import json
import shutil
import subprocess
import tempfile
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd

import run

PIXTOOL = Path("C:/Program Files/Microsoft PIX")
COUNTERS = {
    "gpu__time_duration.sum": "gpu_ms",
    "sm__warps_active.avg.pct_of_peak_sustained_elapsed": "occupancy_pct",
    "Pixel Shader Warps Activity(%)": "ps_warps_pct",
    "tpc__average_registers_per_thread_shader_ps.ratio": "ps_registers",
    "L1TEX Cache Hit Rate(%)": "l1_hit_pct",
    "L2 Cache Hit Rate(%)": "l2_hit_pct",
    "PS Invocations": "ps_invocations",
}
PATTERNS = ["gpu__time_duration.sum", "sm__warps_active.avg.pct_of_peak_sustained_elapsed",
            "Pixel Shader Warps Activity*", "tpc__average_registers_per_thread_shader_ps.ratio",
            "L1TEX Cache Hit Rate*", "L2 Cache Hit Rate*", "PS Invocations"]
MARKER_PREFIX = "<deprecated - use pix3.h instead> "


def find_pixtool():
    found = sorted(PIXTOOL.glob("*/pixtool.exe"))
    if not found:
        raise SystemExit(f"no pixtool.exe under {PIXTOOL}")
    return found[-1]


def quoted(text):
    return f'"{text}"'


def pixtool(tool, *commands):
    command_line = " ".join([quoted(tool), "--output=quiet", *commands])
    result = subprocess.run(command_line, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        raise SystemExit(f"pixtool failed: {result.stderr.strip() or result.stdout.strip()}")


def capture(tool, cfg, out):
    scratch = out / f"{cfg['name']}-app"
    scratch.mkdir()
    exe = run.ROOT / run.expand(cfg.get("capture_exe", cfg["exe"]), scratch)
    command_line = " ".join(run.expand(a, scratch) for a in cfg.get("args", []))
    cwd = run.ROOT / run.expand(cfg["cwd"], scratch) if "cwd" in cfg else exe.parent
    wpix = out / f"{cfg['name']}.wpix"
    pixtool(tool, "launch", quoted(exe), f"--command-line={quoted(command_line)}",
            f"--working-directory={quoted(cwd)}", "take-capture", "save-capture", quoted(wpix))
    shutil.rmtree(scratch)
    return wpix


def export(tool, wpix):
    events = wpix.with_name(f"{wpix.stem}-events.csv")
    with tempfile.TemporaryDirectory() as folder:
        screenshot = Path(folder) / "frame.png"
        pixtool(tool, "open-capture", quoted(wpix), "save-screenshot", quoted(screenshot), "save-event-list",
                quoted(events), *(f"--counters={quoted(p)}" for p in PATTERNS))
        height, width = plt.imread(screenshot).shape[:2]
    return events, width * height


def passes(events, pixels):
    rows = pd.read_csv(events, skipinitialspace=True)
    names = rows["Name"].str.removeprefix(MARKER_PREFIX)
    markers = rows[rows.index.isin(rows["Parent"])].copy()
    markers["pass"] = names[markers.index]
    markers["parent"] = [names.get(p, "") if p >= 0 else "" for p in markers["Parent"]]
    summary = markers.reindex(columns=["pass", "parent", *COUNTERS]).rename(columns=COUNTERS)
    summary["gpu_ms"] /= 1e6
    summary["ps_per_pixel"] = summary["ps_invocations"] / pixels
    return summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("series", type=Path, help="a series file, e.g. tools/series/sponza.json")
    parser.add_argument("--configs", nargs="+", default=["dx12", "miniengine-matched"])
    args = parser.parse_args()

    tool = find_pixtool()
    configs = {c["name"]: c for c in json.loads(args.series.read_text())["configs"]}
    out = run.ROOT / "results" / "occupancy" / datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    out.mkdir(parents=True)
    tables = []
    for name in args.configs:
        print(f"capturing {name}", flush=True)
        events, pixels = export(tool, capture(tool, configs[name], out))
        tables.append(passes(events, pixels).assign(config=name))
    summary = pd.concat(tables).set_index(["config", "pass"])
    summary.to_csv(out / "summary.csv", float_format="%.4f")
    with pd.option_context("display.width", 250, "display.max_columns", None):
        print(summary.round(3))
    print(out)


if __name__ == "__main__":
    main()
