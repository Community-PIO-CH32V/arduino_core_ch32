# PlatformIO: link WCH's BLE stack for the board's chip
# (CH32V208: src/QingKe-V4C/libwchble.a, CH582/CH583: src/QingKe-V4A/libCH58xBLE.a)
import os

Import("env")
try:
    Import("pio_lib_builder")
    lib_dir = pio_lib_builder.path
except Exception:
    lib_dir = Dir(".").srcnode().abspath

mcu = env.BoardConfig().get("build.mcu", "").lower()
if mcu.startswith("ch58"):
    folder, name = "QingKe-V4A", "CH58xBLE"
else:
    folder, name = "QingKe-V4C", "wchble"

# only the library's environment: PlatformIO runs this script for every library
# it finds, and passes LIBPATH/LIBS on to the program only for the libraries a
# sketch uses
env.Append(LIBPATH=[os.path.join(lib_dir, "src", folder)], LIBS=[name])
