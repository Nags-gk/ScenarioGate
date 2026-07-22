#!/usr/bin/env python3
"""Generates synthetic AV scenario telemetry CSVs for ScenarioGate.

This is fixture/benchmark data only — no real vehicle, sensor, or
collision data is used or represented here. Each scenario simulates
an ego vehicle and one obstacle over a fixed timestep, with injected
hazard windows and a perception stack whose detection behavior is
randomized around configurable precision/recall targets.
"""
import argparse
import csv
import os
import random


def generate_scenario(path, num_frames, seed, target_recall=0.9, target_fpr=0.03,
                       hazard_probability=0.15, dt_ms=50):
    rng = random.Random(seed)
    ego_x, ego_y, ego_speed = 0.0, 0.0, rng.uniform(8, 20)
    obstacle_x = rng.uniform(30, 80)
    obstacle_y = rng.uniform(-3, 3)
    obstacle_speed = rng.uniform(-12, 0)  # negative => closing on ego

    with open(path, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([
            "frame_id", "timestamp_ms", "ego_x", "ego_y", "ego_speed_mps",
            "obstacle_x", "obstacle_y", "obstacle_speed_mps", "detected", "ground_truth"
        ])

        in_hazard = False
        for i in range(num_frames):
            t_ms = i * dt_ms
            ego_x += ego_speed * (dt_ms / 1000.0)
            obstacle_x += obstacle_speed * (dt_ms / 1000.0)

            distance = abs(obstacle_x - ego_x)
            if not in_hazard and distance < 25 and rng.random() < hazard_probability:
                in_hazard = True
                hazard_len = rng.randint(5, 20)
                hazard_remaining = hazard_len
            ground_truth = 0
            if in_hazard:
                ground_truth = 1
                hazard_remaining -= 1
                if hazard_remaining <= 0:
                    in_hazard = False

            if ground_truth:
                detected = 1 if rng.random() < target_recall else 0
            else:
                detected = 1 if rng.random() < target_fpr else 0

            writer.writerow([
                i, t_ms,
                round(ego_x, 3), round(ego_y, 3), round(ego_speed, 3),
                round(obstacle_x, 3), round(obstacle_y, 3), round(obstacle_speed, 3),
                detected, ground_truth,
            ])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out-dir", default="data/synthetic")
    ap.add_argument("--num-scenarios", type=int, default=50)
    ap.add_argument("--frames-per-scenario", type=int, default=20000)
    ap.add_argument("--seed", type=int, default=42)
    args = ap.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    for s in range(args.num_scenarios):
        path = os.path.join(args.out_dir, f"scenario_{s:04d}.csv")
        generate_scenario(path, args.frames_per_scenario, seed=args.seed + s)
    total = args.num_scenarios * args.frames_per_scenario
    print(f"Wrote {args.num_scenarios} scenario logs "
          f"({total:,} total frames) to {args.out_dir}")


if __name__ == "__main__":
    main()
