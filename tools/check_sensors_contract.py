#!/usr/bin/env python3
# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
"""The /sensors contract, checked without a compiler.

The firmware assembles GET /sensors by hand in src/webpage.cpp (handleSensorData),
and the page it serves from the same file reads that JSON as `data.<key>`. Nothing
ties the two: rename a key on one side and the page shows `undefined`, silently.
This check reads both sides and fails when the page reads a key the firmware
does not emit, or the firmware emits one twice. It also lists the keys the
firmware emits that the page never reads (a note, not a failure).

    python3 tools/check_sensors_contract.py      # exit 0 when the two sides agree
"""
import re
import sys
from pathlib import Path

SOURCE = Path(__file__).resolve().parent.parent / "src" / "webpage.cpp"


def main():
    text = SOURCE.read_text()
    handler = re.search(r"void handleSensorData\(\)\s*\{(.*?)\n\}", text, re.S)
    if not handler:
        print(f"✗ handleSensorData() not found in {SOURCE.name}")
        return 1
    emitted = re.findall(r'\\"(\w+)\\":', handler.group(1))
    page = re.search(r'R"rawliteral\((.*?)\)rawliteral"', text, re.S)
    if not page:
        print(f"✗ the served page (R\"rawliteral(...)\") not found in {SOURCE.name}")
        return 1
    read = set(re.findall(r"\bdata\.(\w+)", page.group(1))) - {"labels", "datasets"}
    failed = 0
    dupes = sorted({k for k in emitted if emitted.count(k) > 1})
    if dupes:
        failed = 1
        print(f"✗ /sensors emits a key twice: {', '.join(dupes)}")
    missing = sorted(read - set(emitted))
    if missing:
        failed = 1
        print(f"✗ the page reads keys /sensors never emits: {', '.join(missing)}")
    unread = sorted(set(emitted) - read)
    if unread:
        print(f"  note: emitted but not read by the page: {', '.join(unread)}")
    if not failed:
        print(f"✓ /sensors contract: {len(emitted)} keys emitted, {len(read)} read by the page, all present")
    return failed


if __name__ == "__main__":
    sys.exit(main())
