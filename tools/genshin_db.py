"""Shared helpers for the scripts that import game data from the genshin-db API.

Only Python's standard library is required.
"""

from __future__ import annotations

import json
import os
import re
import time
import unicodedata
from decimal import ROUND_HALF_UP, Decimal
from pathlib import Path
from typing import Any
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import Request, urlopen

API_ROOT = "https://genshin-db-api.vercel.app/api/v5"
RESOURCES_DIR = Path(__file__).resolve().parent.parent / "resources"

WEAPON_TYPES = {
    "WEAPON_SWORD_ONE_HAND": "sword",
    "WEAPON_CLAYMORE": "claymore",
    "WEAPON_POLE": "polearm",
    "WEAPON_CATALYST": "catalyst",
    "WEAPON_BOW": "bow",
}


class ImportErrorWithContext(RuntimeError):
    """An error that identifies the item or API operation that failed."""


def get_json(path: str, params: dict[str, object], retries: int = 4) -> Any:
    url = f"{API_ROOT}/{path}?{urlencode(params)}"
    request = Request(url, headers={"User-Agent": "genshin-buildcraft-data-importer/1.0"})

    for attempt in range(retries):
        try:
            with urlopen(request, timeout=45) as response:
                return json.load(response)
        except (HTTPError, URLError, TimeoutError, json.JSONDecodeError) as error:
            if attempt == retries - 1:
                raise ImportErrorWithContext(f"GET {url} failed: {error}") from error
            time.sleep(2**attempt)

    raise AssertionError("retry loop terminated unexpectedly")


def slugify(name: str) -> str:
    # Drop apostrophes (straight ' and curly ’) entirely so possessives slug as
    # "wolfs_gravestone", not "wolf_s_gravestone". ascii-encode already silently
    # drops the curly form; handling both here makes the rule independent of which
    # one the API happens to return. Remaining punctuation/spaces collapse to "_".
    deapostrophized = name.replace("'", "").replace("’", "")
    ascii_name = unicodedata.normalize("NFKD", deapostrophized).encode("ascii", "ignore").decode()
    return re.sub(r"_+", "_", re.sub(r"[^a-z0-9]+", "_", ascii_name.lower())).strip("_")


def display_number(value: float) -> int | float:
    """Round API scaling noise while keeping meaningful tenths.

    Rounds half up, like the game's display. round() works on the binary value,
    so 22.15 (stored as 22.1499999...) becomes 22.1 instead of 22.2; rounding the
    shortest decimal form, repr(), avoids that.
    """
    rounded = float(Decimal(repr(value)).quantize(Decimal("0.1"), ROUND_HALF_UP))
    return int(rounded) if rounded.is_integer() else rounded


def write_atomically(path: Path, data: dict[str, Any]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix(path.suffix + ".tmp")
    with temporary.open("w", encoding="utf-8", newline="\n") as output:
        json.dump(data, output, ensure_ascii=False, indent=4)
        output.write("\n")
    os.replace(temporary, path)


def read_existing(path: Path, key: str) -> list[dict[str, Any]]:
    """Return the item list stored under `key` in `path`, or [] if the file doesn't exist."""
    if not path.exists():
        return []
    return json.loads(path.read_text(encoding="utf-8"))[key]


def report_changes(old: list[dict[str, Any]], new: list[dict[str, Any]]) -> int:
    """Print the items added, removed, and changed between two lists keyed by "id".

    Returns the number of items that differ.
    """
    old_by_id = {item["id"]: item for item in old}
    new_by_id = {item["id"]: item for item in new}

    added = sorted(new_by_id.keys() - old_by_id.keys())
    removed = sorted(old_by_id.keys() - new_by_id.keys())
    changed = sorted(i for i in new_by_id.keys() & old_by_id.keys() if old_by_id[i] != new_by_id[i])

    for item_id in added:
        print(f"+ {item_id}")
    for item_id in removed:
        print(f"- {item_id}")
    for item_id in changed:
        print(f"~ {item_id}")
        before, after = old_by_id[item_id], new_by_id[item_id]
        for field in [*before, *(f for f in after if f not in before)]:
            if before.get(field) != after.get(field):
                print(f"    {field}: {json.dumps(before.get(field))} -> {json.dumps(after.get(field))}")

    print(f"{len(added)} added, {len(removed)} removed, {len(changed)} changed")
    return len(added) + len(removed) + len(changed)
