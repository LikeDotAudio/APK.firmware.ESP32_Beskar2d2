#!/usr/bin/env bash
# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
#
# Every check this firmware has, in one command:   ./check.sh
#
#   1. tools/check_sensors_contract.py   the /sensors keys vs. the page that reads them  (python3)
#   2. tools/embed_chartjs.py --check    the embedded Chart.js un-gzips to its pinned sha256 (python3)
#   2a. tools/embed_page.py --check       include/webpage_html.h is the page web/ makes        (python3)
#   2b. tools/check_page_hmac.mjs         the page's HMAC twin agrees with lib/beskar_core   (node)
#   +  tools/check_bus_topics.py         (APK_PARITY=1 only) bus modules vs. DATA.ESP32's manifests
#   3. pio test -e native                Unity tests of lib/beskar_core on the host      (PlatformIO)
#   4. pio run -e wemos_d1_mini32        the firmware compiles                           (PlatformIO)
#
# PlatformIO is `pio` on PATH, or the binary named by $PIO. Without it steps 3-4
# are SKIPPED, loudly, and the exit status is steps 1-2's. Install it with
# `pipx install platformio`. A missing include/secrets.h is staged from
# secrets.h.example for the build and removed again, so the check never needs
# (or writes) real credentials.
set -u
cd "$(dirname "$0")"
failed=0

python3 tools/check_sensors_contract.py || failed=1
python3 tools/embed_chartjs.py --check || failed=1
python3 tools/embed_page.py --check || failed=1
if command -v node >/dev/null; then
  node tools/check_page_hmac.mjs || failed=1
else
  echo "⚠ SKIPPED tools/check_page_hmac.mjs: node is not on PATH"
fi
# Opt-in, because it reads another repository: APK_PARITY=1 in a monorepo checkout.
if [ "${APK_PARITY:-}" = "1" ]; then
  python3 tools/check_bus_topics.py "${APK_DATA_ESP32:-../../../DATA/DATA.ESP32/SRC}" || failed=1
fi

PIO="${PIO:-$(command -v pio || true)}"
if [ -n "$PIO" ] && [ -x "$PIO" ]; then
  "$PIO" test -e native || failed=1
  staged=""
  if [ ! -f include/secrets.h ]; then
    cp include/secrets.h.example include/secrets.h && staged=1
  fi
  "$PIO" run -e wemos_d1_mini32 || failed=1
  [ -n "$staged" ] && rm -f include/secrets.h
else
  echo "⚠ SKIPPED pio test / pio run: PlatformIO is not on PATH and \$PIO is unset (pipx install platformio)"
fi

exit $failed
