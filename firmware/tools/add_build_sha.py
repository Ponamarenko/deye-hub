"""Embed the git commit SHA into the firmware as DEYE_BUILD_SHA.

Runs as a PlatformIO pre-script. Falls back to "unknown" outside a git tree
(e.g. when building from a release source archive without .git).
"""
import subprocess

from SCons.Script import Import

Import("env")

try:
    sha = subprocess.check_output(
        ["git", "rev-parse", "HEAD"],
        cwd=env.subst("$PROJECT_DIR"),
        stderr=subprocess.DEVNULL,
        text=True,
    ).strip()
except Exception:
    sha = "unknown"
if not sha:
    sha = "unknown"

env.Append(CPPDEFINES=[("DEYE_BUILD_SHA", '\\"%s\\"' % sha)])
print("DEYE_BUILD_SHA=%s" % sha)
