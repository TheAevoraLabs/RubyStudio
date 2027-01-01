#!/usr/bin/env python3
"""Verify that RubyRecaverViewport preserves 100% of RubyQuickViewport's QML contract."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LEGACY = ROOT / "src/mobile/ruby_quick_viewport.h"
RECAVER = ROOT / "src/mobile/ruby_recaver_viewport.h"


def parse_contract(header: Path):
    text = header.read_text(encoding="utf-8")
    # Strip C++ comments so commented-out declarations don't count.
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)

    props = set(re.findall(r"\bQ_PROPERTY\s*\(\s*[\w:<>,*\s]+?\s+(\w+)\s+(?:READ|MEMBER|CONSTANT|WRITE|NOTIFY)", text))
    invokables = set(re.findall(r"\bQ_INVOKABLE\s+[^;()]*?\b(\w+)\s*\(", text))

    # Extract signals block(s) inside the main viewport class.
    signals = set()
    for m in re.finditer(r"\bsignals\s*:(.*?)\n\s*(?:public|private|protected|signals)\b", text, re.S):
        for sm in re.finditer(r"\bvoid\s+(\w+)\s*\(", m.group(1)):
            signals.add(sm.group(1))
    return props, invokables, signals


def main():
    legacy_path = Path(sys.argv[1]) if len(sys.argv) > 1 else LEGACY
    recaver_path = Path(sys.argv[2]) if len(sys.argv) > 2 else RECAVER

    lp, li, ls = parse_contract(legacy_path)
    print(f"Legacy contract ({legacy_path.name}): {len(lp)} Q_PROPERTY, {len(li)} Q_INVOKABLE, {len(ls)} signals")

    if not recaver_path.exists():
        print(f"Target not yet created: {recaver_path}")
        return 0

    rp, ri, rs = parse_contract(recaver_path)
    print(f"ReCaver contract ({recaver_path.name}): {len(rp)} Q_PROPERTY, {len(ri)} Q_INVOKABLE, {len(rs)} signals")

    missing_p = sorted(lp - rp)
    missing_i = sorted(li - ri)
    missing_s = sorted(ls - rs)

    extra_p = sorted(rp - lp)
    extra_i = sorted(ri - li)
    extra_s = sorted(rs - ls)

    if extra_p or extra_i or extra_s:
        print(f"New ReCaver extensions: +{len(extra_p)} Q_PROPERTY, +{len(extra_i)} Q_INVOKABLE, +{len(extra_s)} signals")

    ok = not (missing_p or missing_i or missing_s)
    if missing_p:
        print(f"MISSING Q_PROPERTY ({len(missing_p)}): {missing_p}")
    if missing_i:
        print(f"MISSING Q_INVOKABLE ({len(missing_i)}): {missing_i}")
    if missing_s:
        print(f"MISSING signals ({len(missing_s)}): {missing_s}")

    if ok:
        print("CONTRACT CHECK PASSED: 100% parity (superset allowed).")
        return 0
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
