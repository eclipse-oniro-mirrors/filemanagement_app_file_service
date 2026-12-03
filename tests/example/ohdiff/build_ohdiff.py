#!/usr/bin/env python3
# Copyright (c) 2026 ohdiff contributors.
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""Build the ohdiff demo with the OpenHarmony tree's prebuilt Native SDK."""

import os
from pathlib import Path
import subprocess
import sys


def depfile_path(path):
    return os.path.relpath(path).replace("$", "$$").replace("#", "\\#").replace(" ", "\\ ")


def main():
    source, build, output, sdk, third_party, depfile = (
        Path(arg).absolute() for arg in sys.argv[1:7]
    )
    abi = sys.argv[7]
    tools = sdk / "build-tools/cmake/bin"
    cmake = tools / "cmake"
    ninja = tools / "ninja"
    targets = ["ohdiff", "log_generator"]

    subprocess.run([
        cmake, "-G", "Ninja", "-S", source, "-B", build,
        f"-DCMAKE_MAKE_PROGRAM={ninja}",
        f"-DCMAKE_TOOLCHAIN_FILE={sdk / 'build/cmake/ohos.toolchain.cmake'}",
        f"-DOHDIFF_THIRD_PARTY_DIR={third_party}",
        "-DCMAKE_BUILD_TYPE=Release", f"-DOHOS_ARCH={abi}",
        "-DOHOS_STL=c++_static", "-DSTATIC_BUILD=ON", "-DLINK_SYSTEM_LIBC=ON",
        "-DBUILD_LOG_TOOLS=ON",
    ], check=True)
    subprocess.run([cmake, "--build", build, "--parallel", "1",
                    "--target", *targets], check=True)
    subprocess.run([cmake, "--install", build, "--prefix", output,
                    "--component", "ohdiff_runtime"], check=True)

    # Propagate CMake inputs and Ninja's discovered header dependencies to GN's Ninja.
    build_inputs = subprocess.check_output([
        ninja, "-C", build, "-t", "inputs", "-E", "-0", *targets, "build.ninja",
    ])
    header_deps = subprocess.check_output([ninja, "-C", build, "-t", "deps"])
    inputs = set(filter(None, build_inputs.split(b"\0")))
    inputs.update(line[4:] for line in header_deps.splitlines() if line.startswith(b"    "))
    dependencies = set()
    for entry in inputs:
        path = Path(os.path.abspath(build / os.fsdecode(entry)))
        if build not in path.parents and path.is_file():
            dependencies.add(depfile_path(path))
    installed_sources = [
        source / "LICENSE",
        source / "LICENSES/fastcdc-MIT.txt",
        *(third_party / name for name in (
            "oneTBB/LICENSE.txt", "boost/LICENSE_1_0.txt", "xxHash/LICENSE",
            "zstd/LICENSE", "fmt/LICENSE",
        )),
    ]
    dependencies.update(depfile_path(path) for path in installed_sources)
    depfile.write_text(
        f"{depfile_path(output / 'bin/ohdiff')}: "
        + " ".join(sorted(dependencies)) + "\n", encoding="utf-8",
    )


if __name__ == "__main__":
    main()
