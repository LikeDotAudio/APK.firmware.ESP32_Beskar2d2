# Part of the APK.audio project — http://APK.audio — made by Anthony Kuzub
# MIT Licence. Free, for everyone, for ever. Full text in LICENSE at the root.
"""PlatformIO pre-script: regenerate include/webpage_html.h from web/ before
every build (platformio.ini `extra_scripts = pre:tools/pio_embed_page.py`).

A failure stops the build: a firmware built from a stale page is the defect
this exists to prevent. The work is tools/embed_page.py's; see it.
"""
import subprocess
from os.path import join

Import("env")  # noqa: F821 — SCons provides Import() to extra scripts

project = env.subst("$PROJECT_DIR")  # noqa: F821
subprocess.run([env.subst("$PYTHONEXE"), join(project, "tools", "embed_page.py")],  # noqa: F821
               cwd=project, check=True)
