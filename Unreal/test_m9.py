#!/usr/bin/env python3
"""Check lunch, flood delays, payroll interruption and reconciliation in a temporary cluster."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from server import ROOT, check
from test_m3 import cluster


def native(binary):
    names = ['Nadia', 'Karim', 'Maya']
    for name in names:
        create('business', name, name, 'Banasree')

    def run(phase):
        tokens = [] if phase == 'crash' else [ticket('business', name) for name in names]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)
        check(not sql("""SELECT world FROM dhaka.stalls JOIN
              (SELECT world,sum(delta) AS net,sum(cups) AS units FROM dhaka.stall_entries GROUP BY world)
              USING(world) WHERE cash<>net OR stock<>units"""), 'Till or inventory drift')
        check(not sql("""SELECT name FROM dhaka.characters c WHERE funds<>2500+
              coalesce((SELECT sum(wallet) FROM dhaka.stall_entries WHERE character_id=c.character_id),0)"""),
              'Wallet drift')

    sql("ALTER TABLE dhaka.stall_entries ADD CONSTRAINT fail_pay CHECK(kind<>'Wages')")
    run('lunch')
    check(sql("SELECT count(*) FROM dhaka.stall_shifts WHERE ended IS NULL") == '1', 'Lost outstanding shift')
    check(sql("""SELECT count(*) FROM dhaka.stall_entries WHERE kind='Sale' AND minute%1440=720
                 AND resident IS NOT NULL AND name<>'' AND delta=25""") == '1', 'Missing named lunch sale')
    check(sql("""SELECT count(*) FROM dhaka.stall_entries WHERE kind='Flood' AND minute%1440=720""") == '1',
          'No flood at noon')
    check(sql("""SELECT count(*) FROM dhaka.stall_entries WHERE kind='Delivery' AND minute%1440>720""") == '1',
          'Delivery repeated or not delayed')
    sql("ALTER TABLE dhaka.stall_entries DROP CONSTRAINT fail_pay")
    run('crash')
    check(sql("SELECT count(*) FROM dhaka.stall_entries WHERE kind='Wages' AND delta=-60") == '1',
          'Payroll failed to recover')
    run('staff')
    check(sql("SELECT count(*) FROM dhaka.stall_entries WHERE kind='Crowd'") == '1', 'Duplicate demand')
    run('verify')
    check(sql("""SELECT attended,delta,wallet FROM dhaka.stall_shifts
                 JOIN dhaka.stall_entries USING(shift) WHERE kind='Wages' ORDER BY shift""")
          == "360|-60|0\n60|-60|60\n1|-1|1", 'Incorrect pay or duplicate shift')
    check(sql("SELECT count(*) FROM dhaka.stall_entries WHERE kind='Lease'") == '2', 'Lease accrued debt')
    print('M9 empty-world lunch, flood, till, staff, player wages and payroll recovery passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path, required=True)
    with cluster():
        native(parser.parse_args().native)
