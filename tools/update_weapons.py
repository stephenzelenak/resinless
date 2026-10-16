#!/usr/bin/env python3
"""Generate weapons.json from the public genshin-db API.

The output contains each weapon's maximum-level base ATK and secondary stat.
Only Python's standard library is required.
"""

from __future__ import annotations

import argparse
import json
import math
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from typing import Any

from genshin_db import (
    RESOURCES_DIR,
    WEAPON_TYPES,
    ImportErrorWithContext,
    display_number,
    get_json,
    read_existing,
    report_changes,
    slugify,
    write_atomically,
)

# True means genshin-db reports the value as a ratio (0.441), so the JSON
# should store it as percentage points (44.1). Elemental Mastery is absolute.
SECONDARY_STATS = {
    "FIGHT_PROP_ATTACK_PERCENT": ("atk_percent", True),
    "FIGHT_PROP_HP_PERCENT": ("hp_percent", True),
    "FIGHT_PROP_DEFENSE_PERCENT": ("def_percent", True),
    "FIGHT_PROP_CRITICAL": ("crit_rate", True),
    "FIGHT_PROP_CRITICAL_HURT": ("crit_dmg", True),
    "FIGHT_PROP_CHARGE_EFFICIENCY": ("energy_recharge", True),
    "FIGHT_PROP_ELEMENT_MASTERY": ("elemental_mastery", False),
    "FIGHT_PROP_PHYSICAL_ADD_HURT": ("physical_dmg", True),
}

# These are temporary equipment used only during quests, not weapons that can
# be owned and selected for a character build. genshin-db contains multiple
# internal variants with the same English display name.
EXCLUDED_WEAPON_NAMES = {
    "Prized Isshin Blade",
}


def convert_weapon(metadata: dict[str, Any], stats: dict[str, Any]) -> dict[str, Any]:
    name = metadata["name"]
    raw_type = metadata["weaponType"]
    raw_secondary = metadata.get("mainStatType")

    if raw_type not in WEAPON_TYPES:
        raise ImportErrorWithContext(f"{name}: unknown weapon type {raw_type!r}")

    if raw_secondary is None:
        secondary_name = None
        secondary_value: int | float | None = None
    else:
        if raw_secondary not in SECONDARY_STATS:
            raise ImportErrorWithContext(
                f"{name}: unknown secondary stat type {raw_secondary!r}"
            )
        secondary_name, is_percentage = SECONDARY_STATS[raw_secondary]
        specialized = stats.get("specialized")
        if specialized is None:
            raise ImportErrorWithContext(f"{name}: level-90 secondary stat is missing")
        secondary_value = (
            display_number(specialized * 100)
            if is_percentage
            else math.floor(specialized)  # EM is an integer in-game; truncate API noise (264.6144 -> 264)
        )

    attack = stats.get("attack")
    if attack is None:
        raise ImportErrorWithContext(f"{name}: level-90 base ATK is missing")

    return {
        "name": name,
        "id": slugify(name),
        "type": WEAPON_TYPES[raw_type],
        "rarity": metadata["rarity"],
        "base_atk": math.floor(attack + 0.5),
        "secondary_stat": secondary_name,
        "secondary_stat_value": secondary_value,
    }


def fetch_all_metadata() -> list[dict[str, Any]]:
    result = get_json(
        "weapons",
        {
            "query": "names",
            "matchCategories": "true",
            "verboseCategories": "true",
            "resultLanguage": "english",
        },
    )
    if not isinstance(result, list):
        raise ImportErrorWithContext("weapon-list endpoint did not return a JSON array")
    return result


def fetch_max_level_stats(name: str) -> dict[str, Any]:
    result = get_json(
        "stats",
        {"folder": "weapons", "query": name},
    )
    if not isinstance(result, dict):
        raise ImportErrorWithContext(f"{name}: stats endpoint did not return an object")

    # Without a level parameter, the API returns a map containing every valid
    # level. Selecting the largest (level, ascension) pair handles the level-70
    # cap on 1- and 2-star weapons as well as the level-90 cap on higher rarities.
    candidates = [value for value in result.values() if isinstance(value, dict)]
    candidates = [value for value in candidates if "level" in value and "attack" in value]
    if not candidates:
        raise ImportErrorWithContext(f"{name}: stats endpoint returned no level data")

    return max(
        candidates,
        key=lambda value: (int(value["level"]), int(value.get("ascension", 0))),
    )


def generate(max_workers: int) -> dict[str, Any]:
    metadata = fetch_all_metadata()
    excluded = [item for item in metadata if item["name"] in EXCLUDED_WEAPON_NAMES]
    metadata = [item for item in metadata if item["name"] not in EXCLUDED_WEAPON_NAMES]
    if excluded:
        print(
            f"Skipping {len(excluded)} quest-only weapon variants: "
            + ", ".join(sorted({item["name"] for item in excluded})),
            file=sys.stderr,
        )

    stats_by_name: dict[str, dict[str, Any]] = {}

    with ThreadPoolExecutor(max_workers=max_workers) as pool:
        futures = {
            pool.submit(fetch_max_level_stats, weapon["name"]): weapon["name"]
            for weapon in metadata
        }
        for completed, future in enumerate(as_completed(futures), 1):
            name = futures[future]
            try:
                stats_by_name[name] = future.result()
            except Exception as error:
                raise ImportErrorWithContext(f"failed while importing {name}: {error}") from error
            print(f"\rFetched {completed}/{len(futures)} weapons", end="", file=sys.stderr)
    print(file=sys.stderr)

    weapons = [convert_weapon(item, stats_by_name[item["name"]]) for item in metadata]

    sources_by_id: dict[str, list[dict[str, Any]]] = {}
    for source, weapon in zip(metadata, weapons):
        sources_by_id.setdefault(weapon["id"], []).append(
            {"name": source["name"], "game_id": source.get("id")}
        )
    collisions = {
        weapon_id: sources
        for weapon_id, sources in sources_by_id.items()
        if len(sources) > 1
    }
    if collisions:
        raise ImportErrorWithContext(
            "duplicate generated weapon IDs: "
            + json.dumps(collisions, ensure_ascii=False, sort_keys=True)
        )

    weapons.sort(key=lambda weapon: (weapon["type"], -weapon["rarity"], weapon["name"]))

    return {"schema_version": 1, "weapons": weapons}


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-o", "--output", type=Path, default=RESOURCES_DIR / "weapons.json")
    parser.add_argument(
        "-j", "--jobs", type=int, default=8, help="simultaneous API requests (default: 8)"
    )
    parser.add_argument("--dry-run", action="store_true", help="report changes only, don't write")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    if args.jobs < 1:
        print("error: --jobs must be at least 1", file=sys.stderr)
        return 2

    try:
        data = generate(args.jobs)
        changes = report_changes(read_existing(args.output, "weapons"), data["weapons"])
        if args.dry_run or changes == 0:
            return 0
        write_atomically(args.output, data)
    except (ImportErrorWithContext, KeyError, TypeError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    print(f"Wrote {len(data['weapons'])} weapons to {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
