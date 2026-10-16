#!/usr/bin/env python3
"""Seed a default set_plan on every build in builds.json that lacks one.

The default plan is {farm_set: 4}. Builds that already have a set_plan are
left untouched, so hand-edited plans (2pc+2pc etc.) survive re-runs. Run
this after adding new builds, then hand-fix the exceptions and run ctest
(build_data_test checks set ids and piece counts).

Usage: python tools/seed_set_plans.py [--dry-run]
"""

import argparse
import json
from pathlib import Path

BUILDS_PATH = Path(__file__).resolve().parent.parent / "resources" / "builds.json"


def seed(build: dict) -> bool:
    if "set_plan" in build:
        return False
    # Rebuild the dict so set_plan lands right before farm_set, matching the
    # key order of the existing hand-written entries.
    items = list(build.items())
    idx = next(i for i, (k, _) in enumerate(items) if k == "farm_set")
    items.insert(idx, ("set_plan", {build["farm_set"]: 4}))
    build.clear()
    build.update(items)
    return True


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--dry-run", action="store_true", help="report only, don't write")
    args = parser.parse_args()

    data = json.loads(BUILDS_PATH.read_text(encoding="utf-8"))
    seeded = [f'{b["character_id"]}/{b["name"]}' for b in data["builds"] if seed(b)]

    for label in seeded:
        print(f"seeded {label}")
    print(f"{len(seeded)} of {len(data['builds'])} builds seeded")

    if not args.dry_run:
        BUILDS_PATH.write_text(json.dumps(data, indent=4) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
