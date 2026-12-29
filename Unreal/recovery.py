"""Back up a Dhaka schema or clone a trusted archive to a new, isolated database."""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time
import uuid

from accounts import ROOT, pg_bin, sql


@contextmanager
def database(name):
    previous = os.environ['PGDATABASE']
    os.environ['PGDATABASE'] = name
    try:
        yield
    finally:
        os.environ['PGDATABASE'] = previous


def checksum(path):
    with path.open('rb') as source:
        return hashlib.file_digest(source, 'sha256').hexdigest()


def backup(directory):
    if not os.environ.get('PGDATABASE'):
        raise RuntimeError('Set PGDATABASE to the source database')
    folder = directory / (time.strftime('%Y%m%d-%H%M%S', time.gmtime()) + '-' + uuid.uuid4().hex[:10])
    folder.mkdir(mode=0o700, parents=True)
    archive = folder / 'world.dump'
    # pg_dump uses one consistent snapshot across all worlds and ledgers.
    # Never restore a valid one-time login ticket.
    subprocess.run([pg_bin('pg_dump'), '-Fc', '-n', 'dhaka', '--exclude-table-data=dhaka.tickets',
                    '--no-acl', '-f', archive], check=True)
    meta = {'sha256': checksum(archive), 'completed': time.time(), 'source': os.environ['PGDATABASE']}
    (folder / 'manifest.json').write_text(json.dumps(meta) + '\n')
    return folder


def restore(folder):
    archive = folder / 'world.dump'
    if checksum(archive) != json.loads((folder / 'manifest.json').read_text())['sha256']:
        raise ValueError('Backup checksum mismatch')
    name = 'dhaka_restore_' + uuid.uuid4().hex
    subprocess.run([pg_bin('createdb'), '--maintenance-db', os.environ['PGDATABASE'],
                    '--template=template0', name], check=True)
    # No option to overwrite a live database. Print even if the load fails.
    print('New database', name, flush=True)
    with database(name):
        subprocess.run([pg_bin('pg_restore'), '--single-transaction', '--no-owner', '--no-acl',
                        '-d', name, archive], check=True)
        if sql('SELECT count(*) FROM dhaka.tickets') != '0':
            raise RuntimeError('Unexpected active tickets in clone')
        if sql("SELECT to_regclass('dhaka.releases')"):
            sql("UPDATE dhaka.releases SET mode='maintenance'")
    return name


def upgrade():
    # The M8 schema is the common prefix of the one development schema.
    # Only apply the additive tail on a restored copy, never the source.
    if sql("SELECT current_database() ~ '^dhaka_restore_[a-f0-9]{32}$'") != 't':
        raise ValueError('Upgrade a restored copy only')
    schema = (ROOT / 'Online/schema.sql').read_text()
    sql("""LOCK TABLE dhaka.worlds IN ACCESS EXCLUSIVE MODE NOWAIT;
           DO $$ BEGIN
           IF EXISTS (SELECT FROM dhaka.worlds WHERE NOT pg_try_advisory_xact_lock(314159,hashtext(world)))
           THEN RAISE EXCEPTION 'Stop restored worlds first'; END IF;
           END $$;
           DELETE FROM dhaka.tickets;
        """ + schema[schema.index('-- M14.'):])


def reconcile():
    discrepancies = sql("""
        WITH money AS (
          SELECT character_id, delta, CASE WHEN kind IN ('Deposit','Withdrawal') THEN -delta ELSE 0 END AS bank
          FROM dhaka.receipts UNION ALL SELECT peer,-delta,0 FROM dhaka.receipts WHERE peer IS NOT NULL
          UNION ALL SELECT character_id,wallet,0 FROM dhaka.stall_entries WHERE character_id IS NOT NULL
        ), totals AS (SELECT character_id,sum(delta) AS cash,sum(bank) AS bank FROM money GROUP BY 1),
        sellers AS (SELECT world,kind AS merchant,sum(price) AS paid FROM dhaka.receipts
                    WHERE kind NOT IN ('Trade','Withdrawal','Deposit') GROUP BY 1,2),
        items AS (
          SELECT world,item,1 AS qty FROM dhaka.inventory JOIN dhaka.characters USING(character_id)
          UNION ALL SELECT world,item,1 FROM dhaka.pantry
          UNION ALL SELECT world,item,1 FROM dhaka.consumption
          UNION ALL SELECT world,item,-1 FROM dhaka.receipts WHERE batch IS NOT NULL
          UNION ALL SELECT world,'milk-tea',-1 FROM dhaka.stall_entries WHERE kind='Takeaway'
        ), batches AS (
          SELECT world,merchant,item,batch,sold FROM dhaka.shop_batches
          UNION ALL SELECT world,'Tong','milk-tea',hour,sold FROM dhaka.tea_batches
        )
        SELECT 'wallet '||character_id FROM dhaka.characters LEFT JOIN totals USING(character_id)
          WHERE funds<>2500+coalesce(cash,0) OR savings<>coalesce(bank,0)
        UNION ALL SELECT 'till '||world||' '||merchant FROM dhaka.tills FULL JOIN sellers USING(world,merchant)
          WHERE balance IS DISTINCT FROM paid
        UNION ALL SELECT 'item '||world||' '||item FROM items GROUP BY world,item HAVING sum(qty)<>0
        UNION ALL SELECT 'batch '||world||' '||item||' '||batch FROM batches RIGHT JOIN
          (SELECT world,kind AS merchant,item,batch,count(*) AS paid FROM dhaka.receipts
           WHERE batch IS NOT NULL GROUP BY 1,2,3,4) sales USING(world,merchant,item,batch)
          WHERE coalesce(sold,0)<paid
        UNION ALL SELECT 'stall '||world FROM dhaka.stalls LEFT JOIN
           (SELECT world,sum(delta) AS cash_in,sum(cups) AS delivered FROM dhaka.stall_entries GROUP BY 1)
           USING(world) WHERE cash IS DISTINCT FROM cash_in OR stock IS DISTINCT FROM delivered;
    """)
    if discrepancies:
        raise RuntimeError('Unreconciled balances\n' + discrepancies)
    return sql("SELECT count(*),coalesce(sum(funds+savings),0),(SELECT count(*) FROM dhaka.receipts) FROM dhaka.characters")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    save = commands.add_parser('backup')
    save.add_argument('directory', type=Path)
    save.add_argument('--every', type=int, help='Repeat at this interval in seconds')
    commands.add_parser('restore').add_argument('folder', type=Path)
    commands.add_parser('upgrade-m8')
    commands.add_parser('reconcile')
    args = parser.parse_args()
    if args.action == 'backup':
        if args.every is not None and args.every < 60:
            parser.error('Use at least 60 seconds between backups')
        while True:
            print(backup(args.directory), flush=True)
            if not args.every:
                break
            time.sleep(args.every)
    elif args.action == 'restore':
        restore(args.folder)
    elif args.action == 'upgrade-m8':
        upgrade()
    else:
        print('Characters | wallet + savings | receipts', reconcile())
