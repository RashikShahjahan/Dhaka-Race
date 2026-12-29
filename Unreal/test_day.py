#!/usr/bin/env python3
"""Exercise home routines and both M11 dinner venues in a private cluster."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from recovery import reconcile
from server import ROOT, check
from test_m3 import cluster


def native(binary):
    names = ['Nadia', 'Karim']
    for name in names:
        create('daily', name, name, 'Banasree')

    def run(phase):
        tokens = [ticket('daily', name) for name in names]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)
        reconcile()
        check(not sql("""WITH all_food AS (
              SELECT item FROM dhaka.inventory UNION ALL SELECT item FROM dhaka.pantry
              UNION ALL SELECT item FROM dhaka.consumption)
              SELECT item FROM (SELECT item,count(*) AS owned FROM all_food GROUP BY item) stock
              FULL JOIN (SELECT item,count(*) AS bought FROM dhaka.receipts GROUP BY item) sales USING(item)
              WHERE bought IS DISTINCT FROM owned"""), 'Missing or duplicated food')

    run('morning')
    sql("ALTER TABLE dhaka.consumption ADD CONSTRAINT reject_meal CHECK (false) NOT VALID")
    run('reject')
    sql("ALTER TABLE dhaka.consumption DROP CONSTRAINT reject_meal")
    run('evening')
    check(sql("""SELECT count(*) FROM dhaka.events e WHERE e.state='met'
                 AND e.guest_arrived=e.host_arrived+1 AND
                 (SELECT count(*) FROM dhaka.consumption c JOIN dhaka.receipts r USING(receipt_id)
                  WHERE c.event_id=e.event_id AND c.character_id=r.character_id
                  AND c.item=r.item AND r.price>0)=2""") == '2', 'Wrong arrival or shared bills')
    check(sql('SELECT count(*) FROM dhaka.consumption') == '6', 'Incorrect food history')
    print('M14 mixed pantry, breakfast, shower, sleep, dinner bills, rollback and restart passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path, required=True)
    args = parser.parse_args()
    with cluster():
        native(args.native)
