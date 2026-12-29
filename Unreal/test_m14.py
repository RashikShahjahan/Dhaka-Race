"""Rehearse upgrades, interrupted sales, backup recovery and private release."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import statistics
import subprocess
import time
from unittest.mock import patch

from accounts import ROOT, create, pg_bin, sql, ticket
from recovery import backup, database, reconcile, restore, upgrade
from release import configure, invite, recover
from server import Server, SAVED, check, wait_for
from test_m3 import cluster

WORLD = 'pilot'


def stage():
    for login in ['Nadia', 'Karim', 'Rafi', 'Maya']:
        create(WORLD, login, login, 'Banasree')
    configure(WORLD, 'invited', 2, 'Rehearsal', 'Pilot desk')
    for login in ['Nadia', 'Karim', 'Rafi']:
        invite(WORLD, login)


def rehearsal(binary, folder):
    # Use the same current schema's unchanged M8 prefix for an existing save.
    subprocess.run([pg_bin('createdb'), 'old_pilot'], check=True)
    with database('old_pilot'):
        places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
        sql((ROOT / 'Online/schema.sql').read_text().split('-- M14.')[0], places=json.dumps(places))
        original = create(WORLD, 'legacy', 'Maya', 'Banasree')
        old = backup(folder)
    with database(restore(old)):
        upgrade()
        check(sql('SELECT character_id FROM dhaka.characters') == original, 'Upgrade changed identity')
        check(reconcile() == '1|2500|0', 'Upgrade changed wallet')
    with database(restore(old)):
        check(sql("SELECT to_regclass('dhaka.releases')") == '' and
              sql('SELECT character_id FROM dhaka.characters') == original, 'M8 rollback failed')

    stage()
    for mode, cap in [('public', 2), ('invited', 3)]:
        try:
            configure(WORLD, mode, cap, 'Test', 'Desk')
        except ValueError:
            pass
        else:
            raise RuntimeError('Unmeasured release allowed')

    # Public-mode checks run against a synthetic module in a temporary
    # database with no game server or TCP listener. Never issue a real approval.
    from community import assign
    with patch('release.ROOT', folder):
        module = folder / 'Binaries/Mac/libUnrealEditor-DhakaLife.dylib'
        module.parent.mkdir(parents=True)
        module.write_bytes(b'rehearsal')
        evidence = folder / 'operator.json'
        report = dict(world=WORLD, build='Mac-' + hashlib.sha256(module.read_bytes()).hexdigest()[:16],
                      packaged_players=2, invited_playtest=True, separate_machines=True, ordinary_day=True,
                      backup_restore=True, rollback=True, moderator_coverage=True, protected_transport=False)
        for reason in ['protected_transport', 'moderation coverage']:
            evidence.write_text(json.dumps(report))
            try:
                configure(WORLD, 'public', 2, 'Test', 'Desk', evidence)
            except ValueError as error:
                check(reason in str(error), 'Unexpected admission failure')
            else:
                raise RuntimeError('Unprepared world admitted')
            report['protected_transport'] = True
        assign(WORLD, 'Maya', 'moderator', 'Synthetic rehearsal')
        configure(WORLD, 'public', 2, 'Test', 'Desk', evidence)
        check(sql('SELECT mode FROM dhaka.releases') == 'public', 'Admission did not change')
        configure(WORLD, 'invited', 2, 'Rehearsal', 'Pilot desk')

    def tokens(*names):
        return [ticket(WORLD, name) for name in names]

    def run(phase, keys):
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(keys) + '\n', check=True, text=True)

    run('start', tokens('Maya', 'Nadia', 'Karim', 'Rafi'))
    check(reconcile() == '4|9480|1', 'Bad pilot ledger')
    with subprocess.Popen([binary, ROOT / 'Content/Runtime/Dhaka.dhk', 'recovery'],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as active:
        active.stdin.write(ticket(WORLD, 'Nadia') + '\n')
        active.stdin.flush()
        check(active.stdout.readline().strip() == 'Signed in', 'No session to revoke')
        replacement = recover(WORLD, 'Nadia', 'Authenticated support call')
        active.communicate('rotate\n' + replacement + '\n', timeout=10)
        check(active.returncode == 0, 'Recovery did not revoke the active generation')
    configure(WORLD, 'maintenance', 2, 'Restarting', 'Pilot desk')
    run('closed', tokens('Nadia'))
    ticket(WORLD, 'Nadia')
    snapshot = backup(folder)
    configure(WORLD, 'invited', 2, 'Open', 'Pilot desk')

    # Stop the process while its transaction is waiting to credit the till.
    # This happens after wallet debit and inventory insertion.
    lock = subprocess.Popen([pg_bin('psql'), '-XqAt'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    try:
        lock.stdin.write("BEGIN; LOCK TABLE dhaka.tills IN EXCLUSIVE MODE; SELECT 1;\n")
        lock.stdin.flush()
        check(lock.stdout.readline().strip() == '1', 'No lock')
        with subprocess.Popen([binary, ROOT / 'Content/Runtime/Dhaka.dhk', 'sale'],
                              stdin=subprocess.PIPE, text=True) as server:
            server.stdin.write(ticket(WORLD, 'Nadia') + '\n')
            server.stdin.flush()
            try:
                wait_for(lambda: sql("""SELECT count(*) FROM pg_stat_activity WHERE application_name='dhaka'
                         AND wait_event_type='Lock' AND query LIKE 'INSERT INTO dhaka.tills%'""") == '1',
                         'in-flight sale', 15, server)
            finally:
                server.kill()
    finally:
        lock.communicate(timeout=5)
    started = time.monotonic()
    check(reconcile() == '4|9480|1', 'Partial debit after kill')
    run('after', tokens('Nadia'))
    print(f'Crash to successful retry {time.monotonic()-started:.3f}s')
    obsolete = ticket(WORLD, 'Nadia')
    new_key = recover(WORLD, 'Nadia', 'Verified rehearsal')
    run('resume', [obsolete, new_key, ticket(WORLD, 'Karim')])
    check(reconcile() == '4|9460|2', 'Committed retry duplicated')
    check(sql('SELECT count(*) FROM dhaka.inventory') == '2' and
          sql('SELECT sum(sold) FROM dhaka.tea_batches') == '2', 'Stock vs purchases mismatch')
    latest = backup(folder)
    for archive, expected, phase in [(snapshot, '4|9480|1', 'rollback'), (latest, '4|9460|2', 'current')]:
        started = time.monotonic()
        with database(restore(archive)):
            check(reconcile() == expected, 'Restore divergence')
            check(sql('SELECT mode FROM dhaka.releases') == 'maintenance', 'Clone admitted players')
            configure(WORLD, 'invited', 2, 'Restored', 'Pilot desk')
            run(phase, tokens('Nadia', 'Karim'))
            check(reconcile() == expected, 'Replayed sale on restored database')
            print(f'{phase} restore through login {time.monotonic()-started:.3f}s, {expected}')
    check(reconcile() == '4|9460|2', 'Restore changed source')
    # Detect a duplicate item even with correct wallets and receipt balances.
    sql("INSERT INTO dhaka.inventory SELECT character_id,2,item FROM dhaka.inventory WHERE slot=0")
    try:
        reconcile()
    except RuntimeError as error:
        check('item pilot milk-tea' in str(error), 'Wrong discrepancy')
    else:
        raise RuntimeError('Missed duplicate item')
    print('M8 upgrade and rollback, invitation, cap, maintenance, recovery, forced sale crash and restore passed')


def packaged(server, render):
    stage()
    children = []
    try:
        first = server.start(WORLD, durable=True)
        for attempt in range(2):
            names = ['Nadia', 'Karim'] if not attempt else ['Karim', 'Nadia']
            start = time.monotonic()
            for name in names:
                log = SAVED / f'{server.port}-pilot-{name}-{attempt}.log'
                children.append((server.walk(ticket(WORLD, name), log, 22 + attempt, packaged=True, render=render), log))
            ready = server.wait(lambda d: d['connected'] == 2, 'two invited players')
            print('Both connected in', round(time.monotonic()-start, 3), 's', flush=True)
            check(ready['capacity'] == 2 and ready['admission'] == 'invited', 'Bad admission')
            configure(WORLD, 'maintenance', 2, 'Rehearsal restart', 'Pilot desk')
            snapshots = {}
            while any(p.poll() is None for p, _ in children):
                check(time.monotonic() - start < 75, 'Packaged test timeout')
                data = server.status()
                if data.get('connected') == 2:
                    snapshots[data['tick']] = data
                time.sleep(.2)
            for child, log in children:
                text = log.read_text(errors='replace')
                check(child.returncode == 0 and all(label in text for label in
                      ['Pilot desk', 'work lease 500', 'Start each command', 'play ', 'Players nearby', 'day breakfast']), f'See {log}')
                frames = [float(f) for f in re.findall(r'M13 frame_ms=([0-9.]+)', text)]
                check(len(frames) > 40, 'Too few frame samples')
                print(log.name, len(frames), 'frames, median and p95 ms',
                      statistics.median(frames), round(statistics.quantiles(frames, n=100)[94], 2))
            check(sql("SELECT count(*) FROM dhaka.contacts WHERE wanted") == '2', 'Contacts did not persist')
            check(sql("SELECT count(*) FROM dhaka.events WHERE kind='dinner' AND venue='Rampura kitchen'") == '1',
                  'Missing dinner booking')
            check(sql("SELECT name FROM dhaka.leases JOIN dhaka.characters ON character_id=owner") == 'Nadia',
                  'Lost flat')
            check(sql("SELECT opened IS NOT NULL FROM dhaka.messages WHERE invitation") == ('t' if attempt else 'f'),
                  'Incorrect invitation delivery')
            samples = list(snapshots.values())
            check(any(d['admission'] == 'maintenance' for d in samples), 'Maintenance notice missing')
            for key in ['rss_mib', 'update_p95_ms', 'checkpoint_ms']:
                print('Peak', key, round(max(d.get(key, 0) for d in samples), 3))
            rates = [r for d in samples for r in d['connection_Bps'] if r]
            print('Median connection bytes/s', statistics.median(rates) if rates else 'unavailable')
            children.clear()
            server.stop()
            if not attempt:
                configure(WORLD, 'invited', 2, 'Welcome back', 'Pilot desk')
                second = server.start(WORLD, durable=True)
                check(first['instance'] != second['instance'], 'Maintenance restart failed')
        print('Packaged services and maintenance rehearsal passed')
    finally:
        for p, _ in children:
            if p.poll() is None:
                p.kill()
            p.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path)
    parser.add_argument('--port', type=int, default=17794)
    parser.add_argument('--render', action='store_true')
    args = parser.parse_args()
    with cluster() as folder:
        if args.native:
            rehearsal(args.native, folder)
        else:
            packaged(Server(args.port), args.render)
