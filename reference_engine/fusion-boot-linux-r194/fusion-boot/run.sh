#!/bin/bash
# FusionRE Linux boot harness — run script (round-194 build, commit be1c719)
# Usage: ./run.sh [frames]   (default 400000)
cd "$(dirname "$0")"
mkdir -p files
touch files/settings.lua files/highscores.lua
if [ ! -d assets ]; then
  echo "assets/ not found. Extract them from your own Angry Birds Classic 1.6.3 APK:"
  echo "  unzip -o angry-birds-classic-1-6-3.apk \"assets/*\" -d ."
  echo "(assets are Rovio's files, so they are not bundled in this package.)"
  exit 1
fi
FRAMES="${1:-400000}"
echo "running fusion_boot for $FRAMES frames (log: boot.log)..."
./fusion_boot --frames "$FRAMES" --assets ./assets --files ./files --out screenshot.png > boot.log 2>&1
CODE=$?
if grep -q "platform init failed" boot.log && command -v xvfb-run >/dev/null 2>&1; then
  echo "no usable display, retrying under Xvfb..."
  xvfb-run -a ./fusion_boot --frames "$FRAMES" --assets ./assets --files ./files --out screenshot.png > boot.log 2>&1
  CODE=$?
fi
echo "exit code: $CODE"
tail -5 boot.log
exit "$CODE"
