# FusionRE Linux boot harness — round-194 build (commit be1c719)

Debug harness for the recovered Fusion engine (Angry Birds Classic 1.6.3).
This is NOT a playable game yet.

## Current state (honest)

- Boots, runs ~235k frames, then crashes on CRASH-435
  (Hashtable<String,Ptr<AudioClip>> getPair canary DATs).
- Screen stays black, menu not reached, no screenshot yet
  (crashing runs write none).
- Round 195 is on that crash.

## Run

```
./run.sh [frames]    # default 400000
```

Log goes to `boot.log`, screenshot (only on a clean exit) to `screenshot.png`.

## Assets — NOT bundled

Game assets are Rovio's files, so they are not in this package.
Extract them from your own Classic 1.6.3 APK into `./assets`:

```
unzip -o angry-birds-classic-1-6-3.apk "assets/*" -d .
```

## Deps

Standard system libs: libEGL, libz, openssl (libcrypto.so.3), libstdc++.
If you have no display server running, install Xvfb
(`xorg-x11-server-Xvfb` on Fedora) — run.sh falls back to it automatically.
