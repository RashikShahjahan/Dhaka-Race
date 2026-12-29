#!/usr/bin/env python3
"""Local operator tools. Only the operator has database access and can issue tickets."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import secrets
import shutil
import subprocess

ROOT = Path(__file__).resolve().parent


def pg_bin(name):
    if os.environ.get('PG_BIN'):
        return Path(os.environ['PG_BIN']) / name
    return shutil.which(name) or Path('/Library/PostgreSQL/18/bin') / name


def sql(statement, **variables):
    if not os.environ.get('PGDATABASE'):
        raise RuntimeError('Set PGDATABASE to a dedicated database first')
    args = [pg_bin('psql'), '-XqAt', '-v', 'ON_ERROR_STOP=1', '--single-transaction', '-f', '-']
    for key, value in variables.items():
        args.extend(['-v', f'{key}={value}'])
    return subprocess.run(args, input=statement, text=True, check=True, stdout=subprocess.PIPE).stdout.strip()


def init(reset_database=None):
    places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
    schema = (ROOT / 'Online/schema.sql').read_text()
    if reset_database is None:
        sql(schema, places=json.dumps(places))
        return

    # Drop and reseed in one transaction. A live server holds the matching
    # advisory lock for its entire session. Reject external dependencies.
    sql("""
        SELECT set_config('dhaka.reset_database', :'database', true);
        DO $reset$
        DECLARE tables text;
        BEGIN
            IF current_database() <> current_setting('dhaka.reset_database') THEN
                RAISE EXCEPTION 'Database name does not match the reset request';
            END IF;
            LOCK TABLE dhaka.worlds IN ACCESS EXCLUSIVE MODE NOWAIT;
            IF EXISTS (SELECT FROM dhaka.worlds WHERE NOT pg_try_advisory_xact_lock(314159, hashtext(world))) THEN
                RAISE EXCEPTION 'Stop all Dhaka servers before resetting';
            END IF;
            SELECT string_agg(format('dhaka.%I', tablename), ', ') INTO tables
                FROM pg_tables WHERE schemaname='dhaka';
            EXECUTE 'DROP TABLE ' || tables;
            DROP SCHEMA dhaka;
        END
        $reset$;
    """ + schema, database=reset_database, places=json.dumps(places))


def create(world, login, name, home, design=0):
    return sql("""
        INSERT INTO dhaka.worlds(world) VALUES (:'world') ON CONFLICT DO NOTHING;
        INSERT INTO dhaka.accounts(login) VALUES (:'login') ON CONFLICT DO NOTHING;
        INSERT INTO dhaka.characters(account_id, world, name, home, design)
        VALUES ((SELECT account_id FROM dhaka.accounts WHERE login=:'login'), :'world', :'name',
                (SELECT place_id FROM dhaka.places WHERE kind='district' AND name=:'home'), :'design')
        RETURNING character_id;
    """, world=world, login=login, name=name, home=home, design=design)


def ticket(world, login):
    token = secrets.token_hex(32)
    digest = hashlib.sha256(token.encode('ascii')).hexdigest()
    sql("""
        DELETE FROM dhaka.tickets WHERE expires <= clock_timestamp();
        INSERT INTO dhaka.tickets(digest,character_id)
        VALUES (decode(:'digest','hex'), (SELECT character_id FROM dhaka.characters
                JOIN dhaka.accounts USING(account_id) WHERE login=:'login' AND world=:'world'));
    """, digest=digest, login=login, world=world)
    return token


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='action', required=True)
    commands.add_parser('init', help='Create the current schema in an empty database')
    reset = commands.add_parser('reset', help='Erase all online worlds and accounts in a development database')
    reset.add_argument('--confirm-database', required=True, help='Exact database name to reset')
    for action in ['create', 'ticket']:
        cmd = commands.add_parser(action)
        cmd.add_argument('login')
        cmd.add_argument('--world', default='dhaka')
        if action == 'create':
            cmd.add_argument('name')
            cmd.add_argument('--home', default='Banasree')
            cmd.add_argument('--design', type=int, default=0)
    args = parser.parse_args()
    if args.action in ('init', 'reset'):
        try:
            init(args.confirm_database if args.action == 'reset' else None)
        except subprocess.CalledProcessError as error:
            # psql has already printed the cause. Keep the registry out of the error.
            raise SystemExit(error.returncode) from None
    elif args.action == 'create':
        print(create(args.world, args.login, args.name, args.home, args.design))
    else:
        print(ticket(args.world, args.login))
