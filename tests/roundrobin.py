"""Run after build.cmd -O1 -DPANTHER_TEST -mconsole -o Check.exe."""
from concurrent.futures import ThreadPoolExecutor
from itertools import combinations
from pathlib import Path
import csv
import subprocess
import sys
import time

root = Path(__file__).resolve().parents[1]
pairs = list(combinations(range(8), 2))


def play(pair):
    a, b = pair
    base = root / f"check-live-seats-{a}-{b}"
    processes = []
    logs = []
    try:
        for seat in range(2):
            logs.append(open(f"{base}-{seat}.err.log", "w"))
            processes.append(subprocess.Popen(
                [str(root / "Check.exe"), "pair", str(seat), str(a), str(b),
                 str(1 + pairs.index(pair))], cwd=root, stderr=logs[-1],
                creationflags=subprocess.CREATE_NO_WINDOW))
            if not seat:
                time.sleep(.7)
        codes = [p.wait(timeout=300) for p in processes]
        if any(codes):
            raise RuntimeError((pair, codes))
        files = [Path(f"{base}-{i}.log") for i in range(2)]
        assert files[0].read_bytes() == files[1].read_bytes()
        rows = list(csv.DictReader(files[0].open()))
        assert len(rows) == 100
        print(a, b, sum(int(r["hp"+str(i%2)]) > 0 for i,r in enumerate(rows)),
              sum(int(r["hp"+str(1-i%2)]) > 0 for i,r in enumerate(rows)), flush=True)
    finally:
        for p in processes:
            if p.poll() is None:
                p.kill()
                p.wait()
        for log in logs:
            log.close()


def collect():
    out = root / "docs" / "roundrobin" / "matches.csv"
    all_rows = []
    for a,b in pairs:
        base = root / f"check-live-seats-{a}-{b}"
        assert Path(f"{base}-0.log").read_bytes() == Path(f"{base}-1.log").read_bytes()
        with open(f"{base}-0.log") as f:
            rows = list(csv.DictReader(f))
        assert len(rows) == 100
        for i, r in enumerate(rows, 1):
            assert int(r["match"]) == i and min(int(r["hp0"]), int(r["hp1"])) == 0
            all_rows.append(dict(left=a, right=b, **r))
    out.parent.mkdir(exist_ok=True)
    with out.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=all_rows[0])
        w.writeheader()
        w.writerows(all_rows)


if __name__ == "__main__":
    selected = [tuple(map(int, key.split("-"))) for key in sys.argv[1:]] or pairs
    assert len(set(selected)) == len(selected) and all(pair in pairs for pair in selected)
    with ThreadPoolExecutor(max_workers=7) as pool:
        list(pool.map(play, selected))
    if selected == pairs:
        collect()
