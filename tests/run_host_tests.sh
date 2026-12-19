#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
# Fresh private build directory every run (avoids stale/unwritable shared paths).
TMP=$(mktemp -d "${TMPDIR:-/tmp}/mahjds-tests.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
python3 "$ROOT/cards/validate_2026.py"
cc -O2 -std=c99 -Wall -Wextra -Werror -I"$ROOT/tests/stubs" -I"$ROOT/source" \
  "$ROOT/tests/test_card_analyzer.c" "$ROOT/source/card_analyzer.c" \
  "$ROOT/source/card_catalog.c" -o "$TMP/test_card_analyzer"
"$TMP/test_card_analyzer"
cc -O2 -std=c99 -Wall -Wextra -Werror -I"$ROOT/tests/stubs" -I"$ROOT/source" \
  "$ROOT/tests/test_tiles.c" "$ROOT/source/tiles.c" -o "$TMP/test_tiles"
"$TMP/test_tiles"
cc -O2 -std=c99 -Wall -Wextra -Werror -I"$ROOT/tests/stubs" -I"$ROOT/source" \
  "$ROOT/tests/test_game.c" "$ROOT/source/game.c" "$ROOT/source/tiles.c" \
  "$ROOT/source/card_analyzer.c" "$ROOT/source/card_catalog.c" -o "$TMP/test_game"
"$TMP/test_game"
python3 - "$ROOT" <<'PYCODE'
import os, sys
root=sys.argv[1]
game_source=open(os.path.join(root,"source","game.c"),encoding="utf-8").read()
analyzer=open(os.path.join(root,"source","card_analyzer.c"),encoding="utf-8").read()
assert 'card_analyze_partial_exposed' in analyzer
for marker in ('seat_call_fits','card_lines_for_exposures','open_call_window',
               'static void resolve_discard_claims','finish_mahjongg_for_seat',
               'ai_discard_after_exposure','ai_exchange_exposed_jokers',
               '#define PASS_RIGHT_OFFSET  1','#define PASS_LEFT_OFFSET   3'):
    assert marker in game_source, marker
# The scanned card is no longer bundled: no NitroFS, no image pages, no viewer.
for gone in ("nitrofs","assets",os.path.join("source","card_viewer.c"),os.path.join("source","card_viewer.h")):
    assert not os.path.exists(os.path.join(root,gone)), f"{gone} should not exist"
makefile=open(os.path.join(root,"Makefile"),encoding="utf-8").read()
# BlocksDS build (devkitPro's calico-based libnds 2.x boots to white screens
# in DraStic, melonDS-with-JIT and DeSmuME).
assert "NAME\t\t:= MahjDS" in makefile
assert "include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile" in makefile
assert "NITROFSDIR" not in makefile
# DS-only ROM target (plain NDS header) so DS-mode emulators never ask for a DSi NAND.
assert "ds-only: $(ROM)" in makefile and "-h 0x200" in makefile
assert "GAME_ICON\t:= icon.png" in makefile
# One version everywhere: VERSION file, source/version.h, Makefile subtitle,
# the newest CHANGELOG entry (the workflow names the ROMs from VERSION).
version=open(os.path.join(root,"VERSION"),encoding="utf-8").read().strip()
assert version.startswith("v") and version[1:].isdigit(), version
assert f'#define MAHJDS_VERSION "{version}"' in open(os.path.join(root,"source","version.h"),encoding="utf-8").read(), \
    "source/version.h must match VERSION"
assert "VERSION\t\t:= $(strip $(shell cat VERSION))" in makefile and "$(VERSION)" in makefile
changelog=open(os.path.join(root,"CHANGELOG.md"),encoding="utf-8").read()
assert changelog.split("\n## ")[1].startswith(version + " "), "CHANGELOG must start with " + version
# Icon: 32x32 palette PNG with at most 16 colours (DS banner limit). Parsed
# without Pillow because GitHub's runner does not have it.
import struct
png=open(os.path.join(root,"icon.png"),"rb").read()
assert png[:8]==b"\x89PNG\r\n\x1a\n"
w,h,depth,ctype=struct.unpack(">IIBB",png[16:26])
assert (w,h)==(32,32) and ctype==3, (w,h,ctype)
plte=png.index(b"PLTE"); plte_len=struct.unpack(">I",png[plte-4:plte])[0]
assert plte_len<=16*3, plte_len
main_c=open(os.path.join(root,"source","main.c"),encoding="utf-8").read()
assert "pmMainLoop" not in main_c, "pmMainLoop is calico-only; BlocksDS uses a plain loop"
assert "BG_PALETTE_SUB[0]" in main_c, "boot must colour both screens first"
render_c=open(os.path.join(root,"source","render.c"),encoding="utf-8").read()
assert "printf(" not in render_c.replace("snprintf(","").replace("vsnprintf(",""), \
    "render.c must draw through screen.c, never printf (stdout is buffered on BlocksDS)"
assert "consoleClear();" in render_c and render_c.count("consoleClear()") == 2, \
    "consoleClear only at start-up; per-frame clears cause flicker"
workflow=open(os.path.join(root,".github","workflows","build-nds.yml"),encoding="utf-8").read()
# The workflow lives in the hidden .github folder, which is easy to miss when
# uploading through the GitHub website, so problems here are notes only.
missing=[n for n in ("workflow_dispatch:","skylyrac/blocksds:","actions/checkout@v6",
         "actions/upload-artifact@v6","sh tests/run_host_tests.sh","test -s MahjDS.nds",
         "MahjDS-$MAHJDS_VERSION.nds") if n not in workflow]
if missing:
    print("NOTE (not an error): .github/workflows/build-nds.yml looks out of date (missing: "
          + ", ".join(missing) + "). Paste the copy from BUILD_ON_GITHUB.md into it on GitHub.")
# The guide's copy of the workflow is documentation only: a mismatch (for
# example when the hidden .github folder was not re-uploaded) is reported as
# a note and never blocks the ROM build. Whitespace differences are ignored.
guide=open(os.path.join(root,"BUILD_ON_GITHUB.md"),encoding="utf-8").read()
def norm(text):
    return [line.rstrip() for line in text.strip().splitlines()]
if "```yaml\n" in guide:
    start=guide.index("```yaml\n")+len("```yaml\n")
    if norm(guide[start:guide.index("```",start)])!=norm(workflow):
        print("NOTE (not an error): .github/workflows/build-nds.yml differs from the copy in "
              "BUILD_ON_GITHUB.md. The build still works; to update it, paste the guide's "
              "copy into the workflow file on GitHub.")
assert os.path.isfile(os.path.join(root,"FIRST_ROM_TEST.md")), "workflow ships FIRST_ROM_TEST.md"
print("PASS: build packaging (BlocksDS Makefile, DS-only ROM target, 16-colour icon, workflow) verified.")
PYCODE
# Link the COMPLETE game (every source file, including main/input/render) against
# host stand-ins for libnds, then run the real main loop with random input under
# AddressSanitizer + UBSan. A missing function fails here, not on the DS build.
cc -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$ROOT/tests/stubs" -I"$ROOT/source" "$ROOT"/source/*.c "$ROOT/tests/stubs/nds_stub.c" \
  -o "$TMP/mahjds_host"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  "$TMP/mahjds_host"
# Pixel-art tiles and music: the committed C data must match the generators.
python3 "$ROOT/tools/build_tile_art.py" --check
python3 "$ROOT/tools/build_music.py" --check
# Music engine: song data, timing, loops, drums, theme songs, Music on/off.
cc -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$ROOT/tests/stubs" -I"$ROOT/source" "$ROOT/tests/test_music.c" \
  $(ls "$ROOT"/source/*.c | grep -v '/main.c$') "$ROOT/tests/stubs/nds_stub.c" -o "$TMP/test_music"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$TMP/test_music"
# The Record: counting, file round trip, damaged files, no storage.
cc -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$ROOT/tests/stubs" -I"$ROOT/source" "$ROOT/tests/test_record.c" "$ROOT/source/record.c" \
  "$ROOT/source/game.c" "$ROOT/source/tiles.c" "$ROOT/source/card_analyzer.c" \
  "$ROOT/source/card_catalog.c" "$ROOT/tests/stubs/fat_stub.c" -o "$TMP/test_record"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$TMP/test_record"
# Every screen, in every phase, must fit the 32 x 23 text area.
cc -O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer \
  -I"$ROOT/tests/stubs" -I"$ROOT/source" "$ROOT/tests/test_render.c" \
  $(ls "$ROOT"/source/*.c | grep -v '/main.c$') "$ROOT/tests/stubs/nds_stub.c" -o "$TMP/test_render"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 "$TMP/test_render"
# Syntax-check all C files against a minimal libnds API stub; this is not a DS cross-build.
for file in "$ROOT"/source/*.c; do
  cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -fsyntax-only \
    -I"$ROOT/tests/stubs" -I"$ROOT/source" "$file"
done
printf '%s\n' 'PASS: host C syntax checks (libnds calls stubbed; no .nds ROM produced).'
