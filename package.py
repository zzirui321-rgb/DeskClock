"""Package an already-built DeskClock.exe. Python 3 standard library, build time only."""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile, ZIP_STORED, ZIP_DEFLATED
import re
import sys

root = Path(__file__).resolve().parent
exe = Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root / "DeskClock.exe"
tag = re.search(r'VALUE "ProductVersion", "(\d+\.\d+\.\d+)"', (root/"clock.rc").read_text(encoding="utf-8-sig"))[1]
if f'L"v{tag}"' not in (root/"clock.cpp").read_text(encoding="utf-8-sig"):
    raise ValueError("Source and resource versions differ")
folder = f"DeskClock-v{tag}-win-x64"
out = root / "release" / ("v"+tag)
out.mkdir(parents=True, exist_ok=True)
archive = out / (folder+".zip")
with ZipFile(archive,"w") as z:
    # The native updater reads only the first, stored member.
    z.write(exe,folder+"/DeskClock.exe",compress_type=ZIP_STORED)
    for name in ("LICENSE","PRIVACY.md","README.md","README.zh-CN.md","assets/icon.png","assets/demo.gif"):
        z.write(root/name,folder+"/"+name,compress_type=ZIP_DEFLATED)
with ZipFile(archive) as z:
    if z.testzip() or z.read(folder+"/DeskClock.exe") != exe.read_bytes():
        raise ValueError("Archive did not round trip")
digest = sha256(archive.read_bytes()).hexdigest()
(out/"SHA256SUMS.txt").write_bytes(f"{digest}  {archive.name}\n".encode("ascii"))
print(archive, digest)
