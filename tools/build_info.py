# PlatformIO pre-script: write a build_info.h so the web UI can show which build is running:
# the version from the VERSION file, the git commit (marked -dirty if there are uncommitted changes) and the build time.
# Only the file that includes build_info.h is recompiled on each build.
import os, subprocess, time
Import("env")
root = env.subst("$PROJECT_DIR")

def sh(*args):
    try:
        return subprocess.run(args, cwd=root, capture_output=True, text=True, timeout=10).stdout.strip()
    except Exception:
        return ""

try:
    version = open(os.path.join(root, "VERSION")).read().strip()
except OSError:
    version = "unknown"
git = sh("git", "rev-parse", "--short", "HEAD")
if git and sh("git", "status", "--porcelain", "--untracked-files=no"):
    git += "-dirty"

d = os.path.join(env.subst("$BUILD_DIR"), "build_info")
os.makedirs(d, exist_ok=True)
with open(os.path.join(d, "build_info.h"), "w") as f:
    f.write('#pragma once\n#define FW_VERSION "%s"\n#define FW_GIT "%s"\n#define FW_BUILD "%s"\n'
            % (version, git, time.strftime("%Y-%m-%d %H:%M:%S")))
env.Append(CPPPATH=[d])
