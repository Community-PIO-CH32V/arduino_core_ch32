# Copyright 2023-present Maximilian Gerhardt <maximilian.gerhardt@rub.de>
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#    http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""
Arduino

PlatformIO builder for Deqing Sun's fork of the CH32duino core
(https://github.com/DeqingSun/arduino_core_ch32), used for the CH572 and
CH573, which the other cores don't support. It follows the core's
platform.txt and boards.txt (build.series, build.chip, build.ch_extra_lib).

http://arduino.cc/en/Reference/HomePage
"""

from os import listdir
from os.path import isdir, isfile, join
import sys

from platformio import util
from SCons.Script import DefaultEnvironment

IS_MAC = sys.platform.startswith("darwin")

env = DefaultEnvironment()
platform = env.PioPlatform()
board = env.BoardConfig()
mcu = board.get("build.mcu")
SECTION = "build.arduino.deqingsun."
variant = board.get(SECTION + "variant", "")
variant_h = board.get(SECTION + "variant_h", "")
if not variant or not variant_h:
    sys.stderr.write(
        "Error: board %s has no variant for this core. Set board_build.arduino.deqingsun.variant "
        "and .variant_h in platformio.ini.\n" % board.get("name", mcu))
    env.Exit(1)

FRAMEWORK_DIR = platform.get_package_dir("framework-arduino-deqingsun-ch32")
assert isdir(FRAMEWORK_DIR)


def get_chip_series() -> str:
    """The folder in system/ for the board: CH572, CH573 (one per chip in this
    core), or the family folder of a CH32 (CH32V20x for build.series ch32v203)."""
    folders = {name.lower(): name for name in listdir(join(FRAMEWORK_DIR, "system"))}
    series = board.get("build.series", "").lower()
    for candidate in (mcu[:5].lower(), series, series[:-1] + "x"):
        if candidate in folders:
            return folders[candidate]
    sys.stderr.write("Error: the Arduino core has no system folder for %s\n" % mcu)
    env.Exit(1)


chip_series = get_chip_series()
# boards.txt's build.chip: the chip without package letter (CH572 for the CH572D)
chip = board.get(SECTION + "chip", chip_series)
SYSTEM_DIR = join(FRAMEWORK_DIR, "system", chip_series)

# The core sets the clock itself, 60 MHz on the CH572, CH573 and CH58x
# (systick_init in cores/arduino/ch32/hw_config.c), not the board's f_cpu.
# FREQ_SYS is that clock for WCH's driver (mDelayuS); CH572_common.h
# otherwise assumes 100 MHz.
core_clock = {"CH572": 60000000, "CH573": 60000000, "CH58x": 60000000}.get(chip_series)
f_cpu = core_clock or int(str(board.get("build.f_cpu", "0")).rstrip("UuLl"))

machine_flags = [
    "-march=%s" % board.get("build.march"),
    "-mabi=%s" % board.get("build.mabi"),
    "-msmall-data-limit=8",
    "-msave-restore",
]

# WCH's GCC 12 and newer put each __HIGH_CODE function into its own section
# (boards.txt's build.extra_flags for the CH572), so unused ones are dropped.
# GCC 8 and the xPack GCC don't know the option.
toolchain = platform.selected_toolchain(
    util.get_systype(), board.get("build.toolchain", ""), board.get("build.march", ""),
    board.get("build.gcc_version", ""), mcu, env.get("PIOFRAMEWORK", []))
toolchain_package = "toolchain-riscv-xpack" if toolchain == "xpack" else "toolchain-riscv"
gcc_major = int(platform.get_package_version(toolchain_package).split(".")[1]) // 10000
if chip_series == "CH572" and toolchain != "xpack" and gcc_major >= 12:
    machine_flags.append("--param=highcode-gen-section-name=1")

# The core and its libraries are written for WCH's GCC 12 (platform.txt:
# riscv-wch-elf-gcc). GCC 14 made some of its warnings errors, such as
# incompatible-pointer-types (SimpleUsbSerial's descriptor pointers);
# -fpermissive makes them warnings again. GCC 12 knows it only for C++.
if gcc_major >= 14:
    env.Append(CFLAGS=["-fpermissive"])

env.Append(
    ASFLAGS=machine_flags,
    ASPPFLAGS=[
        "-x", "assembler-with-cpp"
    ],

    CFLAGS=[
        "-std=gnu99"
    ],

    CCFLAGS=machine_flags + [
        "-Os",
        "-Wall",
        "-fmessage-length=0",
        "-fsigned-char",
        "-ffunction-sections",
        "-fdata-sections",
        "-fno-common",
    ],

    CXXFLAGS=[
        "-fno-threadsafe-statics",
        "-fno-rtti",
        "-fno-exceptions",
        "-fno-use-cxa-atexit",
        "-fpermissive",
        "-std=gnu++17"
    ],

    LINKFLAGS=machine_flags + [
        "-Os",
        "-fmessage-length=0",
        "-fsigned-char",
        "-ffunction-sections",
        "-fdata-sections",
        "-fno-common",
        "-Wl,--gc-sections",
        "--specs=nosys.specs",
        "--specs=nano.specs",
        "-nostartfiles",
        '-Wl,-Map="%s"' % join("${BUILD_DIR}", "${PROGNAME}.map"),
        # as compiler.c.elf.extra_flags in platform.txt
        "-Wl,--defsym=__FLASH_SIZE=%s" % str(board.get("upload.maximum_size", 0)),
        "-Wl,--defsym=__RAM_SIZE=%s" % str(board.get("upload.maximum_ram_size", 0)),
    ],

    # build.info.flags in platform.txt
    CPPDEFINES=[
        ("ARDUINO", 10808),
        "ARDUINO_ARCH_CH32",
        ("VARIANT_H", env.StringifyMacro(variant_h)),
        chip_series,
        chip,
        "NDEBUG",
        ("F_CPU", f_cpu),
    ] + ([("FREQ_SYS", core_clock)] if core_clock else []),

    LIBSOURCE_DIRS=[
        join(FRAMEWORK_DIR, "libraries")
    ],

    # compiler.ch.extra_include in platform.txt
    CPPPATH=[
        join(FRAMEWORK_DIR, "cores", "arduino"),
        join(FRAMEWORK_DIR, "cores", "arduino", "avr"),
        join(FRAMEWORK_DIR, "cores", "arduino", "ch32"),
        join(FRAMEWORK_DIR, "cores", "arduino", "ch32", "lib"),
        join(SYSTEM_DIR, "USER"),
        join(SYSTEM_DIR, "SRC", "Core"),
        join(SYSTEM_DIR, "SRC", "RVMSIS"),
        join(SYSTEM_DIR, "SRC", "Debug"),
        join(SYSTEM_DIR, "SRC", "Startup"),
        join(SYSTEM_DIR, "SRC", "Peripheral", "inc"),
        join(SYSTEM_DIR, "SRC", "StdPeriphDriver", "inc"),
        join(SYSTEM_DIR, "SRC", "Peripheral", "src"),
        join(SYSTEM_DIR, "SRC", "StdPeriphDriver"),
    ],
)

# build.ch_extra_lib in boards.txt: WCH's flash/ISP library (libISP572.a)
lib_dir = join(SYSTEM_DIR, "SRC", "StdPeriphDriver")
if isdir(lib_dir):
    for name in sorted(listdir(lib_dir)):
        if name.startswith("lib") and name.endswith(".a"):
            env.Append(LIBPATH=[lib_dir], LIBS=[name[3:-2]])

env.Replace(
    SIZEPROGREGEX=r"^(?:\.text|\.data|\.rodata)\s+([0-9]+).*",
    # excludes stack
    SIZEDATAREGEXP=r"^(?:\.data|\.bss|\.noinit)\s+(\d+).*",
)

#
# Target: Build Core Library
#

libs = []

variants_dir = join("$PROJECT_DIR", board.get("build.variants_dir")) if board.get(
    "build.variants_dir", "") else join(FRAMEWORK_DIR, "variants")
# the variant, and its family folder with PinAF_<chip>.h (variants/CH572/PinAF_CH572.h)
env.Append(CPPPATH=[join(variants_dir, variant), join(variants_dir, variant.split("/")[0])])
if not board.get("build.ldscript", ""):
    env.Replace(LDSCRIPT_PATH=join(SYSTEM_DIR, "SRC", "Ld", board.get(SECTION + "ldscript", "Link.ld")))
    if not isfile(env.subst(env["LDSCRIPT_PATH"])):
        sys.stderr.write("Error: Cannot find linker script %s\n" % env.subst(env["LDSCRIPT_PATH"]))
        env.Exit(1)
env.BuildSources(
    join("$BUILD_DIR", "FrameworkArduinoVariant"),
    join(variants_dir, variant)
)

# Startup files and debug.c require this to be built using BuildSources or with -Wl,-whole-archive
pre_libs = "-lprintf" if not IS_MAC else ""
env.Prepend(_LIBFLAGS="%s -Wl,--whole-archive " % pre_libs)
env.Append(_LIBFLAGS=" -Wl,--no-whole-archive -lc")

libs.append(env.BuildLibrary(
    join("$BUILD_DIR", "FrameworkArduino"),
    join(FRAMEWORK_DIR, "cores", "arduino"),
))

env.Prepend(LIBS=libs)
