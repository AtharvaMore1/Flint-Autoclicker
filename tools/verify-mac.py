"""Relocate Qt's split Homebrew packages in the temporary deployment tree."""
from pathlib import Path
import subprocess as sp
import sys
import os

root = Path(sys.argv[1]).resolve() / "Contents"
os.chdir(root)
libs = Path("Frameworks")
files = [Path("MacOS/FlintAutoClicker")]
files += [p for p in Path(".").rglob("*.dylib") if not p.is_symlink()]
files += [p for p in libs.glob("*.framework/Versions/A/*") if p.is_file() and p.name.startswith("Qt")]
optional = ("QtQuickTimeline","Qt3D", "QtVirtualKeyboard", "QtStateMachine", "QtPdf", "QtHunspell", "QtMultimedia")
changes = {}
for line in sp.check_output(["otool","-L",*files],text=True).splitlines():
    if not line.startswith("\t"):
        path = Path(line.split(" (architecture")[0].removesuffix(":"))
        continue
    name = line.strip().split(" (compatibility")[0]
    if name.startswith(("/System/", "/usr/lib/")):
        continue
    dest = name.replace("@executable_path/../Frameworks/","").replace("@rpath/","")
    if name.startswith("@loader_path/") and (path.parent / name[13:]).is_file(): continue
    if dest.startswith("/"):
        dest = dest.split("/lib/")[-1]
    if not (libs / dest).is_file():
        if path.parts[0]=="PlugIns" and dest.startswith(optional):
            changes[path] = None
            continue
        raise RuntimeError(f"{path} needs {name}")
    new = "@executable_path/../Frameworks/" + dest
    if new != name and changes.setdefault(path,[]) is not None:
        changes[path].extend(["-change",name,new])
for path,args in changes.items():
    if args is None:
        for link in Path("Resources/qml").rglob(path.name):
            if link.is_symlink() and link.resolve()==path.resolve():
                link.unlink()
        path.unlink()
    elif args:
        sp.run(["install_name_tool",*args,path],check=True)
