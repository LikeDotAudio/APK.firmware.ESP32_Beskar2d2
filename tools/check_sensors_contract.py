#!/usr/bin/env python3
# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
"""The /sensors contract, checked without a compiler.

GET /sensors is written by format_sensors_json() in lib/beskar_core/src/sensors_json.cpp,
one `field_*(w, "key", ...)` call per key; the page src/webpage.cpp serves reads it
as `data.<key>`. Nothing typed ties the two: rename a key on one side and the page
shows `undefined`, silently. This check reads both sides and fails when the page
reads a key the formatter does not emit, a key is emitted twice, or the shape
version "v" is missing. Keys emitted but never read by the page are listed as a
note, not a failure. (test/test_core checks the document itself, natively.)

    python3 tools/check_sensors_contract.py      # exit 0 when the two sides agree
"""
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
SOURCE = REPO / "src" / "webpage.cpp"
FORMATTER = REPO / "lib" / "beskar_core" / "src" / "sensors_json.cpp"


def main():
    text = SOURCE.read_text()
    formatter = FORMATTER.read_text()
    body = formatter[formatter.index("int format_sensors_json("):]
    emitted = re.findall(r'field_\w+\(\s*w\s*,\s*"(\w+)"', body)
    if not emitted:
        print(f"✗ no field_*() calls found in {FORMATTER.name}")
        return 1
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
    if "v" not in emitted:
        failed = 1
        print('✗ /sensors carries no shape version "v"')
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
