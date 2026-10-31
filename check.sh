#!/usr/bin/env bash
# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
#
# Every check this firmware has, in one command:   ./check.sh
#
#   1. tools/check_sensors_contract.py  — the GET /sensors JSON vs. the page that reads it
#                                         (needs only python3; always runs)
#   2. pio run -e wemos_d1_mini32       — the firmware compiles (needs PlatformIO)
#   3. pio test -e wemos_d1_mini32 --without-uploading --without-testing
#                                       — builds any test/ suites; there are none yet
#
# Without PlatformIO on PATH steps 2-3 are SKIPPED, loudly, and the script still
# exits non-zero only for a real failure. Install it with `pipx install platformio`.
# A missing include/secrets.h is staged from secrets.h.example for the build and
# removed again, so the check never needs (or writes) real credentials.
set -u
cd "$(dirname "$0")"
failed=0

python3 tools/check_sensors_contract.py || failed=1

if command -v pio >/dev/null 2>&1; then
  staged=""
  if [ ! -f include/secrets.h ]; then
    cp include/secrets.h.example include/secrets.h && staged=1
  fi
  pio run -e wemos_d1_mini32 || failed=1
  if ls test/*/ >/dev/null 2>&1; then
    pio test -e wemos_d1_mini32 --without-uploading --without-testing || failed=1
  else
    echo "  pio test: no suites under test/ yet"
  fi
  [ -n "$staged" ] && rm -f include/secrets.h
else
  echo "⚠ SKIPPED pio run / pio test: PlatformIO is not on PATH (pipx install platformio)"
fi

exit $failed
