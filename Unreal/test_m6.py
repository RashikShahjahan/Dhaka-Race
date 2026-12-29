#!/usr/bin/env python3
"""Private PostgreSQL and two-client tests for the Road 5 apartments."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from server import ROOT, SAVED, Server, check
from test_m3 import cluster


def away(world, days):
    sql("""UPDATE dhaka.worlds SET saved_at=now()-(:'days'::integer * interval '11520 seconds')
           WHERE world=:'world'""", world=world, days=days)


def native(binary):
    world = 'homes'
    for name in ['Nadia', 'Karim', 'Maya']:
        create(world, name, name, 'Banasree')

    def run(phase):
        tokens = [ticket(world, name) for name in ['Nadia', 'Karim', 'Maya']]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)

    run('start')
    away(world, 2)
    run('grace')
    away(world, 5)
    for table, phase in [('rent_payments', 'reject_payment'), ('inventory', 'reject_transfer')]:
        sql(f'ALTER TABLE dhaka.{table} ADD CONSTRAINT reject_write CHECK(false) NOT VALID')
        run(phase)
        sql(f'ALTER TABLE dhaka.{table} DROP CONSTRAINT reject_write')
        check(sql("SELECT funds FROM dhaka.characters WHERE name='Nadia'") == '2480' and
              sql("SELECT item FROM dhaka.pantry") == 'milk-tea' and
              sql("SELECT count(*) FROM dhaka.inventory") == '0', 'Partial home transaction')
    run('week')
    run('paid')
    check(sql('SELECT count(*) FROM dhaka.rent_payments') == '1', 'Duplicate rent payment')
    check(sql('SELECT count(*) FROM dhaka.inventory') == '1', 'Lost or duplicated tea')
    check(sql("""SELECT count(*) FROM dhaka.rent_payments p JOIN dhaka.receipts r USING(receipt_id)
                 JOIN dhaka.tills t ON t.world=r.world AND t.merchant=r.kind
                 WHERE r.kind='Rent' AND r.delta=-p.paid AND t.balance=p.paid""") == '1',
          'Rent receipt or landlord balance mismatch')
    print('M6 lease, keys, pantry, grace, capped rent and settlement passed')


def exercise(server, packaged, render):
    world = 'road5-homes'
    names = {create(world, name, name, 'Banasree'): name for name in ('Nadia', 'Karim')}
    # One identical bag per client so either character can win the race.
    sql("""INSERT INTO dhaka.inventory SELECT character_id,0,'milk-tea'
           FROM dhaka.characters WHERE world=:'world'""", world=world)
    clients = []

    def join(name, index):
        log = SAVED / f'{server.port}-m6-{index}-{name}.log'
        client = server.walk(ticket(world, name), log, index, packaged=packaged, render=render and index != 11)
        clients.append(client)
        return client, log

    def finish(pair):
        client, log = pair
        check(client.wait(65) == 0, f'Client failed. See {log}')
        return log.read_text(errors='replace')

    try:
        server.start(world, durable=True)
        first = join('Nadia', 9)
        server.wait(lambda d: d['connected'] == 1, 'first arrival')
        second = join('Karim', 10)
        logs = {'Nadia': finish(first), 'Karim': finish(second)}
        server.stop()
        host = names[sql('SELECT owner FROM dhaka.leases WHERE unit=1')]
        guest = next(name for name in logs if name != host)
        check('reply=Leased 1A' in logs[host] and 'reply=Lease unavailable' in logs[guest],
              'Expected one winning claim')
        check('access=4 unit=1 nearby=1 decor=4 keys=1 pantry=1 bag=0' in logs[host] and
              'access=3 unit=1 nearby=1 decor=4 keys=0 pantry=0 bag=1' in logs[guest],
              'Missing shared furnishings or private pantry')
        check('reply=Private pantry' in logs[guest] and 'reply=Entry denied' in logs[guest]
              and 'reply=Key revoked' in logs[host], 'Failed permission checks')
        check(sql('SELECT count(*) FROM dhaka.guest_keys') == '0' and
              sql('SELECT item FROM dhaka.pantry') == 'milk-tea' and
              sql('SELECT item FROM dhaka.inventory') == 'milk-tea', 'Bad storage or keys')
        away(world, 7)
        server.start(world, durable=True)
        visitor = finish(join(guest, 11))
        owner = finish(join(host, 11))
        server.stop()
        daily = int(sql('SELECT daily FROM dhaka.leases'))
        check('reply=Entry denied' in visitor and 'unit=1' not in visitor and
              'access=4 unit=1 nearby=0 decor=4 keys=0 pantry=1 bag=0 days=7 ' +
              f'daily={daily} due={3 * daily}' in owner, 'Bad home state after seven days')
        print(f'M6 passed. {host} leased 1A, {guest} visited and decorated. '
              f'Pantry secure, key revoked, week capped at Tk {3 * daily}.')
    finally:
        for client in clients:
            if client.poll() is None:
                client.kill()
            client.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path)
    parser.add_argument('--port', type=int, default=17781)
    parser.add_argument('--packaged', action='store_true')
    parser.add_argument('--render', action='store_true')
    args = parser.parse_args()
    with cluster():
        if args.native:
            native(args.native)
        else:
            exercise(Server(args.port), args.packaged, args.render)
