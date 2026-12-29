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


def init():
    places = json.loads((ROOT / 'Data/City/places.json').read_text())['places']
    # Seed once. Never truncate or regenerate the registry on server startup.
    schema = (ROOT / 'Online/schema.sql').read_text()
    schema += (ROOT / 'Online/m5.sql').read_text()
    sql(schema + """
        INSERT INTO dhaka.places(kind,name)
        SELECT kind,name FROM jsonb_to_recordset(:'places'::jsonb) AS p(kind text, name text);
    """, places=json.dumps(places))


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
    commands.add_parser('init')
    for action in ['create', 'ticket']:
        cmd = commands.add_parser(action)
        cmd.add_argument('login')
        cmd.add_argument('--world', default='dhaka')
        if action == 'create':
            cmd.add_argument('name')
            cmd.add_argument('--home', default='Banasree')
            cmd.add_argument('--design', type=int, default=0)
    args = parser.parse_args()
    if args.action == 'init':
        init()
    elif args.action == 'create':
        print(create(args.world, args.login, args.name, args.home, args.design))
    else:
        print(ticket(args.world, args.login))
