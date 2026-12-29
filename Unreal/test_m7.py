#!/usr/bin/env python3
"""Test the shared Road 5 fleet in a temporary, local PostgreSQL world."""
import argparse
from pathlib import Path
import re
import subprocess

from accounts import create, sql, ticket
from server import ROOT, SAVED, Server, check
from test_m3 import cluster


def native(binary):
    world = 'transit'
    names = ['Nadia', 'Karim', 'Maya']
    for name in names:
        create(world, name, name, 'Banasree')

    def run(phase):
        tokens = [ticket(world, name) for name in names]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)

    sql('ALTER TABLE dhaka.fares ADD CONSTRAINT reject_write CHECK(false) NOT VALID')
    run('reject')
    sql('ALTER TABLE dhaka.fares DROP CONSTRAINT reject_write')
    check(sql('SELECT sum(funds) FROM dhaka.characters') == '7500', 'Partial debit')
    run('disconnect')
    sql('ALTER TABLE dhaka.vehicles ADD CONSTRAINT reject_park CHECK(bay=1)')
    run('reject_park')
    sql('ALTER TABLE dhaka.vehicles DROP CONSTRAINT reject_park')
    check(sql('SELECT bay FROM dhaka.vehicles WHERE vehicle=1') == '1', 'Partial parking write')
    # Start a fresh service cycle for the timed transfer.
    sql('UPDATE dhaka.worlds SET tick=3072,saved_at=now()')
    run('trip')
    run('restart')
    check(sql('SELECT vehicle,bay FROM dhaka.vehicles ORDER BY vehicle') == '1|2\n2|2\n3|1', 'Fleet mismatch')
    check(sql('SELECT vehicle,count(*) FROM dhaka.fares GROUP BY vehicle ORDER BY vehicle') == '2|1\n3|2',
          'Missing or duplicated fares')
    check(sql('''SELECT count(*) FROM dhaka.fares f JOIN dhaka.characters c USING(character_id)
                 WHERE c.funds=f.balance AND f.price=2500-c.funds''') == '3', 'Fare reconciliation failed')
    check(sql("""SELECT count(*) FROM dhaka.fares f JOIN dhaka.receipts r USING(receipt_id)
                 WHERE r.character_id=f.character_id AND r.delta=-f.price AND r.balance=f.balance""") == '3'
          and sql('SELECT merchant,balance FROM dhaka.tills ORDER BY merchant') == 'Bus|20\nRickshaw|140',
          'Missing fare credit or receipt')
    # At 08:48 a scheduled resident boards at Road 5. Fill the remaining
    # seats with authenticated riders, leaving one for the competing pair.
    for index in range(35):
        name = f'Rider{index}'
        names.append(name)
        create(world, name, name, 'Banasree')
    sql('UPDATE dhaka.worlds SET tick=6144,saved_at=now()')
    run('rush')
    print('M7 native seat race, disconnect, rollback, round trip and parked restart passed')


def exercise(server, packaged, render):
    world = 'road5-transit'
    owner = create(world, 'Nadia', 'Nadia', 'Banasree')
    create(world, 'Karim', 'Karim', 'Banasree')
    clients = []

    def join(name, index):
        log = SAVED / f'{server.port}-m7-{index}.log'
        client = server.walk(ticket(world, name), log, index, packaged=packaged, render=render)
        clients.append(client)
        return client, log

    def finish(pair, timeout=65):
        client, log = pair
        check(client.wait(timeout) == 0, f'Client failed. See {log}')
        return log.read_text(errors='replace')

    def pair(first, timeout):
        driver = join('Nadia', first)
        server.wait(lambda d: d['connected'] == 1, 'driver arrival')
        guest = join('Karim', first + 1)
        left, right = finish(driver, timeout), finish(guest)
        server.wait(lambda d: d['connected'] == 0, 'both logouts')
        return left, right

    try:
        server.start(world, durable=True)
        driver, guest = pair(16, 60)
        check('ride=1 seat=1 stop=0 car=0' in driver and 'ride=1 seat=2 stop=0 car=0' in guest
              and 'ride=0 seat=0 stop=1 car=1 driver=0 guest=0' in guest.split('ride=1 seat=2')[-1],
              'Driver disconnect left an unsafe passenger or occupied seat')
        server.stop()
        # Begin at the start of a scheduled departure cycle. No client can change time.
        sql('UPDATE dhaka.worlds SET tick=3072,saved_at=now()')
        first = server.start(world, durable=True)
        driver, guest = pair(12, 265)
        check('reply=Parked at Hatirjheel' in driver and 'ride=1 seat=2' in guest, 'Sedan trip failed')
        pattern = re.compile(r'M7 tick=(\d+) self=\d+ ride=([13]) seat=(\d+).*?pos=(\S+)')
        trips = [{int(t): (vehicle, seat, pos) for t, vehicle, seat, pos in pattern.findall(log)}
                 for log in (driver, guest)]
        for vehicle in ('1', '3'):
            shared = [t for t in trips[0].keys() & trips[1].keys() if trips[0][t][0] == trips[1][t][0] == vehicle]
            check(len({trips[0][t][2] for t in shared}) > 100 and
                  all(trips[0][t][1] != trips[1][t][1] and trips[0][t][2] == trips[1][t][2] for t in shared),
                  'Inconsistent seats or movement')
            print(len(shared), 'matching trip snapshots for vehicle', vehicle, flush=True)
        for log in (driver, guest):
            check('ride=0 seat=0 stop=1 car=2' in log.split('ride=3')[-1] and 'wallet=2490' in log,
                  'Expected a safe Road 5 return and one fare')
        server.stop()
        resumed = server.start(world, durable=True)
        check(first['instance'] != resumed['instance'], 'Expected restart')
        returned = finish(join('Nadia', 14))
        check('ride=0 seat=0 stop=1 car=2 driver=0 guest=0' in returned and 'wallet=2490' in returned,
              'Lost parked sedan or stale seat')
        hired = finish(join('Karim', 15))
        check('ride=2 seat=1' in hired and 'reply=Paid Tk' in hired, 'No hired ride')
        server.stop()
        check(sql('SELECT owner,bay FROM dhaka.vehicles WHERE vehicle=1') == owner + '|2', 'Wrong parked car')
        check(sql('SELECT count(*) FROM dhaka.fares') == '3' and
              sql('SELECT sum(funds)+(SELECT sum(price) FROM dhaka.fares) FROM dhaka.characters') == '5000',
              'Fare reconciliation failed')
        print('M7 disconnect, sedan to Hatirjheel, return bus, parked restart and rickshaw passed')
    finally:
        for client in clients:
            if client.poll() is None:
                client.kill()
            client.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path)
    parser.add_argument('--port', type=int, default=17782)
    parser.add_argument('--packaged', action='store_true')
    parser.add_argument('--render', action='store_true')
    args = parser.parse_args()
    with cluster():
        if args.native:
            native(args.native)
        else:
            exercise(Server(args.port), args.packaged, args.render)
