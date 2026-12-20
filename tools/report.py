"""Summarises a benchmark series: the frame times, busy times and memory of each run, and the median over each
config's runs. Writes runs.csv and summary.csv into the series folder and prints the summary.
"""
import argparse
import json
from pathlib import Path

import pandas as pd

MB = 1024 * 1024


def measured_frames(run_dir, warmup_s, measure_s):
    frames = pd.read_csv(run_dir / "presentmon.csv")
    t = frames["FrameTime"].cumsum() / 1000
    if t.iloc[-1] < warmup_s + 0.95 * measure_s:
        raise RuntimeError(f"{run_dir}: only {t.iloc[-1]:.1f} s of frames, need {warmup_s + measure_s} s")
    return frames[(t >= warmup_s) & (t < warmup_s + measure_s)]


def window_memory(run_dir, warmup_s, measure_s):
    memory = pd.read_csv(run_dir / "memory.csv").apply(pd.to_numeric, errors="coerce")
    window = memory.iloc[int(warmup_s):int(warmup_s + measure_s)]
    if window.empty:
        window = memory

    def median_mb(counter):
        return window.filter(like=counter).sum(axis=1, min_count=1).median() / MB

    return {"vram_mb": median_mb("Dedicated Usage"), "shared_mb": median_mb("Shared Usage"),
            "ram_mb": median_mb("Working Set - Private")}


def textures_mb(run_dir):
    for path in [run_dir / "textures.txt", run_dir / "run.txt"]:
        if path.exists():
            for line in path.read_text(encoding="utf-8").splitlines():
                key, _, value = line.partition(": ")
                if key == "texture_bytes":
                    return int(value) / MB
    return float("nan")


def run_figures(frames):
    frame_ms, gpu_ms = frames["FrameTime"], frames["GPUBusy"]
    return {"frame_ms": frame_ms.median(), "p95_ms": frame_ms.quantile(0.95), "p99_ms": frame_ms.quantile(0.99),
            "cpu_busy_ms": frames["CPUBusy"].median(), "gpu_busy_ms": gpu_ms.mean(),
            "gpu_util": gpu_ms.sum() / frame_ms.sum(), "present_mode": frames["PresentMode"].mode().iloc[0]}


def load(series_dir):
    series = json.loads((series_dir / "series.json").read_text())
    warmup_s, measure_s = series["settings"]["warmup_s"], series["settings"]["measure_s"]
    runs = []
    for cfg in series["configs"]:
        for run_dir in sorted(p.parent for p in (series_dir / cfg["name"]).glob("*/run.json")):
            runs.append({"config": cfg["name"], "run": run_dir.name,
                         **run_figures(measured_frames(run_dir, warmup_s, measure_s)),
                         **window_memory(run_dir, warmup_s, measure_s), "textures_mb": textures_mb(run_dir)})
    if not runs:
        raise SystemExit(f"no finished runs in {series_dir}")
    return series, pd.DataFrame(runs)


def summarise(series, runs):
    numeric = runs.drop(columns=["run", "present_mode"]).groupby("config")
    summary = numeric.median()
    summary.insert(0, "runs", numeric.size())
    summary.insert(2, "frame_ms_min", numeric["frame_ms"].min())
    summary.insert(3, "frame_ms_max", numeric["frame_ms"].max())
    summary["present_mode"] = runs.groupby("config")["present_mode"].agg(lambda m: ", ".join(sorted(set(m))))
    return summary.loc[[c["name"] for c in series["configs"] if c["name"] in summary.index]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("series_dir", type=Path, help="a series folder, e.g. results/sponza/20261220-123248")
    series_dir = parser.parse_args().series_dir

    series, runs = load(series_dir)
    summary = summarise(series, runs)
    runs.to_csv(series_dir / "runs.csv", index=False, float_format="%.4f")
    summary.to_csv(series_dir / "summary.csv", float_format="%.4f")
    with pd.option_context("display.width", 250, "display.max_columns", None):
        print(summary.round(3))


if __name__ == "__main__":
    main()
