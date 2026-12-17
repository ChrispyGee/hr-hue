# PlatformIO pre-script: write a build_info.h with the current time, so the web UI can show which build is running.
# Only the file that includes build_info.h is recompiled on each build.
import os, time
Import("env")
d = os.path.join(env.subst("$BUILD_DIR"), "build_info")
os.makedirs(d, exist_ok=True)
with open(os.path.join(d, "build_info.h"), "w") as f:
    f.write('#pragma once\n#define FW_BUILD "%s"\n' % time.strftime("%Y-%m-%d %H:%M:%S"))
env.Append(CPPPATH=[d])
