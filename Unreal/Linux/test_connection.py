"""Smoke test from the operator Mac. Uses one fresh ticket and makes no purchases."""
import ipaddress
from pathlib import Path
import re
import socket
import struct
import subprocess
import time


def packet(kind, text):
    data = struct.pack('<BI', kind, len(text)) + text
    return struct.pack('<II', 0x014b4844, len(data)) + data


def read(stream, n):
    data = stream.read(n)
    assert len(data) == n, 'Disconnected before completing frame'
    return data


def main():
    host, operator, character = (Path(__file__).resolve().parents[1] / 'Saved/OnlineHost').read_text().split()
    assert ipaddress.ip_address(host) in ipaddress.ip_network('100.64.0.0/10')
    if not re.fullmatch('[a-z_][a-z0-9_-]*', operator) or not re.fullmatch('[A-Za-z0-9_][A-Za-z0-9_-]*', character):
        raise ValueError('Invalid operator or character')
    command = 'set -eu; cd ~/.local/share/dhaka-life/game; set -a; . ../env; set +a; python3 accounts.py ticket '
    ticket = subprocess.check_output(['ssh', '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=10',
                                      operator + '@' + host, command + character]).strip()
    assert re.fullmatch(b'[0-9a-f]{64}', ticket)
    login = packet(1, ticket)
    with socket.create_connection((host, 7777), timeout=5) as conn, conn.makefile('rb') as stream:
        # Split the header, then coalesce the rest of login with a status request.
        conn.sendall(login[:5])
        time.sleep(.05)
        conn.sendall(login[5:] + packet(9, b'status'))
        seen = set()
        for _ in range(80):
            magic, length = struct.unpack('<II', read(stream, 8))
            assert magic == 0x014b4844 and 0 < length <= 2 * 1024 * 1024
            payload = read(stream, length)
            assert ticket not in payload
            seen.add(payload[0])
            if {12, 13, 17, 18} <= seen:
                break
        else:
            raise AssertionError('Missing character, city, street or phone response')
    # Let the server release this character before checking the spent token.
    time.sleep(.5)
    with socket.create_connection((host, 7777), timeout=5) as conn:
        conn.sendall(login)
        assert conn.recv(1) == b'', 'Server accepted a spent ticket'
    print('Joined, received street and phone, spent ticket refused')


if __name__ == '__main__':
    main()
