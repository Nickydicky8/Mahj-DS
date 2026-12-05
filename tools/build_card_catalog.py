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

# ---- printed suit colours -------------------------------------------------
# The card prints each hand in up to three colours: groups in the same colour
# share a suit, different colours are different suits, and Dragons are printed
# in the colour of the suit they match. For every character of a notation this
# works out a colour code from the structured pattern:
#   '1' suit A (green on the card)  '2' suit B (red)  '3' suit C (blue)
#   '0' no suit (Flowers, Winds, White Dragon zero, any Dragon)  ' ' space
SUIT_CODE = {"A": "1", "B": "2", "C": "3"}
NOTATION_CHARS = set("0123456789FNEWSD ")

def eval_value(value, env):
    if isinstance(value, int):
        return value
    total = 0
    for part in str(value).split("+"):
        part = part.strip()
        total += int(part) if part.isdigit() else env[part]
    return total

def colour_string(option, notation):
    groups = option["groups"]
    digits = sorted(c for c in notation if c in "123456789")
    names = list(option.get("variables", {}))
    domains = [option["variables"][n] for n in names]
    def number_values(env):
        out = []
        for g in groups:
            if g["kind"] == "number":
                out += [eval_value(g["value"], env)] * g["count"]
        return out
    env = None
    import itertools
    for combo in itertools.product(*domains) if names else [()]:
        trial = dict(zip(names, combo))
        if sorted(str(v) for v in number_values(trial)) == digits:
            env = trial
            break
    if env is None:
        raise SystemExit(f"cannot colour notation {notation!r}")
    used_suits = option.get("suit_groups", [])
    units = []      # [kind, display, colour, used]
    for g in groups:
        k = g["kind"]
        if k == "number":
            unit = ("number", str(eval_value(g["value"], env)), SUIT_CODE[g["suit_group"]])
        elif k == "zero":
            unit = ("zero", "0", "0")
        elif k == "flower":
            unit = ("flower", "F", "0")
        elif k == "wind":
            unit = ("wind", None, "0")
        else:
            rule = g["value"]
            colour = "0"
            if isinstance(rule, dict):
                if rule.get("mode") == "matching" and rule.get("suit_group"):
                    colour = SUIT_CODE[rule["suit_group"]]
                elif rule.get("mode") == "opposite" and rule.get("suit_group"):
                    others = [x for x in "ABC" if x not in used_suits] or [x for x in "ABC" if x != rule["suit_group"]]
                    colour = SUIT_CODE[others[0]]
            elif rule == 1:      # Red Dragon
                colour = "2"
            elif rule == 2:      # Green Dragon
                colour = "1"
            unit = ("dragon", "D", colour)
        units += [list(unit) + [False] for _ in range(g["count"])]
    out = []
    for ch in notation:
        if ch == " ":
            out.append(" ")
            continue
        for u in units:
            if u[3]:
                continue
            if (ch in "123456789" and u[0] == "number" and u[1] == ch) or \
               (ch == "0" and u[0] == "zero") or (ch == "F" and u[0] == "flower") or \
               (ch in "NEWS" and u[0] == "wind") or (ch == "D" and u[0] == "dragon"):
                u[3] = True
                out.append(u[2])
                break
        else:
            raise SystemExit(f"no tile for {ch!r} in {notation!r}")
    return "".join(out)

def is_notation(text):
    return bool(text) and set(text) <= NOTATION_CHARS

rows = []
for hand in DATA["hands"]:
    alt = hand.get("alternatives", [])
    status = hand.get("transcription_status", "transcribed")
    semantics_verified = 1 if status in ("user_verified", "user_verified_semantics") else 0
    options = sorted(hand["pattern_options"], key=lambda o: o["alternative"])
    colours = colour_string(options[0], hand["notation"])
    alt_colours = None
    if alt and is_notation(alt[0]):
        alt_colours = colour_string(options[1] if len(options) > 1 else options[0], alt[0])
    rows.append(
        "    {%s, %s, %s, %s, %s, %s, %s, %d, %d, %d}," % (
            cstr(hand["id"]), cstr(hand["category"]), cstr(hand["notation"]),
            cstr(alt[0]) if alt else "NULL", cstr(hand.get("printed_rule", "")),
            cstr(colours), cstr(alt_colours), hand["value"],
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
