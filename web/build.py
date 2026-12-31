"""Build the static site without modifying the native project."""
import json, os, shutil, subprocess, sys
from pathlib import Path
from PIL import Image

web = Path(__file__).resolve().parent
os.chdir(web.parent)
out = web / "dist"
tmp = web / ".build"
out.mkdir(exist_ok=True)
tmp.mkdir(exist_ok=True)
shutil.copy2("NOTICE.txt",out/"NOTICE.txt")
shutil.copytree(web/"vendor", out/"vendor", dirs_exist_ok=True)
shutil.copytree("assets/audio",out/"assets/audio",dirs_exist_ok=True)
(out/".nojekyll").touch()
for name in ("index.html","crown.svg","rooms.js","relay.js","atlas.js","app.js","render.js","marvel-fx.js","season-fx.js","style.css"):
    shutil.copy2(web/name,out/name)

def images():
    yield Path("assets/ui/lobby-crown.png")
    yield from sorted(Path("assets/ui").glob("skylines-*.png"))
    bp = Path("assets/charactors/black_panther")
    yield bp/"main.png"
    for d in ("cards","dice","skills","things"):
        for p in (bp/d).glob("*.png"):
            if p.name not in ("cards.png","dice.png"):
                yield p
    for folder in sorted(p for series in ("marvel", "season1", "season2", "christmas")
                         for p in (Path("assets") / series).iterdir()):
        if folder.name == "black_panther" or not folder.is_dir():
            continue
        yield folder/"portrait.png"
        for p in (folder/"art").rglob("*"):
            if p.is_file() and (p.stem in ("reference","deck","board","board_cursed","illusions","dice",
                                               "nyra","nyra_down","minions") or p.parent.name=="tokens"):
                yield p

def assets():
    manifest = {}
    for p in images():
        key = p.as_posix()
        target = out/p.with_suffix(".webp")
        target.parent.mkdir(exist_ok=True,parents=True)
        with Image.open(p) as im:
            manifest[key] = [*im.size, target.relative_to(out).as_posix()]
            if target.exists() and target.stat().st_mtime >= p.stat().st_mtime and "--force-assets" not in sys.argv:
                continue
            # Keep the original coordinate system for SFML texture rectangles.
            limit = 3840 if p.stem=="deck" else 2400 if p.stem in ("board","main","board_cursed","minions") else 1800
            if p.stem != "dice":
                im.thumbnail((limit,limit),Image.Resampling.LANCZOS)
            im.save(target,quality=89,method=3)
    (out/"art.json").write_text(json.dumps(manifest),encoding="utf8")
    print(len(manifest),"textures")

def compile_game():
    # The copied tree is disposable. Only the platform entry and transport are replaced.
    shutil.copytree("src",tmp/"src",dirs_exist_ok=True)
    shutil.copy2("json.hpp",tmp/"json.hpp")
    for name in ("net.h","main.cpp"):
        shutil.copy2(web/name,tmp/"src"/name)
    compiler = shutil.which("em++")
    if not compiler:
        raise SystemExit("Activate emsdk before compiling.")
    subprocess.run([compiler,"-std=c++17","-O2","-fexceptions","-Iweb","-x","c++",
                    "web/.build/src/unity.inc","-sALLOW_MEMORY_GROWTH=1","-sENVIRONMENT=web",
                    "-sEXPORTED_RUNTIME_METHODS=ccall","-sNO_EXIT_RUNTIME=1",
                    "--embed-file","assets/heroes/black_panther.json","-o","web/dist/game.js"],check=True)

def package():
    from zipfile import ZipFile, ZIP_DEFLATED
    if not (out/"game.wasm").exists() or not (out/"art.json").exists():
        raise SystemExit("Build the site first.")
    with ZipFile(web/"Panther-Web.zip","w",compression=ZIP_DEFLATED,compresslevel=2) as z:
        for p in sorted(out.rglob("*")):
            if p.is_file():
                z.write(p,p.relative_to(web))
        for name in ("preview.py","preview.cmd","README.md"):
            z.write(web/name,name)

if "--package" in sys.argv:
    package()
else:
    if "--code" not in sys.argv:
        assets()
    if "--assets" not in sys.argv:
        compile_game()
