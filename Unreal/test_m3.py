#!/usr/bin/env python3
"""Exercise M3 in a private, temporary PostgreSQL cluster with no TCP listener."""
import argparse
from contextlib import contextmanager
import os
from pathlib import Path
import subprocess
import tempfile
import uuid

import accounts
from accounts import create, pg_bin, sql, ticket
from server import ROOT, Server, check


@contextmanager
def cluster():
    with tempfile.TemporaryDirectory(prefix='dhaka-', dir='/tmp') as directory:
        # Isolate all libpq defaults, including any personal PG service.
        for key in list(os.environ):
            if key.startswith('PG') and key not in ('PG_BIN', 'PG_INCLUDE'):
                del os.environ[key]
        os.environ.update(PGHOST=directory, PGDATABASE='postgres', PGUSER='dhaka_test', PGPORT='5432')
        data = Path(directory) / 'data'
        subprocess.run([pg_bin('initdb'), '-D', data, '-U', 'dhaka_test', '-A', 'trust',
                        '--no-locale', '-E', 'UTF8'], stdout=subprocess.DEVNULL, check=True)
        ctl = [pg_bin('pg_ctl'), '-D', data, '-w']
        subprocess.run([*ctl, '-l', Path(directory) / 'postgres.log',
                        '-o', f"-k {directory} -h ''", 'start'], check=True)
        try:
            accounts.init()
            yield Path(directory)
        finally:
            subprocess.run([*ctl, '-m', 'fast', 'stop'], check=True)


def engine(port):
    server = Server(port)
    world = 'm3-network'
    a = create(world, 'alpha', 'Nadia', 'Banasree', 7)
    b = create(world, 'beta', 'Karim', 'Adabar', 10)
    order = uuid.uuid4()

    def probe(login, expected, purchase=None):
        lines = server.probe(ticket(world, login), purchase)
        print(*lines, sep='\n', flush=True)
        check(expected in lines, 'Incorrect character state')
        server.wait(lambda d: d['connected'] == 0 and d['leaves'] == d['joins'], 'authenticated logout')
        return next((line for line in lines if line.startswith('Order ')), None)

    try:
        first = server.start(world, durable=True)
        check(first['durable'], 'World started in guest mode')
        receipt = probe('alpha', f'Character {a} name=Nadia home=Banasree design=7 funds=2500 bag=[]', order)
        check('item=milk-tea price=20 balance=2480' in receipt, 'Bad receipt')
        unchanged = f'Character {b} name=Karim home=Adabar design=10 funds=2500 bag=[]'
        probe('beta', unchanged)
        stopped = server.stop()
        resumed = server.start(world, durable=True)
        check(resumed['instance'] != first['instance'] and resumed['tick'] > stopped['tick']
              and resumed['schedule_minute'] == resumed['minute'], 'World did not resume')
        probe('beta', unchanged)
        again = probe('alpha', f'Character {a} name=Nadia home=Banasree design=7 funds=2480 bag=[milk-tea]', order)
        check(again == receipt and sql('SELECT count(*) FROM dhaka.receipts') == '1'
              and sql('SELECT sum(sold) FROM dhaka.tea_batches') == '1', 'Duplicate order')
        server.stop()
        print('M3 Unreal authenticated restart and purchase replay passed')
    finally:
        server.cleanup()


def native(binary, directory):
    import bake
    world = 'm3-native'
    a = create(world, 'alpha', 'Nadia', 'Banasree', 7)
    b = create(world, 'beta', 'Karim', 'Adabar', 10)
    create('other', 'alpha', 'Farah', 'Rampura')
    original = ROOT / 'Content/Runtime/Dhaka.dhk'
    alternate = directory / 'reordered.dhk'
    with tempfile.TemporaryDirectory(dir=ROOT / 'Intermediate/Dhaka') as work:
        bake.build(ROOT / 'Data', Path(work), alternate, place_key=lambda p: p['name'])

    names = [p['name'] for p in bake.table(ROOT / 'Data/City', 'places')['places']]
    indices = [str(names.index(name)) for name in ('Banasree', 'Adabar')]

    def run(mode, archive, *tickets):
        subprocess.run([binary, mode, archive, a, b, *indices], input='\n'.join(tickets) + '\n', text=True, check=True)

    expired = ticket(world, 'alpha')
    sql("UPDATE dhaka.tickets SET expires=now()-interval '1 second'")
    run('first', original, expired, ticket('other', 'alpha'), ticket(world, 'alpha'),
        ticket(world, 'alpha'), ticket(world, 'beta'), ticket(world, 'alpha'))
    run('recover', alternate, ticket(world, 'alpha'))
    # Simulated downtime crosses exactly one midnight. No need to wait two hours.
    sql("UPDATE dhaka.worlds SET saved_at=now()-interval '7680 seconds' WHERE world='m3-native'")
    run('resume', alternate, ticket(world, 'beta'), ticket(world, 'alpha'))
    check(sql('SELECT count(*) FROM dhaka.receipts') == '2', 'Replay charged twice')
    sql("UPDATE dhaka.worlds SET saved_at=now()-interval '3840 seconds' WHERE world='m3-native'")
    # Break only receipt insertion, after the wallet debit and bag write.
    sql("ALTER TABLE dhaka.receipts ADD CONSTRAINT reject_sale CHECK (false) NOT VALID")
    run('failure', alternate, ticket(world, 'alpha'))
    check(sql("SELECT funds FROM dhaka.characters WHERE character_id=:'id'", id=a) == '2460'
          and sql('SELECT count(*) FROM dhaka.inventory') == '2'
          and sql('SELECT sum(sold) FROM dhaka.tea_batches') == '2', 'Failed order was not rolled back')
    print('M3 PostgreSQL rollback passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path)
    parser.add_argument('--port', type=int, default=17778)
    args = parser.parse_args()
    with cluster() as folder:
        if args.native:
            native(args.native, folder)
        else:
            engine(args.port)
