"""Summarises a series written by tools/run.py. Per run: the frames between warmup_s and warmup_s + measure_s after
the first frame, the median of the memory samples (one a second from the first frame) in the same window, and the
texture bytes from the run's textures.txt or our bench's run.txt (none: "-"); per config:
the median over its runs of each run's figures. Writes runs.csv and summary.csv into the series folder and prints
the summary as a Markdown table. tools/figures.py draws the figures.

usage: python tools/report.py results/compare/<series>/<timestamp>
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
    total = lambda name: window.filter(like=name).sum(axis=1, min_count=1).median() / MB
    return {"vram_mb": total("Dedicated Usage"), "shared_mb": total("Shared Usage"),
            "ram_mb": total("Working Set - Private")}


def textures_mb(run_dir):
    for path in [run_dir / "textures.txt", run_dir / "run.txt"]:
        if path.exists():
            for line in path.read_text(encoding="utf-8").splitlines():
                key, _, value = line.partition(": ")
                if key == "texture_bytes":
                    return int(value) / MB
    return float("nan")


def run_figures(frames):
    ft = frames["FrameTime"]
    return {"frame_ms": ft.median(), "frame_mean_ms": ft.mean(), "p95_ms": ft.quantile(0.95), "p99_ms": ft.quantile(0.99),
            "cpu_busy_ms": frames["CPUBusy"].median(), "gpu_busy_ms": frames["GPUBusy"].mean(),
            "gpu_busy_median_ms": frames["GPUBusy"].median(),
            "gpu_util": frames["GPUBusy"].sum() / ft.sum(), "latency_ms": frames["DisplayLatency"].median(),
            "present_mode": frames["PresentMode"].mode().iloc[0]}


def load(series_dir):
    series = json.loads((series_dir / "series.json").read_text())
    warmup_s, measure_s = series["settings"]["warmup_s"], series["settings"]["measure_s"]
    runs = []
    for cfg in series["configs"]:
        for run_dir in sorted((series_dir / cfg["name"]).glob("*/run.json")):
            run_dir = run_dir.parent
            f = measured_frames(run_dir, warmup_s, measure_s)
            runs.append({"config": cfg["name"], "run": run_dir.name, **run_figures(f), **window_memory(run_dir, warmup_s, measure_s),
                         "textures_mb": textures_mb(run_dir)})
    return series, pd.DataFrame(runs)


def summarise(runs, order):
    numeric = runs.drop(columns=["run", "present_mode"]).groupby("config")
    summary = numeric.median()
    summary.insert(0, "runs", numeric.size())
    summary.insert(2, "frame_ms_min", numeric["frame_ms"].min())
    summary.insert(3, "frame_ms_max", numeric["frame_ms"].max())
    summary["fps"] = 1000 / summary["frame_ms"]
    summary["present_mode"] = runs.groupby("config")["present_mode"].agg(lambda m: ", ".join(sorted(set(m))))
    return summary.loc[order]


def markdown(summary, series):
    header = ("| config | runs | frame ms (range) | frame ms (mean) | p95 ms | p99 ms | FPS | CPU busy ms "
              "| GPU busy ms (mean) | GPU busy ms (median) | GPU util "
              "| display latency ms | VRAM MB | shared MB | RAM MB | textures MB | present mode |")
    lines = [f"# {series['name']}", "", f"{series.get('gpu', '')} {series.get('driver', '')}; "
             f"{series['repeats']} repeats; warm-up {series['settings']['warmup_s']} s, "
             f"measured {series['settings']['measure_s']} s; medians over runs", "", header,
             "|" + "---|" * (header.count("|") - 1)]
    for name, r in summary.iterrows():
        lines.append(f"| {name} | {r.runs} | {r.frame_ms:.3f} ({r.frame_ms_min:.3f}-{r.frame_ms_max:.3f}) "
                     f"| {r.frame_mean_ms:.3f} | {r.p95_ms:.3f} | {r.p99_ms:.3f} | {r.fps:.0f} | {r.cpu_busy_ms:.3f} "
                     f"| {r.gpu_busy_ms:.3f} | {r.gpu_busy_median_ms:.3f} "
                     f"| {r.gpu_util:.0%} | {r.latency_ms:.2f} | {r.vram_mb:.0f} | {r.shared_mb:.0f} "
                     f"| {r.ram_mb:.0f} | {'-' if pd.isna(r.textures_mb) else f'{r.textures_mb:.1f}'} "
                     f"| {r.present_mode} |")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("series_dir", type=Path)
    series_dir = parser.parse_args().series_dir

    series, runs = load(series_dir)
    order = [c["name"] for c in series["configs"] if c["name"] in set(runs["config"])]
    summary = summarise(runs, order)
    runs.to_csv(series_dir / "runs.csv", index=False, float_format="%.4f")
    summary.to_csv(series_dir / "summary.csv", float_format="%.4f")
    print(markdown(summary, series))


if __name__ == "__main__":
    main()
