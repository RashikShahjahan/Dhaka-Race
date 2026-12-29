#!/usr/bin/env python3
"""Exercise shared calendar and matches inside a disposable PostgreSQL cluster."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from server import ROOT, check
from test_m3 import cluster


def native(binary):
    names = ['Nadia', 'Karim', 'Maya']
    for name in names:
        create('events', name, name, 'Banasree')

    def run(phase, *fields):
        tokens = [ticket('events', name) for name in names[:2]]
        if phase == 'matches':
            tokens.extend(ticket('events', name) for name in ['Maya', 'Maya', 'Karim'])
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join([*tokens, *fields]) + '\n', text=True, check=True)

    run('matches')
    check(sql("SELECT count(*),sum(delta),sum(cups) FROM dhaka.stall_entries WHERE kind='Crowd'")
          == '1|20|-1', 'Expected one spectator-driven tea sale')
    check(sql("SELECT count(*) FROM dhaka.events WHERE state='live' AND home_pick=1") == '1',
          'Mid-match exit did not preserve the pending choice')
    interrupted = sql("SELECT event_id FROM dhaka.events WHERE state='live'")
    run('restart', interrupted)
    run('restart', interrupted)
    check(sql("""SELECT state,home_points,away_points,coalesce(name,'-') FROM dhaka.events
                 LEFT JOIN dhaka.characters ON winner=character_id WHERE kind='cricket' ORDER BY event_id""")
          == 'score|12|0|Nadia\nforfeit|4|0|Nadia\nabandoned|0|0|-', 'Lost or duplicate cricket result')
    check(sql("SELECT count(*) FROM dhaka.events WHERE home_pick+away_pick<>0") == '0',
          'Closed events retained hidden choices')
    for kind in ['dinner', 'cup', 'festival']:
        # Move only this isolated world checkpoint to the actual scheduled city date.
        key = sql("""UPDATE dhaka.worlds w SET tick=(starts-480)::bigint*128,saved_at=clock_timestamp()
                     FROM dhaka.events e WHERE e.world=w.world AND kind=:'kind' RETURNING event_id""", kind=kind)
        run(kind, key)
    sql("""UPDATE dhaka.worlds SET tick=((480+tick/128)/1440*1440+19*60-480)*128,
           saved_at=clock_timestamp()""")
    run('rampura')
    check(sql("""SELECT guest_arrived-host_arrived,finished-guest_arrived FROM dhaka.events
                 WHERE venue='Rampura kitchen' AND state='met'""") == '1|0', 'Wrong dinner arrivals')
    check(sql("SELECT count(*) FROM dhaka.events WHERE finished IS NULL") == '0', 'Stale events')
    print('M11 matches, spectator travel, stall sale, disconnect, crash, dinner, cup and festival passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path, required=True)
    args = parser.parse_args()
    with cluster():
        native(args.native)
