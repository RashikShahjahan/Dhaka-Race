#!/usr/bin/env python3
"""Operator-only staffing and appeals for players who cannot sign in."""
import argparse

from accounts import sql


def assign(world, login, role, reason):
    result = sql("""
        WITH logged AS (
            INSERT INTO dhaka.role_log(world,character_id,role,reason)
            SELECT world,character_id,:'role',:'reason' FROM dhaka.characters JOIN dhaka.accounts USING(account_id)
            WHERE world=:'world' AND login=:'login' RETURNING world,character_id,role
        ), added AS (
            INSERT INTO dhaka.moderators(world,character_id,role)
            SELECT world,character_id,role FROM logged WHERE role<>'none'
            ON CONFLICT(world,character_id) DO UPDATE SET role=excluded.role
        ), removed AS (
            DELETE FROM dhaka.moderators m USING logged l
            WHERE l.role='none' AND l.world=m.world AND l.character_id=m.character_id
        ) SELECT role FROM logged;
    """, world=world, login=login, role=role, reason=reason)
    if not result:
        raise ValueError('No character in that world')
    return result


def appeal(world, login, reason):
    # The operator verifies account ownership via the world's support route
    # first. Never require the player to possess a DB login or working ticket.
    result = sql("""
        WITH reopened AS (
            UPDATE dhaka.reports r SET closed=false
            FROM dhaka.sanctions s JOIN dhaka.characters c ON s.subject=c.character_id
            JOIN dhaka.accounts a USING(account_id)
            WHERE s.report=r.report AND s.world=:'world' AND s.action='suspend' AND a.login=:'login'
            RETURNING r.report,r.world,r.subject
        )
        INSERT INTO dhaka.case_log(world,report,actor,action,reason,operator_name)
        SELECT world,report,subject,'appeal',:'reason',current_user FROM reopened RETURNING report;
    """, world=world, login=login, reason=reason)
    if not result:
        raise ValueError('No suspension for that account and world')
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--world', default='dhaka')
    sub = parser.add_subparsers(dest='action', required=True)
    staff = sub.add_parser('role')
    staff.add_argument('login')
    staff.add_argument('role', choices=['reviewer', 'moderator', 'admin', 'none'])
    staff.add_argument('reason')
    request = sub.add_parser('appeal', help='Record a verified suspended player’s appeal')
    request.add_argument('login')
    request.add_argument('reason')
    args = parser.parse_args()
    if not args.reason.isascii() or not args.reason.isprintable() or not args.reason.strip() or len(args.reason) > 76:
        parser.error('Give a short reason of 1 to 76 printable ASCII characters')
    try:
        if args.action == 'role':
            print('Recorded role', assign(args.world, args.login, args.role, args.reason))
        else:
            print('Appeal added to case', appeal(args.world, args.login, args.reason))
    except ValueError as error:
        parser.error(str(error))
