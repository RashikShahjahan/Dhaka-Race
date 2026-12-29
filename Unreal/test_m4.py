#!/usr/bin/env python3
"""Two authenticated Unreal walkers on Road 5, with late join and reconnect."""
import argparse
import math
import re

from accounts import create, sql, ticket
from server import SAVED, Server, check, wait_for
from test_m3 import cluster

FRAME = re.compile(r'M4 tick=(\d+) ack=(\d+) count=(\d+) self=(\d+) (\S+) (\S+) '
                   r'other=(\d+) (\w+) (\S+) (\S+) look=(\S+) walk=(\d+) wave=(\d+)')


def frames(path):
    if not path.exists():
        return []
    return [dict(tick=int(t), ack=int(ack), count=int(n), actor=a, pos=(float(x), float(y)), other=b,
                 name=name, peer=(float(u), float(v)), look=look, walking=int(walk), waving=int(wave))
            for t, ack, n, a, x, y, b, name, u, v, look, walk, wave in FRAME.findall(path.read_text(errors='replace'))]


def exercise(server, lag, render):
    world = 'road5-lag' if lag else 'road5'
    create(world, 'alpha', 'Nadia', 'Banasree')
    create(world, 'beta', 'Karim', 'Banasree')
    photo = SAVED / 'Road5.png'
    previous = photo.stat().st_mtime_ns if photo.exists() else 0
    clients = []
    logs = []

    def join(index):
        log = SAVED / f'{server.port}-{world}-{index}.log'
        token = ticket(world, 'alpha' if index == 1 else 'beta')
        client = server.walk(token, log, index, lag, render and index == 1)
        clients.append(client)
        logs.append(log)
        return client

    try:
        server.start(world, durable=True)
        first = join(1)
        wait_for(lambda: server.status().get('connected') == 1, 'first walker', 60, first)
        wait_for(lambda: any(f['ack'] >= 24 for f in frames(logs[0])), 'first walk', 40, first)
        second = join(2)
        check(second.wait(60) == 0, 'Second walker failed')
        server.wait(lambda d: d['connected'] == d['leaves'] == 1, 'second logout')
        rejoined = join(3)
        check(first.wait(60) == 0 and rejoined.wait(30) == 0, 'Reconnect failed')
        server.wait(lambda d: d['connected'] == 0 and d['joins'] == d['leaves'] == 3, 'empty street')
        server.stop()
        if render:
            check(photo.exists() and photo.stat().st_mtime_ns > previous and photo.stat().st_size > 1000,
                  'Missing Road 5 capture')
        if lag:
            for log in logs:
                check('M4 network emulation' in log.read_text(errors='replace'), 'Missing packet simulation')
        a, b, c = map(frames, logs)
        check(a and b and c and all(f['count'] in (1, 2) for f in a + b + c), 'Missing or duplicate avatars')
        late = b[0]
        check(late['count'] == 2 and late['look'] == '7,3,2' and late['name'] == 'Nadia'
              and math.dist(late['peer'], a[0]['pos']) > .12
              and any(math.dist(late['peer'], f['pos']) < .01 for f in a if f['count'] == 1),
              'Late arrival did not receive the current outfit and position')
        for rows, name, look in [(a, 'Karim', '10,1,3'), (b, 'Nadia', '7,3,2')]:
            together = [f for f in rows if f['count'] == 2 and f['other'] != c[0]['actor']]
            check(together, 'No matching walkers before reconnect')
            check(all(f['name'] == name and f['actor'] != f['other'] for f in together), 'Wrong identity')
            check(any(f['walking'] and f['look'] == look for f in together), 'Missing movement or outfit')
            check(any(f['waving'] for f in together), 'Missed greeting')
            gaps = [math.dist(f['pos'], f['peer']) for f in together]
            peak = max(gaps)
            check(peak > gaps[0] + .75 and min(gaps[gaps.index(peak):]) < .95, 'Walk apart and back failed')
            print(f'{world} saw {name} in {len(gaps)} updates, separation {gaps[0]:.2f} to {peak:.2f} to {gaps[-1]:.2f}')
        returned = [f for f in a if f['count'] == 2 and f['other'] == c[0]['actor']]
        check(c[0]['actor'] != b[0]['actor'] and c[0]['other'] == a[0]['actor']
              and returned and returned[0]['look'] == '10,1,3', 'Bad reconnect')
        check(sql("SELECT count(*) FROM dhaka.characters WHERE world=:'world' AND dye>0 AND hair>0",
                  world=world) == '2', 'Changes did not persist')
    finally:
        for client in clients:
            if client.poll() is None:
                client.kill()
            client.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=17779)
    parser.add_argument('--render', action='store_true', help='render the first client offscreen')
    args = parser.parse_args()
    with cluster():
        for impaired in (False, True):
            exercise(Server(args.port), impaired, args.render and not impaired)
    print('M4 two-client Road 5 replay passed')
