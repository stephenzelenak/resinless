#!/usr/bin/env python3
"""Update characters.json from the public genshin-db API.

Each character's element, weapon type, rarity, level-90 base HP/ATK/DEF and
ascension stat come from the API. "modifiers" are curated by hand, so they are
carried over from the existing file by character id; new characters get none.

Run with --dry-run first to see what would change.
Only Python's standard library is required.
"""

from __future__ import annotations

import argparse
import json
import math
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import date
from pathlib import Path
from typing import Any

from genshin_db import (
    API_ROOT,
    RESOURCES_DIR,
    WEAPON_TYPES,
    ImportErrorWithContext,
    display_number,
    get_json,
    report_changes,
    slugify,
    write_atomically,
)

ELEMENTS = {
    "ELEMENT_PYRO": "pyro",
    "ELEMENT_HYDRO": "hydro",
    "ELEMENT_ELECTRO": "electro",
    "ELEMENT_CRYO": "cryo",
    "ELEMENT_ANEMO": "anemo",
    "ELEMENT_GEO": "geo",
    "ELEMENT_DENDRO": "dendro",
    "ELEMENT_NONE": "none",  # Traveler and Manekin(a): element is chosen in-game
}

# True means genshin-db reports the value as a ratio (0.242), so the JSON
# should store it as percentage points (24.2). Elemental Mastery is absolute.
ASCENSION_STATS = {
    "FIGHT_PROP_ATTACK_PERCENT": ("atk_percent", True),
    "FIGHT_PROP_HP_PERCENT": ("hp_percent", True),
    "FIGHT_PROP_DEFENSE_PERCENT": ("def_percent", True),
    "FIGHT_PROP_CRITICAL": ("crit_rate", True),
    "FIGHT_PROP_CRITICAL_HURT": ("crit_dmg", True),
    "FIGHT_PROP_CHARGE_EFFICIENCY": ("energy_recharge", True),
    "FIGHT_PROP_ELEMENT_MASTERY": ("elemental_mastery", False),
    "FIGHT_PROP_HEAL_ADD": ("healing_bonus", True),
    "FIGHT_PROP_PHYSICAL_ADD_HURT": ("physical_dmg", True),
    "FIGHT_PROP_FIRE_ADD_HURT": ("pyro_dmg", True),
    "FIGHT_PROP_WATER_ADD_HURT": ("hydro_dmg", True),
    "FIGHT_PROP_ELEC_ADD_HURT": ("electro_dmg", True),
    "FIGHT_PROP_ICE_ADD_HURT": ("cryo_dmg", True),
    "FIGHT_PROP_WIND_ADD_HURT": ("anemo_dmg", True),
    "FIGHT_PROP_ROCK_ADD_HURT": ("geo_dmg", True),
    "FIGHT_PROP_GRASS_ADD_HURT": ("dendro_dmg", True),
}

# The API's level-90 crit values include the base 5% CRIT Rate and 50% CRIT DMG
# every character has (it reports 0.242 for a 19.2% CRIT Rate ascension). The
# simulator adds those bases itself (defaults.base_combat_stats), so subtract
# them here to store only the ascension bonus. Energy Recharge is reported
# without its 100% base, so it needs no adjustment.
INCLUDED_BASE = {
    "crit_rate": 5,
    "crit_dmg": 50,
}

DEFAULT_PATH = RESOURCES_DIR / "characters.json"


def convert_character(metadata: dict[str, Any], stats: dict[str, Any]) -> dict[str, Any]:
    name = metadata["name"]
    raw_element = metadata["elementType"]
    raw_weapon = metadata["weaponType"]
    raw_ascension = metadata["substatType"]

    if raw_element not in ELEMENTS:
        raise ImportErrorWithContext(f"{name}: unknown element {raw_element!r}")
    if raw_weapon not in WEAPON_TYPES:
        raise ImportErrorWithContext(f"{name}: unknown weapon type {raw_weapon!r}")
    if raw_ascension not in ASCENSION_STATS:
        raise ImportErrorWithContext(f"{name}: unknown ascension stat {raw_ascension!r}")

    for field in ("hp", "attack", "defense", "specialized"):
        if field not in stats:
            raise ImportErrorWithContext(f"{name}: level-90 {field} is missing")

    ascension_name, is_percentage = ASCENSION_STATS[raw_ascension]
    ascension_value = stats["specialized"] * 100 if is_percentage else stats["specialized"]
    ascension_value -= INCLUDED_BASE.get(ascension_name, 0)

    return {
        "id": slugify(name),
        "name": name,
        "element": ELEMENTS[raw_element],
        "weapon_type": WEAPON_TYPES[raw_weapon],
        "rarity": metadata["rarity"],
        "base_stats": {
            "hp": math.floor(stats["hp"] + 0.5),
            "atk": math.floor(stats["attack"] + 0.5),
            "def": math.floor(stats["defense"] + 0.5),
        },
        "ascension_stat": {
            "stat": ascension_name,
            "value": display_number(ascension_value),
        },
        "modifiers": [],
    }


def fetch_all_metadata() -> list[dict[str, Any]]:
    result = get_json(
        "characters",
        {
            "query": "names",
            "matchCategories": "true",
            "verboseCategories": "true",
            "resultLanguage": "english",
        },
    )
    if not isinstance(result, list):
        raise ImportErrorWithContext("character-list endpoint did not return a JSON array")
    return result


def fetch_level_90_stats(name: str) -> dict[str, Any]:
    result = get_json("stats", {"folder": "characters", "query": name, "level": 90})
    if not isinstance(result, dict):
        raise ImportErrorWithContext(f"{name}: stats endpoint did not return an object")
    return result


def generate(existing: list[dict[str, Any]], max_workers: int) -> list[dict[str, Any]]:
    metadata = fetch_all_metadata()

    stats_by_name: dict[str, dict[str, Any]] = {}
    with ThreadPoolExecutor(max_workers=max_workers) as pool:
        futures = {
            pool.submit(fetch_level_90_stats, character["name"]): character["name"]
            for character in metadata
        }
        for completed, future in enumerate(as_completed(futures), 1):
            name = futures[future]
            try:
                stats_by_name[name] = future.result()
            except Exception as error:
                raise ImportErrorWithContext(f"failed while importing {name}: {error}") from error
            print(f"\rFetched {completed}/{len(futures)} characters", end="", file=sys.stderr)
    print(file=sys.stderr)

    characters = [convert_character(item, stats_by_name[item["name"]]) for item in metadata]

    ids = [character["id"] for character in characters]
    duplicates = sorted({i for i in ids if ids.count(i) > 1})
    if duplicates:
        raise ImportErrorWithContext(f"duplicate generated character IDs: {duplicates}")

    modifiers_by_id = {character["id"]: character["modifiers"] for character in existing}
    for character in characters:
        character["modifiers"] = modifiers_by_id.get(character["id"], [])

    # A character dropped by the API would take its hand-written modifiers with it.
    lost = sorted(i for i, modifiers in modifiers_by_id.items() if modifiers and i not in ids)
    if lost:
        raise ImportErrorWithContext(f"characters with modifiers are missing from the API: {lost}")

    characters.sort(key=lambda character: character["id"])
    return characters


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-o", "--output", type=Path, default=DEFAULT_PATH)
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
        data = json.loads(args.output.read_text(encoding="utf-8"))
        characters = generate(data["characters"], args.jobs)
        changes = report_changes(data["characters"], characters)
        if args.dry_run or changes == 0:
            return 0

        data["characters"] = characters
        metadata = data["metadata"]
        metadata.pop("source_package", None)
        metadata.pop("source_package_version", None)
        metadata["source_api"] = API_ROOT
        metadata["generated_at"] = date.today().isoformat()
        metadata["character_count"] = len(characters)
        write_atomically(args.output, data)
    except (OSError, ImportErrorWithContext, KeyError, TypeError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    print(f"Wrote {len(characters)} characters to {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
