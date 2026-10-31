#!/usr/bin/env python3
# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
"""The bus topics this board publishes, against the DATA.ESP32 manifests.

Every BUS_MODULE_* in lib/beskar_core/src/bus_topics.h must be the `topic` of
one DATA.ESP32 manifest's OcaTable (`APK.audio/System/BareMetal/ESP32/{node}/<module>`),
so the panels those manifests describe bind to what the board publishes.

OPT-IN, because it reads another repository: it runs only when given the path
to DATA.ESP32's SRC/ (or APK_DATA_ESP32 names it). ./check.sh runs it when
APK_PARITY=1 and the monorepo checkout puts DATA.ESP32 at its usual place.

    python3 tools/check_bus_topics.py ../../../DATA/DATA.ESP32/SRC
"""
import json
import os
import re
import sys
from pathlib import Path

HEADER = Path(__file__).resolve().parent.parent / "lib" / "beskar_core" / "src" / "bus_topics.h"
NODE_ROOT = "APK.audio/System/BareMetal/ESP32/{node}/"


def manifest_topics(src):
    topics = set()
    for f in Path(src).rglob("*.json"):
        def walk(o):
            if isinstance(o, dict):
                if o.get("type") == "OcaTable" and isinstance(o.get("topic"), str):
                    topics.add(o["topic"])
                for v in o.values():
                    walk(v)
        try:
            walk(json.loads(f.read_text(encoding="utf-8")))
        except ValueError as exc:
            print(f"✗ {f}: not JSON ({exc})")
            sys.exit(1)
    return topics


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("APK_DATA_ESP32", "")
    if not src or not Path(src).is_dir():
        print("  bus topics: SKIPPED (no DATA.ESP32 SRC/ given)")
        return 0
    modules = re.findall(r'#define BUS_MODULE_\w+ "([^"]+)"', HEADER.read_text())
    if not modules:
        print(f"✗ no BUS_MODULE_* in {HEADER.name}")
        return 1
    declared = manifest_topics(src)
    missing = [m for m in modules if NODE_ROOT + m not in declared]
    for m in missing:
        print(f"✗ {m}: no DATA.ESP32 manifest declares {NODE_ROOT}{m}")
    if not missing:
        print(f"✓ bus topics: all {len(modules)} modules are DATA.ESP32 manifest topics")
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
