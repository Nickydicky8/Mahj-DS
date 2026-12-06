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

import re

def option_rule(rule, option):
    """The printed rule for one -or- line: 'Any 1 or 2 suits' becomes 'Any 1 suit'
    or 'Any 2 suits' for that line; 'matching or opposite Dragon' likewise."""
    n = len(option.get("suit_groups", []))
    rule = re.sub(r"\b(\d) or (\d) suits\b", lambda m: f"{n} suit" + ("s" if n != 1 else ""), rule)
    modes = {g["value"].get("mode") for g in option["groups"]
             if g["kind"] == "dragon" and isinstance(g["value"], dict)}
    if "matching or opposite" in rule and len(modes) == 1:
        rule = rule.replace("matching or opposite", modes.pop())
    return rule

rows, lines, categories, line_category = [], [], [], []
for number, hand in enumerate(DATA["hands"], 1):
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
    # Lines as printed: a row with "-or-" is two lines, 5a and 5b.
    printed = [(hand["notation"], colours, options[0])]
    if alt and alt_colours:
        printed.append((alt[0], alt_colours, options[1] if len(options) > 1 else options[0]))
    for k, (notation, cols, opt) in enumerate(printed):
        label = str(number) + ("ab"[k] if len(printed) > 1 else "")
        rule = hand.get("printed_rule", "")
        if len(printed) > 1:
            rule = option_rule(rule, opt)
        alt_index = (opt["alternative"] if len(printed) > 1 else 255)
        if not categories or categories[-1] != hand["category"]:
            categories.append(hand["category"])
        line_category.append(len(categories) - 1)
        lines.append("    {%s, %d, %d, %d, %s, %s, %s}," % (cstr(label), number - 1, alt_index, line_category[-1],
                                                      cstr(notation), cstr(cols), cstr(rule)))

FUNCS = """const CardCatalogEntry *card_catalog_get(int index) {
    if (index < 0 || index >= CARD_CATALOG_COUNT) return 0;
    return &g_card_entries[index];
}

int card_catalog_count(void) { return CARD_CATALOG_COUNT; }

const CardLine *card_line_get(int index) {
    if (index < 0 || index >= CARD_LINE_COUNT) return 0;
    return &g_card_lines[index];
}

int card_line_count(void) { return CARD_LINE_COUNT; }

int card_category_count(void) { return CARD_CATEGORY_COUNT; }
const char *card_category_name(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_categories[k] : ""; }
int card_category_first_line(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_category_first[k] : 0; }
int card_category_line_count(int k) { return (k >= 0 && k < CARD_CATEGORY_COUNT) ? g_category_lines[k] : 0; }

/* The printed line for one card pattern (row, alternative); -1 if none. */
int card_line_find(int row, int alternative) {
    int i;
    for (i = 0; i < CARD_LINE_COUNT; ++i)
        if (g_card_lines[i].row == row &&
            (g_card_lines[i].alternative == 255 || g_card_lines[i].alternative == alternative)) return i;
    return -1;
}
"""
source = '#include "card_catalog.h"\n#include <stddef.h>\n\n'
source += "static const CardCatalogEntry g_card_entries[CARD_CATALOG_COUNT] = {\n"
source += "\n".join(rows) + "\n};\n\n"
source += "/* The card as printed, one entry per line: rows joined by -or- are two\n   lines (5a, 5b), each with its own colours and suit count. */\n"
source += "static const CardLine g_card_lines[CARD_LINE_COUNT] = {\n" + "\n".join(lines) + "\n};\n\n"
cat_first = [line_category.index(k) for k in range(len(categories))]
cat_count = [line_category.count(k) for k in range(len(categories))]
source += "/* The card's sections (2026, 2468, ...), in card order. */\n"
source += "static const char *const g_categories[CARD_CATEGORY_COUNT] = {" + ", ".join(cstr(c) for c in categories) + "};\n"
source += "static const unsigned char g_category_first[CARD_CATEGORY_COUNT] = {" + ", ".join(map(str, cat_first)) + "};\n"
source += "static const unsigned char g_category_lines[CARD_CATEGORY_COUNT] = {" + ", ".join(map(str, cat_count)) + "};\n\n"
source += FUNCS
(ROOT / "source/card_catalog.c").write_text(source, encoding="utf-8")
header = (ROOT / "source/card_catalog.h").read_text(encoding="utf-8")
header = re.sub(r"#define CARD_LINE_COUNT \d+\n", "", header)
header = re.sub(r"#define CARD_CATEGORY_COUNT \d+\n", "", header)
header = header.replace("#define CARD_CATALOG_COUNT 55\n", f"#define CARD_CATALOG_COUNT 55\n#define CARD_LINE_COUNT {len(lines)}\n#define CARD_CATEGORY_COUNT {len(categories)}\n")
(ROOT / "source/card_catalog.h").write_text(header, encoding="utf-8")
print(f"Generated {len(rows)} card catalog entries and {len(lines)} printed lines.")
