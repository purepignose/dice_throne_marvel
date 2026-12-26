"""Compare each pair of public snapshots captured by the SFML clients."""
import json
from pathlib import Path
import sys


def load(match, seat):
    path = Path(f"check-live-{match}-{seat}.jsonl")
    frames = {}
    for row in path.read_text(encoding="utf-8").splitlines():
        number, payload = row.split(" ", 1)
        rev = int(number)
        if frames and rev != max(frames) + 1:
            raise ValueError(f"{path} missing or repeated revision before {rev}")
        frames[rev] = json.loads(payload)
    if not frames or frames[max(frames)]["phase"] != 9:
        raise ValueError(f"{path} missing match end")
    return frames


for match in sys.argv[1:]:
    host, guest = (load(match, seat) for seat in (0, 1))
    if host.keys() != guest.keys():
        raise ValueError(f"{match} unmatched revisions {host.keys() ^ guest.keys()}")
    for rev, state in host.items():
        other = guest[rev]
        if state != other:
            fields = [k for k in state.keys() | other.keys() if state.get(k) != other.get(k)]
            raise ValueError(f"{match} mismatch at {rev} in {fields}")
    end = host[max(host)]
    print(match, len(host), "matched", end["turn"], "turns",
          sum(bool(s["reply"]) for s in host.values()), "response frames",
          sum(s["illusion"] >= 0 for s in host.values()), "reveals",
          sum("施放" in s["question"] for s in host.values()), "spell prompts")
