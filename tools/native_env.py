import os
import shutil

Import("env")

toolchain_dir = env.PioPlatform().get_package_dir("toolchain-gccmingw32")
toolchain_bin = os.path.join(toolchain_dir, "bin")

env.PrependENVPath("PATH", toolchain_bin)
env.Replace(
    CC=os.path.join(toolchain_bin, "gcc.exe"),
    CXX=os.path.join(toolchain_bin, "g++.exe"),
    AR=os.path.join(toolchain_bin, "ar.exe"),
    RANLIB=os.path.join(toolchain_bin, "ranlib.exe"),
)


def copy_runtime_dlls(source, target, env):
    build_dir = env.subst("$BUILD_DIR")
    for filename in ("libgcc_s_dw2-1.dll", "libwinpthread-1.dll"):
        shutil.copy2(os.path.join(toolchain_bin, filename), build_dir)


env.AddPostAction("$PROGPATH", copy_runtime_dlls)
