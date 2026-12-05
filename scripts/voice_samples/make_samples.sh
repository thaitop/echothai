#!/usr/bin/env bash
# Makes the flasher page's read-aloud sample clips.
# Usage: make_samples.sh <texts_dir> <out_dir>
# Each <texts_dir>/<name>.txt (one sentence per line) becomes <out_dir>/<name>.mp3.
# Names starting with "en-" use the English voice; the others use somjeed.
# The voice files are not in the repo; override their paths with the variables below.
set -euo pipefail

repo="$(cd "$(dirname "$0")/../.." && pwd)"
SOMJEED_VTTS="${SOMJEED_VTTS:-$HOME/Documents/GitHub/somjeed/build/device-sd/voice/somjeed112.vtts}"
TH_EN_TABLE="${TH_EN_TABLE:-$repo/test/vtts_thai_frontend/th_en.bin}"
NUEN_VTTS="${NUEN_VTTS:-$HOME/Documents/GitHub/echothai-voices/vtts-en-nuen-m-v0.11.q8.vtts}"
NUEN_LEX="${NUEN_LEX:-$HOME/Documents/GitHub/echothai-voices/lex_en.bin}"

[ $# -eq 2 ] || { echo "usage: $0 <texts_dir> <out_dir>" >&2; exit 2; }
texts="$1"
out="$2"
tool="$repo/build/voice_samples/make_sample"
mkdir -p "$(dirname "$tool")" "$out"

src="$repo/scripts/voice_samples/make_sample.cpp"
if [ ! -x "$tool" ] || [ "$src" -nt "$tool" ]; then
  objs="$repo/build/voice_samples/obj"
  mkdir -p "$objs"
  for c in "$repo"/lib/Vtts/src/*.c; do
    clang -O2 -c "$c" -I"$repo/lib/Vtts/src" -o "$objs/$(basename "$c" .c).o"
  done
  clang++ -std=c++17 -O2 "$src" "$objs"/*.o -I"$repo/lib/Vtts/src" -lm -o "$tool"
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for txt in "$texts"/*.txt; do
  name="$(basename "$txt" .txt)"
  case "$name" in
    en-*) "$tool" "$NUEN_VTTS" - "$NUEN_LEX" "$txt" "$tmp/$name.wav" ;;
    *) "$tool" "$SOMJEED_VTTS" "$TH_EN_TABLE" - "$txt" "$tmp/$name.wav" ;;
  esac
  # loudnorm upsamples to 192 kHz; keep the voice's own rate.
  rate="$(ffprobe -v error -show_entries stream=sample_rate -of csv=p=0 "$tmp/$name.wav")"
  ffmpeg -y -loglevel error -i "$tmp/$name.wav" -af loudnorm=I=-18:TP=-1.5 -ac 1 -ar "$rate" \
    -c:a libmp3lame -b:a 48k "$out/$name.mp3"
  echo "$out/$name.mp3"
done
