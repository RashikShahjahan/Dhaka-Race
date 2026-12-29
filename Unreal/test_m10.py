#!/usr/bin/env python3
"""Test friends, privacy, moderation and recovery in a disposable database."""
import argparse
from pathlib import Path
import subprocess

from accounts import create, sql, ticket
from community import appeal, assign
from server import ROOT, check
from test_m3 import cluster


def native(binary):
    world = 'community'
    for name in ['Nadia', 'Karim', 'Maya', 'Imran', 'Anika']:
        create(world, name, name, 'Banasree')
    for name, role in [('Maya', 'reviewer'), ('Imran', 'moderator'), ('Anika', 'admin')]:
        check(assign(world, name, role, 'Test coverage') == role, 'Role grant failed')
    create('elsewhere', 'Karim', 'Karim', 'Banasree')
    assign('elsewhere', 'Karim', 'admin', 'Other city')

    def run(phase, *names):
        tokens = [ticket(world, name) for name in names]
        subprocess.run([binary, ROOT / 'Content/Runtime/Dhaka.dhk', phase],
                       input='\n'.join(tokens) + '\n', text=True, check=True)

    run('initial', 'Nadia', 'Karim', 'Maya')
    check(sql('SELECT count(*) FROM dhaka.messages WHERE opened IS NULL') == '2', 'Bad offline queue')
    run('rejoin', 'Karim', 'Nadia', 'Maya')
    check(sql('SELECT count(*) FROM dhaka.messages WHERE cancelled') == '2', 'Invitations survived block')
    run('block', 'Nadia', 'Karim', 'Imran', 'Nadia')
    sql("ALTER TABLE dhaka.case_log ADD CONSTRAINT refuse CHECK(action<>'suspend') NOT VALID")
    run('rollback', 'Nadia', 'Karim', 'Anika')
    sql("ALTER TABLE dhaka.case_log DROP CONSTRAINT refuse")
    check(sql('SELECT action FROM dhaka.sanctions') == 'silence', 'Unaudited suspension')
    run('suspend', 'Nadia', 'Karim', 'Anika', 'Nadia')
    check(appeal(world, 'Nadia', 'Please review') == '1', 'Offline appeal failed')
    run('reverse', 'Nadia', 'Anika', 'Nadia', 'Karim')
    check(sql("SELECT count(*) FROM dhaka.sanctions") == '0', 'Sanction still in effect')
    check(sql("""SELECT c.name,l.action,l.reason FROM dhaka.case_log l JOIN dhaka.characters c
                 ON c.character_id=l.actor WHERE action<>'review' ORDER BY entry""") == '\n'.join([
        'Imran|silence|Spam', 'Nadia|appeal|Wrong player', 'Imran|remove|Immediate',
        'Anika|suspend|Reviewed', 'Anika|close|Done', 'Nadia|appeal|Please review',
        'Anika|restore|Mistake', 'Anika|unsilence|Mistake', 'Anika|close|Resolved']), 'Bad case history')
    check(sql("SELECT count(*) FROM dhaka.case_log WHERE operator_name IS NOT NULL") == '1',
          'Missing support audit')
    check(assign(world, 'Anika', 'none', 'End of test') == 'none', 'Role revocation failed')
    check(sql("SELECT count(*) FROM dhaka.moderators WHERE world='community' AND role='admin'") == '0',
          'Role persisted')
    print('M10 and M12 contacts, mail, invitations, voice policy, blocking and moderation passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native', type=Path, required=True)
    args = parser.parse_args()
    with cluster() as directory:
        try:
            native(args.native)
        except subprocess.CalledProcessError:
            print((directory / 'postgres.log').read_text()[-1400:])
            raise
