import sys
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
with ZipFile("build/brain-sd.zip","w",ZIP_DEFLATED) as z:
    for name in ["edsa3exe.bin"]+[n+".app" for n in sys.argv[1:]]:
        z.write(Path("build")/name,name)
