#!/usr/bin/env python3
"""Verify exchange conservation in a private PostgreSQL world."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from server import ROOT, SAVED, Server, check
from test_m3 import cluster


def reconcile(total):
    check(sql("""SELECT sum(funds+savings)+(SELECT coalesce(sum(balance),0) FROM dhaka.tills)
                 FROM dhaka.characters""") == str(total), 'Money lost or duplicated')
    check(sql("""SELECT count(*) FROM dhaka.characters c WHERE funds <> 2500 +
                 coalesce((SELECT sum(CASE WHEN character_id=c.character_id THEN delta ELSE -delta END)
                 FROM dhaka.receipts WHERE character_id=c.character_id OR peer=c.character_id),0)
                 OR savings <> coalesce((SELECT sum(-delta) FROM dhaka.receipts WHERE character_id=c.character_id
                 AND kind IN ('Deposit','Withdrawal')),0)""") == '0', 'Wallet statement mismatch')
    check(not sql("""SELECT merchant FROM dhaka.tills FULL JOIN
                     (SELECT kind AS merchant,sum(price) AS paid FROM dhaka.receipts
                      WHERE kind NOT IN ('Trade','Withdrawal','Deposit') GROUP BY kind) USING(merchant)
                     WHERE balance IS DISTINCT FROM paid"""), 'Till mismatch')
    check(not sql("""SELECT item FROM (SELECT item,count(*) AS owned FROM dhaka.inventory GROUP BY item) i
                     FULL JOIN (SELECT item,count(*) AS bought FROM dhaka.receipts WHERE batch IS NOT NULL
                     GROUP BY item) p USING(item) WHERE owned IS DISTINCT FROM bought"""), 'Item mismatch')
    check(not sql("""WITH stock AS (SELECT * FROM dhaka.shop_batches UNION ALL
                     SELECT world,'Tong','milk-tea',hour,sold FROM dhaka.tea_batches)
                     SELECT item FROM stock FULL JOIN (SELECT world,kind AS merchant,item,batch,count(*) AS sales
                     FROM dhaka.receipts WHERE batch IS NOT NULL GROUP BY world,kind,item,batch) r
                     USING(world,merchant,item,batch) WHERE sold IS DISTINCT FROM coalesce(sales,0)"""),
          'Stock mismatch in player-only fixture')


def native(binary):
    names = ['Nadia', 'Karim', 'Maya']
    for name in names:
        create('market', name, name, 'Banasree')

    def run(phase):
        tokens = [ticket('market', name) for name in names]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)
        reconcile(7500)

    sql("ALTER TABLE dhaka.receipts ADD CONSTRAINT reject_bank CHECK (kind<>'Deposit')")
    run('bank_failure')
    sql('ALTER TABLE dhaka.receipts DROP CONSTRAINT reject_bank')
    run('setup')
    sql("ALTER TABLE dhaka.receipts ADD CONSTRAINT reject_trade CHECK (kind<>'Trade')")
    run('reject')
    sql('ALTER TABLE dhaka.receipts DROP CONSTRAINT reject_trade')
    run('commit')
    run('restart')
    check(sql('SELECT count(*) FROM dhaka.receipts') == '10', 'Duplicate or lost receipt')
    print('M8 bank race, shops, bag limits, revisions, cancellation, disconnect, rollback and restart passed')


def exercise(server, packaged, render):
    world = 'road5-market'
    names = ['Nadia', 'Karim']
    for name in names:
        create(world, name, name, 'Banasree')
    clients = []

    def join(name, index):
        log = SAVED / f'{server.port}-m8-{index}.log'
        client = server.walk(ticket(world, name), log, index, packaged=packaged, render=render)
        clients.append(client)
        return client, log

    def finish(pair, name):
        client, log = pair
        check(client.wait(75) == 0, f'Client failed. See {log}')
        text = log.read_text(errors='replace')
        row = sql("""SELECT funds,savings,item FROM dhaka.characters JOIN dhaka.inventory USING(character_id)
                     WHERE name=:'name'""", name=name).split('|')
        check(len(row) == 3 and row[1] == '50' and (row[2] == 'milk-tea') == (name == 'Karim'),
              f'Wrong inventory for {name}')
        state = f'wallet={row[0]} savings=50 bag=1 tea={int(name == "Karim")} partner=0 revision=0 confirmed=0,0 receipts=4'
        label = 'Trade with Karim   +Tk 50' if name == 'Nadia' else 'Trade with Nadia   -Tk 50'
        statement = next((line.split('M8 statement=')[1] for line in text.splitlines() if 'M8 statement=' in line), '')
        check(state in text and label in statement and '+' + row[2] in statement, f'Bad private report. See {log}')
        print(name, statement, flush=True)
        return statement

    try:
        first = server.start(world, durable=True)
        left = join('Nadia', 18)
        server.wait(lambda d: d['connected'] == 1, 'Nadia arriving first')
        right = join('Karim', 19)
        a, b = finish(left, 'Nadia'), finish(right, 'Karim')
        check(a.split()[0] == b.split()[0], 'Players saw different trade receipts')
        server.wait(lambda d: d['connected'] == 0, 'both logouts')
        server.stop()
        resumed = server.start(world, durable=True)
        check(first['instance'] != resumed['instance'], 'Expected restart')
        check(finish(join('Karim', 20), 'Karim') == b and finish(join('Nadia', 21), 'Nadia') == a,
              'Receipt changed after restart')
        server.stop()
        reconcile(5000)
        check(sql('SELECT count(*) FROM dhaka.receipts') == '7', 'Lost or duplicated exchanges')
        print('M8 two-client shopping, withdrawals, confirmed trade and restart passed')
    finally:
        for client in clients:
            if client.poll() is None:
                client.kill()
            client.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path)
    parser.add_argument('--port', type=int, default=17783)
    parser.add_argument('--packaged', action='store_true')
    parser.add_argument('--render', action='store_true')
    args = parser.parse_args()
    with cluster():
        if args.native:
            native(args.native)
        else:
            exercise(Server(args.port), args.packaged, args.render)
