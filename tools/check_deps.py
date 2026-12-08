#!/usr/bin/env python3
"""レイヤ間の依存方向を #include から検査する。

使い方: python tools/check_deps.py [src|reference/src]
許可する依存（内側へだけ向かう）:
  domain          -> domain
  application     -> domain, application
  infrastructure  -> domain, infrastructure
  ui              -> application, ui            (domain を直接触らない)
  main.cpp        -> 何でも可（コンポジションルート）
"""
import pathlib
import re
import sys

ALLOWED = {
    "domain": {"domain"},
    "application": {"domain", "application"},
    "infrastructure": {"domain", "infrastructure"},
    "ui": {"application", "ui"},
}
INCLUDE = re.compile(r'#include\s+"(\w+)/')


def main() -> int:
    root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "src")
    violations = []
    for layer, allowed in ALLOWED.items():
        for f in sorted((root / layer).glob("**/*.[hc]pp")):
            for no, line in enumerate(f.read_text(encoding="utf-8").splitlines(), 1):
                m = INCLUDE.search(line)
                if m and m.group(1) not in allowed:
                    violations.append(f"{f}:{no}: {layer} -> {m.group(1)}  ({line.strip()})")
    for v in violations:
        print("NG", v)
    print("OK: dependency direction is clean" if not violations else f"{len(violations)} violation(s)")
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
