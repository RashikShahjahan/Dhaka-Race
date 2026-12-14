"""Recover data literals from the supplied offline edition without running its code."""
import argparse
import json
from pathlib import Path
import re
import zipfile

DATA = Path(__file__).resolve().parents[1] / "Assets/StreamingAssets/Dhaka"


def recover(archive):
    with zipfile.ZipFile(archive) as bundle:
        text = bundle.read("Dhaka-Drive.html").decode("utf-8")

    # Only numeric, array and quoted string values occur in these four objects.
    literals = text.split("const vS=2022,", 1)[1].split(",en={year:vS,", 1)[0]
    fields = re.findall(r'(\w\w)=({.+?})(?:,|$)(?=[A-Za-z]{2}=|$)', literals)
    tables = {k: json.loads(re.sub(r'([{,])(\w+):', r'\1"\2":', v)) for k, v in fields}
    regions, thanas, districts, nearest = (tables[k] for k in ("gS", "CS", "bS", "JS"))
    assert (len(regions), len(thanas), len(districts), len(nearest)) == (9, 50, 150, 135)
    census = dict(year=2022,
                  regions=[dict(id=k, **v) for k, v in regions.items()],
                  thanas=[dict(name=k, **v) for k, v in thanas.items()],
                  districts=[dict(name=k, region=v, thana=nearest.get(k, "")) for k, v in districts.items()])

    header = text.split(",RS=2022,", 1)[1].split(",wS=JSON.parse(", 1)[0]
    x, z, dx, dz = [float(v.split("=")[1]) for v in header.split(",")]
    rows = json.loads(text.split('wS=JSON.parse("', 1)[1].split('")', 1)[0])
    assert len(rows) == 69 and all(len(row) == 53 for row in rows)
    grid = dict(year=2022, x=x, z=z, dx=dx, dz=dz, width=53, height=69,
                peoplePerKm2=[100*n for row in rows for n in row])

    venues = []
    for literal, size in zip(re.findall(r'JSON.parse\(`(.+?)`\)', text)[:2], (10553, 5287)):
        records = json.loads(literal.replace("\\\\", "\\"))
        assert len(records) == size
        venues.extend(dict(zip(("x", "z", "bn", "name", "type", "category"), v, strict=True))
                      for v in records)
    assert len(venues) == 15840
    for filename, obj in (("census", census), ("density", grid), ("venues", {"venues": venues})):
        (DATA / (filename + ".json")).write_text(json.dumps(obj, ensure_ascii=False, indent=2)+"\n",
                                                 encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    recover(parser.parse_args().archive)
