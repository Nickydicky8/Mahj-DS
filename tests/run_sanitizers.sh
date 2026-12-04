#!/usr/bin/env sh
# Runs the full game and card-analyzer suites under AddressSanitizer and
# UndefinedBehaviorSanitizer to catch out-of-bounds reads/writes and other
# memory bugs that would crash or corrupt state on real DS hardware.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/mahjds-san.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
FLAGS="-O1 -g -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer"
cc $FLAGS -I"$ROOT/tests/stubs" -I"$ROOT/source" \
  "$ROOT/tests/test_game.c" "$ROOT/source/game.c" "$ROOT/source/tiles.c" \
  "$ROOT/source/card_analyzer.c" "$ROOT/source/card_catalog.c" -o "$TMP/test_game_san"
cc $FLAGS -I"$ROOT/tests/stubs" -I"$ROOT/source" \
  "$ROOT/tests/test_card_analyzer.c" "$ROOT/source/card_analyzer.c" \
  "$ROOT/source/card_catalog.c" -o "$TMP/test_card_analyzer_san"
export ASAN_OPTIONS=detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
"$TMP/test_card_analyzer_san"
"$TMP/test_game_san"
echo "PASS: full game and analyzer suites are clean under AddressSanitizer + UBSan."
