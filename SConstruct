#!/usr/bin/env python
import os
import sys

from methods import print_error
import shutil
import subprocess
from pathlib import Path


def build_libjxl(env):
    """Build libjxl (static) from the submodule with CMake and wire it into env."""
    src = Path("thirdparty/libjxl").resolve()
    if not (src / "third_party" / "highway" / "CMakeLists.txt").exists():
        print_error("""libjxl (or its nested submodules) is missing. Run:

    git submodule update --init --recursive""")
        sys.exit(1)

    if not shutil.which("cmake") or not shutil.which("ninja"):
        print_error("cmake and ninja must be on PATH to build libjxl (pip install cmake ninja).")
        sys.exit(1)

    is_msvc = env["platform"] == "windows" and not env.get("use_mingw", False)
    static_crt = env.get("use_static_cpp", True)

    build = (Path("thirdparty/build") /
             "{}.{}{}".format(env["platform"], env["arch"], ".mt" if static_crt else ".md")).resolve()

    def find(name):
        for pattern in ("lib{}.a", "{}.lib", "lib{}-static.a", "{}-static.lib"):
            hits = sorted(build.rglob(pattern.format(name)))
            if hits:
                return hits[0]
        return None

    if find("jxl") is None:
        build.mkdir(parents=True, exist_ok=True)

        cmake_env = dict(os.environ)
        cmake_env.update({k: str(v) for k, v in env["ENV"].items()})  # same compiler setup as godot-cpp

        configure = [
            "cmake", "-S", str(src), "-B", str(build), "-G", "Ninja",
            "-DCMAKE_BUILD_TYPE=Release",
            "-DBUILD_SHARED_LIBS=OFF",
            "-DBUILD_TESTING=OFF",
            "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",   # needed to link into a shared lib on Linux
            "-DCMAKE_C_COMPILER=" + env.subst("$CC"),
            "-DCMAKE_CXX_COMPILER=" + env.subst("$CXX"),
            "-DJPEGXL_STATIC=ON",
            "-DJPEGXL_ENABLE_TOOLS=OFF",
            "-DJPEGXL_ENABLE_BENCHMARK=OFF",
            "-DJPEGXL_ENABLE_EXAMPLES=OFF",
            "-DJPEGXL_ENABLE_MANPAGES=OFF",
            "-DJPEGXL_ENABLE_DOXYGEN=OFF",
            "-DJPEGXL_ENABLE_JNI=OFF",
            "-DJPEGXL_ENABLE_SJPEG=OFF",
            "-DJPEGXL_ENABLE_OPENEXR=OFF",
            "-DJPEGXL_ENABLE_PLUGINS=OFF",
            "-DJPEGXL_ENABLE_VIEWERS=OFF",
            "-DJPEGXL_ENABLE_JPEGLI=OFF",
        ]
        if is_msvc:
            configure += [
                "-DCMAKE_POLICY_DEFAULT_CMP0091=NEW",
                "-DCMAKE_MSVC_RUNTIME_LIBRARY=" + ("MultiThreaded" if static_crt else "MultiThreadedDLL"),
            ]

        print("Configuring libjxl in {} ...".format(build))
        subprocess.run(configure, check=True, env=cmake_env)
        print("Building libjxl (first time only, this takes a few minutes) ...")
        subprocess.run(["cmake", "--build", str(build), "--parallel",
                        "--target", "jxl", "jxl_threads", "jxl_cms"],
                       check=True, env=cmake_env)

    # Link order matters on Linux: dependents first, dependencies last.
    libs = []
    for name in ["jxl_threads", "jxl", "jxl_cms", "hwy",
                 "brotlidec", "brotlienc", "brotlicommon", "skcms"]:
        path = find(name)
        if path:
            libs.append(env.File(str(path)))
        elif name != "skcms":  # skcms is only a separate lib in some configs
            print_error("Could not find the '{}' static library under {}".format(name, build))
            sys.exit(1)

    env.Append(CPPPATH=[
        str(src / "lib" / "include"),
        str(build / "lib" / "include"),   # generated headers (jxl_export.h, version.h)
    ])
    env.Append(LIBS=libs)

    if env["platform"] == "windows":
        env.Append(CPPDEFINES=["JXL_STATIC_DEFINE", "JXL_THREADS_STATIC_DEFINE", "JXL_CMS_STATIC_DEFINE"])

libname = "GodotJXL"
projectdir = "project"

localEnv = Environment(tools=["default"], PLATFORM="")

# Build profiles can be used to decrease compile times.
# You can either specify "disabled_classes", OR
# explicitly specify "enabled_classes" which disables all other classes.
# Modify the example file as needed and uncomment the line below or
# manually specify the build_profile parameter when running SCons.

# localEnv["build_profile"] = "build_profile.json"

customs = ["custom.py"]
customs = [os.path.abspath(path) for path in customs]

opts = Variables(customs, ARGUMENTS)
opts.Update(localEnv)

Help(opts.GenerateHelpText(localEnv))

env = localEnv.Clone()

if not (os.path.isdir("godot-cpp") and os.listdir("godot-cpp")):
    print_error("""godot-cpp is not available within this folder, as Git submodules haven't been initialized.
Run the following command to download godot-cpp:

    git submodule update --init --recursive""")
    sys.exit(1)

env = SConscript("godot-cpp/SConstruct", {"api_version": 4.3, "env": env, "customs": customs})

build_libjxl(env)

env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp")

if env["target"] in ["editor", "template_debug"]:
    try:
        doc_data = env.GodotCPPDocData("src/gen/doc_data.gen.cpp", source=Glob("doc_classes/*.xml"))
        sources.append(doc_data)
    except AttributeError:
        print("Not including class reference as we're targeting a pre-4.3 baseline.")

# .dev doesn't inhibit compatibility, so we don't need to key it.
# .universal just means "compatible with all relevant arches" so we don't need to key it.
suffix = env['suffix'].replace(".dev", "").replace(".universal", "")

lib_filename = "{}{}{}{}".format(env.subst('$SHLIBPREFIX'), libname, suffix, env.subst('$SHLIBSUFFIX'))

library = env.SharedLibrary(
    "bin/{}/{}".format(env['platform'], lib_filename),
    source=sources,
)

copy = env.Install("{}/bin/{}/".format(projectdir, env["platform"]), library)

default_args = [library, copy]
Default(*default_args)
