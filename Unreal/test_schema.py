#!/usr/bin/env python3
"""Check the development reset command only inside a disposable cluster."""
import os
import subprocess
import sys

from accounts import ROOT, create, pg_bin, sql, ticket
from server import check, wait_for
from test_m3 import cluster


def exercise():
    original = create('test', 'alpha', 'Nadia', 'Banasree')
    ticket('test', 'alpha')
    sql("CREATE TABLE public.unrelated (n integer); INSERT INTO public.unrelated VALUES (1)")
    command = [sys.executable, ROOT / 'accounts.py']
    reset = ['reset', '--confirm-database', os.environ['PGDATABASE']]

    def refused(args, reason):
        result = subprocess.run([*command, *args], capture_output=True, text=True)
        check(result.returncode and reason in result.stderr, result.stderr or 'Unexpected reset')
        check(sql('SELECT character_id FROM dhaka.characters') == original, 'Reset lost character')

    refused(['init'], 'already exists')
    refused(['reset', '--confirm-database', 'wrong'], 'Database name does not match')
    # A world server holds this session lock even with no players online.
    lock = subprocess.Popen([pg_bin('psql'), '-XqAt'], stdin=subprocess.PIPE, text=True)
    try:
        lock.stdin.write("SELECT pg_advisory_lock(314159,hashtext('test'));\n")
        lock.stdin.flush()
        wait_for(lambda: sql("SELECT count(*) FROM pg_locks WHERE locktype='advisory' AND granted") == '1',
                 'test world lock', 5, lock)
        refused(reset, 'Stop all Dhaka servers')
    finally:
        lock.communicate(timeout=5)

    sql('CREATE VIEW public.dependent AS SELECT * FROM dhaka.characters')
    refused(reset, 'cannot drop')
    sql('DROP VIEW public.dependent')
    subprocess.run([*command, *reset], check=True)
    for table in ['accounts', 'worlds', 'characters', 'tickets', 'tea_batches', 'leases', 'pantry', 'vehicles', 'fares',
                  'receipts', 'tills', 'shop_batches', 'stalls', 'stall_entries', 'stall_shifts', 'events',
                  'contacts', 'messages', 'reports', 'case_log', 'sanctions', 'moderators', 'invitations',
                  'releases', 'recoveries', 'role_log', 'consumption']:
        check(sql(f'SELECT count(*) FROM dhaka.{table}') == '0', f'Unexpected rows in {table}')
    check(sql('SELECT count(*) FROM dhaka.units') == '3', 'Missing Road 5 units')
    check(sql('SELECT n FROM public.unrelated') == '1', 'Unrelated data changed')
    check(create('test', 'alpha', 'Nadia', 'Banasree') != original, 'Stale character')
    print('Development schema initialization, reset and safeguards passed')


if __name__ == '__main__':
    with cluster():
        exercise()
