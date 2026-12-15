"""Check offline database integrity with only Python's standard library."""
import hashlib
import json
from pathlib import Path
import struct
import seed_city

root = Path(__file__).resolve().parents[1]
data = root / "Unreal" / "Data" / "City"

def read(name):
    return json.loads((data / name).read_text(encoding="utf-8"))

for row in (root / "Tools" / "data.sha256").read_text().splitlines():
    digest, path = row.split("  ", 1)
    if hashlib.sha256((data / path).read_bytes()).hexdigest() != digest:
        raise ValueError(f"Data changed in {path}")

with (data / "dhaka.bin").open("rb") as stream:
    assert stream.read(4) == b"DHK1"
    header = json.loads(stream.read(struct.unpack("<I", stream.read(4))[0]))
    assert len(header["names"]) == 4032
    fields = ("name", "x", "z", "kind", "style")
    assert [dict(zip(fields, p)) for p in header["places"]] == read("places.json")["places"]

profiles = read("congestion.json")
assert len(profiles["city"]) == 96 and len(profiles["areas"]) == 81
assert all(len(a["mci"]) == 96 and len(a["xy"]) % 2 == 0 for a in profiles["areas"])
assert sum(len(a["xy"]) for a in profiles["areas"]) == 1591 * 2
shops = [s["en"] for group in read("shops.json").values() for s in group]
assert len(shops) == 64
assert all(item.get("vendor") in [None, *shops] for item in read("catalog.json")["items"])

speech = (data / "speech.bin").read_bytes()
dialogue = read("dialogue.json")
assert len(dialogue["voices"]) == 285
for readings in dialogue["voices"].values():
    assert len(readings) == 2
    assert all(0 <= offset < offset + size <= len(speech) for offset, size in readings)

contacts = read("contacts.json")
credits = (data.parent / "Bangla/CREDITS.txt").read_text(encoding="utf-8")
recordings = {}
speakers = set()
for row in credits.splitlines():
    if row.startswith("story") and ".mp3 | " in row:
        filename, name, source, speaker, start, end, transcript, digest = row.split(" | ")
        assert source and transcript and 0 <= float(start) < float(end)
        assert speaker not in speakers and filename not in recordings
        speakers.add(speaker)
        recordings[filename] = (name, digest)
assert len(contacts) == len(recordings) == 10
for c in contacts:
    assert c["line"] and c["reply"] and c["activity"]
    clip = data.parent / "Media/Voices" / f"story{c['voice']}.mp3"
    assert recordings.pop(clip.name) == (c["name"], hashlib.sha256(clip.read_bytes()).hexdigest())
assert (root / "ATTRIBUTION.txt").read_bytes() == (data / "ATTRIBUTION.txt").read_bytes()
print("Verified the Dhaka databases, place index, 81 profiles, shops, voices and credits.")

census = read("census.json")
thanas = {t["name"]: t for t in census["thanas"]}
regions = {r["id"]: r for r in census["regions"]}
areas = {d["name"]: d for d in census["districts"]}
districts = [p["name"] for p in read("places.json")["places"] if p["kind"] == "district"]
assert census["year"] == 2022 and set(districts) == set(areas)
assert len(thanas) == 50 and len(regions) == 9 and len(areas) == 150
assert {d["thana"] for d in areas.values()} == set(thanas) | {""}
assert sum(bool(d["thana"]) for d in areas.values()) == 135
full = seed_city.full_population(data)
assert set(full) == set(areas)
for name, row in thanas.items():
    assert sum(n for district, (n, _) in full.items() if areas[district]["thana"] == name) == row["population"]
assert all(n > 0 and surveyed == bool(areas[d]["thana"]) for d, (n, surveyed) in full.items())
assert sum(n for n, surveyed in full.values() if not surveyed) == 2318377
for name, expected in (("population", 10295786), ("male", 5609569), ("female", 4685838),
                       ("hijra", 379), ("under10", 1523954)):
    assert sum(t[name] for t in thanas.values()) == expected
    if name != "under10":
        assert regions["north"][name] + regions["south"][name] == expected
assert regions["north"]["ages"][0] + regions["south"]["ages"][0] == 1523954
for profile in [*regions.values(), *thanas.values()]:
    assert profile["population"] == profile["male"] + profile["female"] + profile["hijra"]
for region in regions.values():
    assert sum(region["ages"]) == region["male"] + region["female"]
    assert all(a+b == t for a,b,t in zip(region["maleAges"],region["femaleAges"],region["ages"],strict=True))

grid = read("density.json")
assert (grid["year"],grid["width"],grid["height"]) == (2022,53,69)
assert len(grid["peoplePerKm2"]) == 53*69
assert all(0 <= value <= 33200 and value % 100 == 0 for value in grid["peoplePerKm2"])
venues = read("venues.json")["venues"]
assert len(venues) == 10553+5287

# Check every baked leg against the original graph.
with (data/"dhaka.bin").open("rb") as f:
    def block():
        return f.read(struct.unpack("<I",f.read(4))[0])
    f.read(4)
    block()
    coords = list(struct.iter_unpack("<ff",block()))
    edges = {(a,b) for a,b,flags in struct.iter_unpack("<iii",block())}
    edges |= {(b,a) for a,b in edges}

homes = {}
sample = {}
with (data/"routines.bin").open("rb") as f:
    magic, size = struct.unpack("<4sI",f.read(8))
    assert magic == b"DAY1" and size == 12614
    for i in range(size):
        family, zone, age, role, leisure = struct.unpack("<HBBBB", f.read(6))
        thana = areas[districts[zone]]["thana"]
        sample[thana] = sample.get(thana,0)+1
        assert 0 <= age <= 99 and (family in homes or age>=18)
        for j in range(2):
            venue, count = struct.unpack("<HH",f.read(4))
            path = struct.unpack(f"<{count}I", f.read(4*count))
            assert len(path)>1 and all(pair in edges for pair in zip(path,path[1:]))
            assert homes.setdefault(family,path[0]) == path[0]
            if j==0 and role==1:
                assert venues[venue]["category"] in (("School",) if age<17 else ("College","University"))
            assert venue < len(venues)
        x,z = coords[homes[family]]
        col = round((x-grid["x"])/grid["dx"])
        row = round((z-grid["z"])/grid["dz"])
        assert 0 <= col < 53 and 0 <= row < 69 and grid["peoplePerKm2"][53*row+col] > 0
    assert not f.read()
assert len(homes)==3637 and size-sample[""]==10296
assert all(abs(sample[k]-v["population"]/1000)<2 for k,v in thanas.items())
print(f"Verified 50 thanas, 3,657 density cells, {sum(n for n, _ in full.values()):,} residents, "
      f"{size:,} named profiles and {2*size:,} street routes.")
