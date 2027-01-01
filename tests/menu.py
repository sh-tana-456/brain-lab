# SPDX-License-Identifier: MIT
"""Compile the actual selector and logo sources with mocked U-Boot services."""
from pathlib import Path
import subprocess, shutil
out = Path("build/menu")
out.mkdir(parents=True,exist_ok=True)
shutil.copy("tests/fixture.jpg", out)
font = subprocess.check_output(["git", "-c", "safe.directory=" + str(Path("external/u-boot-brain").resolve()),
                                "-C", "external/u-boot-brain", "show", "HEAD:include/video_font_data.h"])
(out/"video_font_data.h").write_bytes(font)
with (out/"test.c").open("w") as f:
    print('#include "menu_mock.h"',file=f)
    for src in ("logo/bootlogo.c","menu/bootselect.c"):
        for line in Path("firmware",src).read_text().splitlines():
            if not line.startswith("#include " + "<"):
                print(line,file=f)
    print('#include "menu_cases.h"',file=f)
subprocess.run(["cc","-DTINY_JPEG_HOST","-Ibuild/menu",
                "-Itests","-Ifirmware/board","-Ifirmware/logo","-Ifirmware/menu",
                "-fsanitize=address","build/menu/test.c","firmware/logo/tjpgd.c",
                "-o","build/menu/check"],check=True)
subprocess.run(["./check"],cwd=out,check=True)
