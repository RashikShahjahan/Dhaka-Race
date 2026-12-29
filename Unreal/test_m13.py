"""Accelerate fixed server ticks without throttling or client rendering."""
import argparse
import json
from pathlib import Path
import subprocess

from accounts import ROOT, create, sql, ticket
from test_m3 import cluster


def measure(binary):
    places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
    districts = [p['name'] for p in places if p['kind'] == 'district']
    for count, layout in ([(0, 'empty')] + [(n, kind) for n in (2, 3, 4, 16, 32)
                                           for kind in ('road', 'spread')] + [(2, 'day')]):
        world = f'{layout}-{count}'
        sql("INSERT INTO dhaka.worlds(world) VALUES (:'world')", world=world)
        names = [f'tester{i}' for i in range(count)]
        for i, name in enumerate(names):
            create(world, name, name, districts[i] if layout == 'spread' else 'Banasree')
        tokens = [ticket(world, name) for name in names + names[:1]]
        if layout == "day":
            sql("UPDATE dhaka.tickets SET expires=now()+interval '1 hour'")
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', world, str(count), layout],
                       input='\n'.join(tokens) + '\n', text=True, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path, required=True)
    with cluster():
        measure(parser.parse_args().native)
