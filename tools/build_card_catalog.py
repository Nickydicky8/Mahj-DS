#!/usr/bin/env python3
"""Generate the compact C card catalog from cards/2026.json."""
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parent.parent
DATA = json.loads((ROOT / "cards/2026.json").read_text(encoding="utf-8"))

def cstr(value):
    if value is None:
        return "NULL"
    return '"' + str(value).replace("\\", "\\\\").replace('"', '\\"') + '"'

rows = []
for hand in DATA["hands"]:
    alt = hand.get("alternatives", [])
    status = hand.get("transcription_status", "transcribed")
    semantics_verified = 1 if status in ("user_verified", "user_verified_semantics") else 0
    rows.append(
        "    {%s, %s, %s, %s, %s, %d, %d, %d}," % (
            cstr(hand["id"]), cstr(hand["category"]), cstr(hand["notation"]),
            cstr(alt[0]) if alt else "NULL", cstr(hand.get("printed_rule", "")), hand["value"],
            1 if hand["exposure"] == "concealed" else 0, semantics_verified
        )
    )
source = '#include "card_catalog.h"\n#include <stddef.h>\n\n'
source += "static const CardCatalogEntry g_card_entries[CARD_CATALOG_COUNT] = {\n"
source += "\n".join(rows) + "\n};\n\n"
source += '''const CardCatalogEntry *card_catalog_get(int index) {
    if (index < 0 || index >= CARD_CATALOG_COUNT) return 0;
    return &g_card_entries[index];
}

int card_catalog_count(void) { return CARD_CATALOG_COUNT; }
'''
(ROOT / "source/card_catalog.c").write_text(source, encoding="utf-8")
print(f"Generated {len(rows)} card catalog entries.")
