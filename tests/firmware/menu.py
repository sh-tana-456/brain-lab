# SPDX-License-Identifier: MIT
"""Compile the actual selector and logo sources with mocked U-Boot services."""
from pathlib import Path
import subprocess, shutil
out = Path("build/menu")
out.mkdir(parents=True,exist_ok=True)
shutil.copy("tests/firmware/fixture.jpg", out)
font = subprocess.check_output(["git", "-c", "safe.directory=" + str(Path("external/u-boot-brain").resolve()),
                                "-C", "external/u-boot-brain", "show", "HEAD:include/video_font_data.h"])
(out/"video_font_data.h").write_bytes(font)
# Use the pinned U-Boot FAT driver with a memory-backed block device.
with (out/"fat.inc").open("w") as f:
    for src in ("include/fat.h", "fs/fat/fat.c", "fs/fat/fat_write.c"):
        for line in Path("external/u-boot-brain",src).read_text().splitlines():
            if not line.startswith("#include"):
                print(line,file=f)
with (out/"test.c").open("w") as f:
    print('#include "brain_board.h"',file=f)
    print('#include "menu_mock.h"',file=f)
    for src in ("logo/bootlogo.c","menu/bootselect.c"):
        for line in Path("firmware",src).read_text().splitlines():
            if not line.startswith("#include " + "<"):
                print(line,file=f)
    print('#if BRAIN_INTERNAL_BOOT\n#include "ce_menu.h"\n#else\n#include "menu_cases.h"\n#endif',file=f)
for mode in (0,1):
    target = "check-internal" if mode else "check"
    subprocess.run(["cc","-std=gnu17",f"-DBRAIN_INTERNAL_BOOT={mode}","-DTINY_JPEG_HOST","-Ibuild/menu",
                "-Itests/firmware","-Ifirmware/logo/tjpgd","-Ifirmware/board","-Ifirmware/logo","-Ifirmware/menu",
                "-fsanitize=address","build/menu/test.c","firmware/logo/tjpgd/tjpgd.c",
                "-o",str(out/target)],check=True)
    subprocess.run(["./"+target],cwd=out,check=True)
