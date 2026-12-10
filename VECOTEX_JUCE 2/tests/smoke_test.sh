#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TMP="${TMPDIR:-/tmp}/vecotex-smoke-$$"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

c++ -std=c++17 -O2 -Wall -Wextra -pedantic \
  -I"$ROOT/Source" \
  "$ROOT/Source/vecotex_dsp.cpp" "$ROOT/Source/vecotex_wav.cpp" \
  -o "$TMP/vecotex_wav"

python3 - "$TMP/input.wav" <<'PY'
import math, struct, sys, wave
p=sys.argv[1]
rate=44100
with wave.open(p,'wb') as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(rate)
    frames=[]
    for i in range(rate//2):
        s=int(10000*math.sin(2*math.pi*220*i/rate))
        frames.append(struct.pack('<hh',s,s))
    w.writeframes(b''.join(frames))
PY

"$TMP/vecotex_wav" "$TMP/input.wav" "$TMP/output.wav" 0.55 0.72 0.38 0.31 0.64 0.16 0.22 0.78 0.72
python3 - "$TMP/output.wav" <<'PY'
import sys, wave
with wave.open(sys.argv[1],'rb') as w:
    assert w.getnchannels()==2
    assert w.getsampwidth()==2
    assert w.getframerate()==44100
    assert w.getnframes()==22050
    assert len(w.readframes(22050))==22050*2*2
print('TIMEBOX CORE SMOKE TEST PASSED')
PY
