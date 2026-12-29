#!/usr/bin/env python3
"""Race two Road 5 walkers for the last serving in a rainy, private M5 world."""
import argparse
import math
import re

from accounts import create, sql, ticket
from server import SAVED, Server, check, wait_for
from test_m3 import cluster

STATE = re.compile(r'M5 tick=(\d+) name=(\w+) pos=([^,]+),([\d.-]+) funds=(\d+) teas=(\d+) '
                   r'cups=(\d+) phone=(\d) rest=(\d+) rain=([\d.]+)')
BUS = re.compile(r'M5 street=(\d+) bus=(\d+) pos=(\S+)')
SIGNAL = re.compile(r'M5 signal=(\d+) post=(\S+) phase=(\d+)')
ORDER = re.compile(r'M5 (order|dropped)=(\w+) receipt=([\w-]*) balance=(\d+) tick=(\d+)')


def read(log):
    return log.read_text(errors='replace') if log.exists() else ''


def states(log):
    return {int(t): (name, (float(x), float(y)), int(funds), int(bag), int(stock), int(phone),
                     int(rest), float(rain))
            for t, name, x, y, funds, bag, stock, phone, rest, rain in STATE.findall(read(log))}


def exercise(server, packaged, render):
    world = 'm5-road5'
    ids = {name: create(world, login, name, 'Banasree') for login, name in [('alpha', 'Nadia'), ('beta', 'Karim')]}
    # Day 1, shortly before noon. Only the fixture advances the starting
    # checkpoint. All movement, the rest and the actual refill run at 16 Hz.
    sql("UPDATE dhaka.worlds SET tick=(2150-480)*128,saved_at=now() WHERE world=:'world'", world=world)
    clients = []
    logs = {}

    def join(index, login):
        log = SAVED / f'{server.port}-m5-{index}.log'
        logs[index] = log
        client = server.walk(ticket(world, login), log, index, render=render and index in (5, 6), packaged=packaged)
        clients.append(client)
        return client

    def audit(status):
        rows = sql("""SELECT c.character_id,c.name,c.funds,count(i.item)
                      FROM dhaka.characters c LEFT JOIN dhaka.inventory i USING(character_id)
                      WHERE c.world=:'world' GROUP BY c.character_id ORDER BY c.name""", world=world)
        print(world, status['minute'], status['tick'], status['cups'], rows, flush=True)
        return rows

    try:
        first = server.start(world, durable=True)
        audit(first)
        a = join(5, 'alpha')
        wait_for(lambda: server.status().get('connected') == 1, 'Nadia arriving first', 45, a)
        b = join(6, 'beta')
        check(a.wait(65) == 0 and b.wait(30) == 0, 'Walkers failed')
        empty = server.wait(lambda d: d['connected'] == 0 and d['leaves'] == 2, 'both logouts')
        balances = audit(empty)
        check(empty['cups'] == 0 and empty['minute'] < 2160, 'Expected one empty batch before noon')
        left, right = states(logs[5]), states(logs[6])
        common = sorted(left.keys() & right.keys())
        check(common and all(left[t][-1] == right[t][-1] > 0 and left[t][4] == right[t][4]
                             for t in common), 'Different rain or stock')
        for history in [left, right]:
            check(all(funds == 2500 - 20 * bag for _, _, funds, bag, *_ in history.values()),
                  'Incorrect private wallet or inventory')
        phone = [t for t in common if left[t][5] and left[t][6]]
        check(phone and math.dist(right[phone[0]][1], right[phone[-1]][1]) > 1
              and math.dist(left[phone[0]][1], left[phone[-1]][1]) < .01
              and left[common[-1]][6] == 0, 'Phone or scheduled rest paused play')
        buses, signals = [], []
        for index in (5, 6):
            rows = BUS.findall(read(logs[index]))
            check(len({(t, bus) for t, bus, _ in rows}) == len(rows), 'Duplicate bus')
            buses.append({(t, bus): pos for t, bus, pos in rows})
            signals.append(dict(((tick, post), phase) for tick, post, phase in SIGNAL.findall(read(logs[index]))))
        shared = buses[0].keys() & buses[1].keys()
        check(all(buses[0][key] == buses[1][key] for key in shared), 'Bus positions disagree')
        check(any(len({buses[0][t, b] for t, b in shared if b == bus}) > 1
                  for _, bus in shared), 'Missing shared moving bus')
        lights = signals[0].keys() & signals[1].keys()
        check(lights and all(signals[0][key] == signals[1][key] for key in lights)
              and len({signals[0][key] for key in lights}) > 1, 'Mismatched signal heads')
        print(len(shared), 'shared bus observations,', len(lights), 'matching signal observations')
        orders = ORDER.findall(read(logs[5]) + read(logs[6]))
        dropped = [o[1:] for o in orders if o[0] == 'dropped']
        replies = [o[1:] for o in orders if o[0] == 'order']
        check(len(dropped) == 1 and dropped[0] in replies and len(replies) == 6
              and len({r[1] for r in replies if r[1]}) == 5, 'Missing replay or wrong number of sales')
        sales = sql('''SELECT character_id,tick,balance,item,receipt_id FROM dhaka.receipts
                       WHERE tea_hour=35 ORDER BY tick,receipt_id''')
        print(sales, flush=True)
        check(len(sales.splitlines()) == 5 and all(f'|{tick}|{balance}|milk-tea|{receipt}' in sales
              for _, receipt, balance, tick in replies if receipt), 'Unmatched charges')
        after = server.wait(lambda d: d['minute'] >= 2160, 'empty city delivery', 95)
        check(after['journeys'] != empty['journeys'] and after['connected'] == 0 and after['cups'] == 5,
              'Unattended world did not advance and replenish')
        check(audit(after) == balances, 'Disconnected character changed')
        server.stop()
        resumed = server.start(world, durable=True)
        check(resumed['tick'] > after['tick'] and resumed['instance'] != first['instance'], 'No restart')
        for index, login, old in [(7, 'beta', right), (8, 'alpha', left)]:
            client = join(index, login)
            check(client.wait(45) == 0, 'Return failed')
            returned = next(iter(states(logs[index]).values()))
            name, pos, funds, bag, cups = returned[:5]
            check(name == next(iter(old.values()))[0] and bag in (2, 3) and funds == 2500 - 20 * bag
                  and cups == 5 and f'{ids[name]}|{name}|{funds}|{bag}' in balances
                  and math.dist(pos, next(iter(old.values()))[1]) < .5, 'Wrong return state')
        server.stop()
        check(sql("SELECT hour,sold FROM dhaka.tea_batches ORDER BY hour") == '35|5\n36|0',
              'Batch reconciliation failed')
        print('M5 Road 5 replay, refill and reverse restart passed')
    finally:
        for client in clients:
            if client.poll() is None:
                client.kill()
            client.wait()
        server.cleanup()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=17780)
    parser.add_argument('--packaged', action='store_true', help='use the staged Mac clients')
    parser.add_argument('--render', action='store_true', help='render both walkers offscreen during the sale')
    args = parser.parse_args()
    with cluster():
        exercise(Server(args.port), args.packaged, args.render)
