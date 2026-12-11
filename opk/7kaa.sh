#!/bin/sh
# Seven Kingdoms on RetroFW 2.3 (RS-97 Plus)
HERE="$(dirname "$0")"
cd "$HERE" || exit 1
HERE="$(pwd)"

export HOME="${HOME:-/media/data/local/home}"
export SKDATA="$HERE"
export SKCONFIG="${SKCONFIG:-$HOME/7kaa}"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-fbcon}"
export SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dsp}"
export SDL_NOMOUSE=1
export SDL_FBDEV="${SDL_FBDEV:-/dev/fb0}"
export MALLOC_ARENA_MAX=2
ulimit -s 8192 2>/dev/null || true

# Visible in the handheld file manager (not a hidden .folder)
mkdir -p "$HOME/7kaa" "$SKCONFIG" 2>/dev/null

LOG="$HOME/7kaa/launch.log"
{
  echo "==== $(date) ===="
  echo "HERE=$HERE"
  echo "HOME=$HOME"
  echo "pwd=$(pwd)"
  echo "SKDATA=$SKDATA"
  ls -l "$HERE/7kaa" "$HERE/IMAGE/HALLFAME.ICN" "$HERE/RESOURCE/PAL_STD.RES" 2>&1
  echo "--- starting ---"
} > "$LOG"
cp "$LOG" /tmp/7kaa-launch.log 2>/dev/null

if [ ! -f "$HERE/IMAGE/HALLFAME.ICN" ]; then
  echo "FATAL: game data missing in $HERE" >> "$LOG"
  exit 1
fi

# Prefer max clock if the helper is installed; ignore failure.
if [ -x /usr/bin/cpuclock ]; then
  cpuclock 600 >/dev/null 2>&1 || true
fi

./7kaa "$@" >> "$LOG" 2>&1
rc=$?
echo "EXIT:$rc" >> "$LOG"
cp "$LOG" /tmp/7kaa-launch.log 2>/dev/null
if [ -f "$HOME/7kaa/boot.log" ]; then
  cp "$HOME/7kaa/boot.log" /tmp/7kaa-boot.log 2>/dev/null
fi
exit $rc
