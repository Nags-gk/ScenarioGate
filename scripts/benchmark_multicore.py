#!/usr/bin/env python3
"""
Multi-core benchmark script for ScenarioGate.
Executes `./build/scenariogate` with varying thread counts [1, 2, 4, 6, 8, 10],
measures latency and throughput, and prints a structured markdown report.
"""
import subprocess
import json
import os
import statistics
import sys

THREAD_COUNTS = [1, 2, 4, 6, 8, 10]
RUNS_PER_THREAD = 5
INPUT_DIR = sys.argv[1] if len(sys.argv) > 1 else "data/synthetic"
BINARY = "./build/scenariogate"
REPORT_TMP = "report_bench_tmp.json"

def check_environment():
    if not os.path.exists(BINARY):
        print(f"Error: {BINARY} not found. Please build the project first.")
        sys.exit(1)
    if not os.path.exists(INPUT_DIR) or len(os.listdir(INPUT_DIR)) == 0:
        print(f"Error: {INPUT_DIR} is empty or missing. Generating data...")
        subprocess.run(["python3", "scripts/generate_synthetic_logs.py", "--out-dir", INPUT_DIR, "--num-scenarios", "50", "--frames-per-scenario", "20000"], check=True)

def run_benchmark():
    check_environment()
    results = {}

    print(f"Running multi-core benchmark on {INPUT_DIR} ({RUNS_PER_THREAD} runs per thread count)...\n")

    for t in THREAD_COUNTS:
        times_ms = []
        throughputs = []
        total_frames = 0

        for run in range(RUNS_PER_THREAD):
            cmd = [
                BINARY,
                "--input-dir", INPUT_DIR,
                "--output", REPORT_TMP,
                "--threads", str(t)
            ]
            proc = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
            
            # Read generated JSON report for precise timing
            if os.path.exists(REPORT_TMP):
                with open(REPORT_TMP, "r") as f:
                    data = json.load(f)
                    times_ms.append(data["processing_time_ms"])
                    throughputs.append(data["throughput_records_per_sec"])
                    total_frames = data["total_frames"]
                    scenario_count = len(data.get("scenarios", []))

        avg_time = statistics.mean(times_ms)
        median_time = statistics.median(times_ms)
        min_time = min(times_ms)
        avg_throughput = statistics.mean(throughputs)

        results[t] = {
            "avg_time_ms": avg_time,
            "median_time_ms": median_time,
            "min_time_ms": min_time,
            "avg_throughput": avg_throughput,
            "total_frames": total_frames,
            "scenario_count": scenario_count
        }

    # Clean up temp report file
    if os.path.exists(REPORT_TMP):
        os.remove(REPORT_TMP)

    # Compute speedup relative to 1 thread
    base_time = results[1]["avg_time_ms"]
    
    print("## Multi-Core Performance & Scaling Results\n")
    print(f"**Dataset**: {results[1]['total_frames']:,} frames across {results[1].get('scenario_count', 50)} scenario CSV logs\n")
    print("| Threads | Mean Wall Time (ms) | Min Wall Time (ms) | Throughput (rec/sec) | Speedup | Parallel Efficiency |")
    print("|---|---|---|---|---|---|")

    for t in THREAD_COUNTS:
        t_data = results[t]
        speedup = base_time / t_data["avg_time_ms"]
        efficiency = (speedup / t) * 100.0
        rec_s_str = f"{t_data['avg_throughput']/1e6:.2f}M"
        print(f"| {t:2d} | {t_data['avg_time_ms']:8.2f} ms | {t_data['min_time_ms']:8.2f} ms | {rec_s_str:>18} | {speedup:6.2f}x | {efficiency:18.1f}% |")

if __name__ == "__main__":
    run_benchmark()
