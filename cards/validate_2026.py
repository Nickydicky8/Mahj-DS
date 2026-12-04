#!/usr/bin/env python3
"""Validate the 2026 card data and the generated strict matcher."""
from __future__ import annotations
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
card = json.loads((ROOT / "cards/2026.json").read_text(encoding="utf-8"))
hands = card["hands"]
assert card["year"] == 2026
assert len(hands) == 55, f"expected 55 visible rows, found {len(hands)}"
assert [h["id"] for h in hands] == [f"2026-{i:02d}" for i in range(1, 56)]

all_options = 0
valid_options = 0
for hand in hands:
    assert hand.get("category")
    assert isinstance(hand.get("value"), int)
    assert hand.get("exposure") in ("exposed", "concealed")
    assert isinstance(hand.get("notation"), str) and hand["notation"]
    options = hand.get("pattern_options", [])
    assert options, f"row has no structured option: {hand['id']}"
    all_options += len(options)
    for option in options:
        groups = option.get("groups", [])
        assert groups, f"empty alternative: {hand['id']}"
        total = sum(int(g["count"]) for g in groups)
        assert total == option.get("tile_count_as_transcribed"), f"tile-count mismatch: {hand['id']}"
        assert all(0 <= int(g.get("joker_slots", -1)) <= int(g["count"]) for g in groups)
        assert all(g["kind"] in ("number", "flower", "wind", "dragon", "zero") for g in groups)
        assert option.get("strict_matchable") is (total == 14), f"bad strict flag: {hand['id']}"
        if total == 14:
            valid_options += 1

# Relative suit cues: no printed color is a fixed real-world numbered suit.
first = hands[0]
assert first["notation"] == "222 000 2222 6666"
assert first["suit_constraint"]["fixed_named_suits"] is False
assert first["segments"][1]["tile_type"] == "white_dragon_zero"
assert [g.get("suit_group") for g in first["pattern_options"][0]["groups"] if g["kind"] == "number"] == ["A", "B", "B"]

# Winds-Dragons rows re-measured 2026-12-04; every alternative is a 14-tile hand.
winds = hands[35]
assert winds["notation"] == "NNNN EEE WWW SSSS"
assert winds["alternatives"] == ["NNN EEEE WWWW SSS"]
assert [o["tile_count_as_transcribed"] for o in winds["pattern_options"]] == [14, 14]
assert [[g["count"] for g in o["groups"]] for o in winds["pattern_options"]] == [[4, 3, 3, 4], [3, 4, 4, 3]]
assert winds["matcher_enabled"]
assert hands[38]["notation"] == "EEE 2222 2222 WWW"
assert [g["count"] for g in hands[38]["pattern_options"][0]["groups"]] == [3, 4, 4, 3]
assert hands[41]["alternatives"] == ["FF EEEE WWWW DD DD"]
assert [g["count"] for g in hands[41]["pattern_options"][1]["groups"]] == [2, 4, 4, 2, 2]
assert hands[42]["notation"] == "NN EEE 2026 WWW SS"
assert sum(g["count"] for g in hands[42]["pattern_options"][0]["groups"]) == 14

# 13579 row 4 (row 30): pair of any odd number, the other four odds as singles, kongs match the pair.
row30 = hands[29]["pattern_options"][0]
assert row30["variables"]["n"] == [1, 3, 5, 7, 9]
assert row30["ordered_variables"] == [["o1", "o2"], ["o2", "o3"], ["o3", "o4"]]
assert [g["joker_slots"] for g in row30["groups"]] == [0, 0, 0, 0, 0, 4, 4]

# Winds-Dragons row 2 (row 37): kong of the run suit's matching dragon, pungs of the other two.
row37 = hands[36]["pattern_options"][0]
assert row37["suit_groups"] == ["A", "B", "C"]
assert [(g["value"]["mode"], g["value"]["suit_group"], g["count"]) for g in row37["groups"] if g["kind"] == "dragon"] == [
    ("matching", "B", 3), ("matching", "C", 3), ("matching", "A", 4)]

hand369 = hands[45]
assert hand369["transcription_status"] == "user_verified"
assert hand369["notation"] == "FFF 33 666 99 DDDD"
assert [o["tile_count_as_transcribed"] for o in hand369["pattern_options"]] == [14, 14]
assert [o["groups"][-1]["value"]["mode"] for o in hand369["pattern_options"]] == ["matching", "opposite"]

# Clear high-resolution Consecutive Run scan: row 23 has two exact 14-tile forms.
row23 = hands[22]["pattern_options"]
assert [o["tile_count_as_transcribed"] for o in row23] == [14, 14]
assert [o["source_notation"] for o in row23] == [
    "FFF 11 22 333 DDDD", "FFF 11 22 333 DDDD"
]
assert [g.get("suit_group") for g in row23[0]["groups"] if g["kind"] == "number"] == ["A", "A", "A"]
assert [g.get("suit_group") for g in row23[1]["groups"] if g["kind"] == "number"] == ["A", "B", "A"]
assert row23[0]["groups"][-1]["value"]["suit_group"] == "A"
assert row23[1]["groups"][-1]["value"]["suit_group"] == "B"

# Explicit scan rechecks: 2468 row 12, any-wind row 40, and row 51 color groups.
assert hands[11]["notation"] == "FF 246 888 246 888"
assert hands[11]["pattern_options"][0]["tile_count_as_transcribed"] == 14
assert hands[39]["pattern_options"][0]["groups"][1]["value"] == "any"
assert hands[40]["notation"] == "1 N 2 EE 3 WWW 4 SSSS"
assert hands[40]["pattern_options"][0]["tile_count_as_transcribed"] == 14
assert hands[50]["pattern_options"][0]["tile_count_as_transcribed"] == 14
assert [g.get("suit_group") for g in hands[50]["pattern_options"][0]["groups"] if g["kind"] == "number"] == ["A", "A", "A", "A", "B", "B", "B", "B", "C"]
# Row 44 (369) is constrained to the printed same-color suit groups.
row44 = hands[43]["pattern_options"]
assert [[g.get("suit_group") for g in o["groups"] if g["kind"] == "number"] for o in row44] == [["A","A","B","B"],["A","A","B","C"]]
# Every 3+ same-face group is Joker-eligible; singles and pairs never are.
for hand in hands:
    for option in hand["pattern_options"]:
        for group in option["groups"]:
            expected = group["count"] if group["count"] >= 3 else 0
            assert group["joker_slots"] == expected, (hand["id"], option["alternative"], group)

# No source-count conflicts remain: all 55 rows are playable.
assert card["strict_matcher_coverage"]["source_count_conflicts"] == []
assert card["strict_matcher_coverage"]["reference_only_rows"] == []
assert all(h["matcher_enabled"] for h in hands)

coverage = card["strict_matcher_coverage"]
assert coverage["enabled_row_count"] == 55
assert coverage["enabled_alternatives"] == 73
assert coverage["candidate_pattern_count"] == 1589
assert len(coverage["enabled_rows"]) == 55
assert all_options == 73 and valid_options == 73

header = (ROOT / "source/card_patterns.h").read_text(encoding="utf-8")
def macro(name: str) -> int:
    m = re.search(rf"#define {name} (\d+)", header)
    assert m, f"missing generated macro {name}"
    return int(m.group(1))
assert macro("CARD_PATTERN_CANDIDATE_COUNT") == 1589
assert macro("CARD_PATTERN_OPTION_SAMPLE_COUNT") == 73
assert macro("CARD_PATTERN_ENABLED_ROW_COUNT") == 55
assert macro("CARD_PATTERN_ENABLED_OPTION_COUNT") == 73

legend = card["notation_legend"]["suit_color_semantics"].lower()
assert "not fixed" in legend and "any n suits" in legend
rules = card["rules_summary"]
assert "not automatically expose or replace" in rules["flowers"]
assert "not" in rules["charleston_jokers"].lower() and "joker" in rules["charleston_jokers"].lower()
assert "any and all exposures" in rules["joker_exchange"]

print("PASS: all 55 printed rows and all 73 printed alternatives have structured patterns.")
print("PASS: all 73 alternatives across 55 rows are 14-tile hands and compile into 1,589 suit/variable/Dragon assignments.")
print("PASS: corrected Winds-Dragons counts, 13579 row 4 pair rule and Winds-Dragons row 2 dragon rule verified.")
