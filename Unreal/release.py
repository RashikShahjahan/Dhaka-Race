"""Operator controls for an existing, ticket-authenticated world."""
import argparse
import hashlib
import json
from pathlib import Path
import secrets
import sys

from accounts import ROOT, sql
from recovery import reconcile

# No operator can raise this above the tested packaged group by editing a report.
REHEARSAL_LIMIT = 2


def check_readiness(world, capacity, evidence):
    # Human checks are an operator's attestation, scoped to one server build.
    # No check here changes how the process is bound to the network.
    if evidence is None:
        raise ValueError('No public capacity certified yet')
    report = json.loads(evidence.read_text())
    module = ROOT / 'Binaries/Mac/libUnrealEditor-DhakaLife.dylib'
    build = 'Mac-' + hashlib.sha256(module.read_bytes()).hexdigest()[:16]
    if report.get('world') != world or report.get('build') != build:
        raise ValueError('Evidence does not match this world and build')
    limit = report.get('packaged_players')
    if type(limit) is not int or not capacity <= limit <= REHEARSAL_LIMIT:
        raise ValueError('Insufficient packaged capacity')
    for field in ('invited_playtest', 'separate_machines', 'ordinary_day', 'backup_restore',
                  'rollback', 'moderator_coverage', 'protected_transport'):
        if report.get(field) is not True:
            raise ValueError(f'Missing release check: {field}')
    if not sql("SELECT 1 FROM dhaka.invitations WHERE world=:'world' LIMIT 1", world=world):
        raise ValueError('Stage an invited world first')


def configure(world, mode, capacity, notice, support, evidence=None):
    if capacity < 1 or capacity > REHEARSAL_LIMIT:
        raise ValueError('Outside the measured rehearsal limit')
    if mode == 'public':
        check_readiness(world, capacity, evidence)
        if not sql("""SELECT 1 FROM dhaka.moderators m WHERE world=:'world' AND role IN ('moderator','admin')
                      AND NOT EXISTS (SELECT FROM dhaka.sanctions WHERE world=m.world AND subject=m.character_id
                                      AND action='suspend') LIMIT 1""", world=world):
            raise ValueError('Assign moderation coverage first')
        reconcile()
    if not support.strip() or not all(32 <= ord(c) < 127 for c in notice + support):
        raise ValueError('Use single-line plain text and a support contact')
    sql("""INSERT INTO dhaka.releases(world,mode,capacity,notice,support)
           VALUES (:'world',:'mode',:'capacity',:'notice',:'support')
           ON CONFLICT(world) DO UPDATE SET mode=excluded.mode, capacity=excluded.capacity,
             notice=excluded.notice,support=excluded.support""",
        world=world, mode=mode, capacity=capacity, notice=notice, support=support)


def invite(world, login):
    return sql("""INSERT INTO dhaka.invitations(world,character_id)
        VALUES (:'world',(SELECT character_id FROM dhaka.characters JOIN dhaka.accounts USING(account_id)
        WHERE world=:'world' AND login=:'login')) ON CONFLICT DO NOTHING RETURNING character_id""",
        world=world, login=login)


def recover(world, login, reason):
    # Only after verifying the account holder outside the game. Increment the
    # generation to close active sessions as well as revoking unused tickets.
    token = secrets.token_hex(32)
    sql("""WITH changed AS (
             UPDATE dhaka.characters c SET generation=generation+1 FROM dhaka.accounts a
             WHERE c.account_id=a.account_id AND world=:'world' AND login=:'login'
             RETURNING c.character_id,generation)
           INSERT INTO dhaka.recoveries(character_id,generation,operator_name,reason)
             SELECT character_id,generation,current_user,:'reason' FROM changed;
           DELETE FROM dhaka.tickets USING dhaka.accounts a,dhaka.characters c
             WHERE c.account_id=a.account_id AND c.world=:'world' AND a.login=:'login'
             AND tickets.character_id=c.character_id;
           INSERT INTO dhaka.tickets(digest,character_id) VALUES (decode(:'digest','hex'),
             (SELECT character_id FROM dhaka.characters JOIN dhaka.accounts USING(account_id)
              WHERE world=:'world' AND login=:'login'))""",
        world=world, login=login, reason=reason, digest=hashlib.sha256(token.encode('ascii')).hexdigest())
    return token


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--world', default='dhaka')
    actions = parser.add_subparsers(dest='action', required=True)
    policy = actions.add_parser('configure')
    policy.add_argument('mode', choices=['invited', 'maintenance', 'public'])
    policy.add_argument('--capacity', type=int, default=REHEARSAL_LIMIT)
    policy.add_argument('--notice', default='')
    policy.add_argument('--support', required=True)
    policy.add_argument('--evidence', type=Path, help='Operator release record for public admission')
    actions.add_parser('invite').add_argument('login')
    recovery = actions.add_parser('recover')
    recovery.add_argument('login')
    recovery.add_argument('--verified-reason', required=True)
    args = parser.parse_args()
    try:
        if args.action == 'configure':
            configure(args.world, args.mode, args.capacity, args.notice, args.support, args.evidence)
        elif args.action == 'invite':
            print(invite(args.world, args.login) or 'Already invited')
        else:
            print(recover(args.world, args.login, args.verified_reason))
    except ValueError as error:
        sys.exit(str(error))
