#!/usr/bin/env python3
"""Build and exercise a local Unreal dedicated world on macOS."""
import argparse
import errno
import hashlib
import json
import os
from pathlib import Path
import re
import socket
import subprocess
import sys
import time
import uuid

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT / 'DhakaLife.uproject'
ENGINE = Path(os.environ.get('UE_ROOT', '/Users/Shared/Epic Games/UE_5.9')) / 'Engine'
EDITOR = ENGINE / 'Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor'
SAVED = ROOT / 'Saved/Server'
COMMON = ['-nullrhi', '-nosound', '-unattended', '-nosplash', '-nop4', '-NoLiveCoding',
          '-NoCrashDialog', '-NoSteam', '-MULTIHOME=127.0.0.1', '-NoTrace', '-NoMessaging',
          '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']


def build(target):
    os.environ.setdefault('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
    subprocess.run([sys.executable, 'bake.py'], cwd=ROOT, check=True)
    subprocess.run([ENGINE / 'Build/BatchFiles/Mac/Build.sh', target, 'Mac', 'Development',
                    PROJECT, '-WaitMutex', '-MaxParallelActions=3'], cwd=ROOT, check=True)


def wait_for(predicate, description, timeout=60, process=None):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        result = predicate()
        if result:
            return result
        if process and process.poll() is not None:
            raise RuntimeError(f'Process exited with {process.returncode} while waiting for {description}')
        time.sleep(.15)
    raise RuntimeError(f'Timed out waiting for {description}')


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


class Server:
    def __init__(self, port):
        self.port = port
        self.file = SAVED / f'{port}.json'
        self.log = SAVED / f'{port}.log'
        self.client_log = SAVED / f'{port}-probe.log'
        self.process = None

    def status(self):
        try:
            return json.loads(self.file.read_text())
        except FileNotFoundError:
            return {}

    def wait(self, condition, description, timeout=60):
        def sample():
            data = self.status()
            if data and condition(data):
                return data
        return wait_for(sample, description, timeout, self.process)

    def available(self):
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            try:
                sock.bind(('127.0.0.1', self.port))
            except OSError as error:
                if error.errno == errno.EADDRINUSE:
                    return False
                raise
            return True

    def start(self, world, midnight=False, durable=False):
        SAVED.mkdir(parents=True, exist_ok=True)
        module = ROOT / 'Binaries/Mac/libUnrealEditor-DhakaLife.dylib'
        check(EDITOR.is_file() and module.is_file()
              and (ROOT / 'Content/Runtime/Dhaka.dhk').is_file(), 'Run python3 server.py build first')
        check(self.available(), f'UDP port {self.port} is in use')
        build_id = 'Mac-' + hashlib.sha256(module.read_bytes()).hexdigest()[:16]
        command = [EDITOR, PROJECT, '/Engine/Maps/Entry', '-server', *COMMON, f'-port={self.port}',
                   f'-DhakaWorld={world}', f'-DhakaBuild={build_id}', f'-abslog={self.log}']
        if durable:
            check(os.environ.get('PGDATABASE'), 'Set PGDATABASE for a durable server')
            command.append('-DhakaDurable')
        if midnight:
            command.append('-DhakaMidnightTest')
        previous = self.status().get('instance')
        env = os.environ.copy()
        env.pop('DHAKA_TICKET', None)
        if durable and not env.get('DHAKA_LIBPQ'):
            for path in ('/opt/homebrew/opt/libpq/lib', '/Library/PostgreSQL/18/lib'):
                if (Path(path) / 'libpq.5.dylib').exists():
                    env['DHAKA_LIBPQ'] = str(Path(path) / 'libpq.5.dylib')
                    break
        self.process = subprocess.Popen(command, cwd=ROOT, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                        stderr=subprocess.STDOUT, start_new_session=True)
        try:
            ready = self.wait(lambda d: d['pid'] == self.process.pid and d['instance'] != previous
                              and d['state'] == 'running' and d['tick'] > 0, 'a ticking server')
            check(ready.get('durable', False) == durable, 'Incorrect storage mode. Rebuild the server')
            return ready
        except BaseException:
            self.cleanup()
            raise

    def cleanup(self):
        # Only terminate children this invocation started.
        if self.process and self.process.poll() is None:
            self.process.terminate()
            try:
                self.process.wait(10)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait()

    def stop(self):
        data = self.status()
        check(data.get('state') == 'running', 'No running world recorded for this port')
        self.file.with_suffix('.json.stop').write_text(data['instance'])
        stopped = self.wait(lambda d: d['state'] == 'stopped' and d['instance'] == data['instance'],
                            'server shutdown', 15)
        if self.process:
            check(self.process.wait(30) == 0, 'Server did not exit cleanly')
        wait_for(self.available, 'release of the server port', 15)
        return stopped

    @staticmethod
    def client_env(token):
        # Never hand PostgreSQL credentials to a client, or put the ticket in
        # a command line, travel URL, status file or probe log.
        env = {k: v for k, v in os.environ.items() if not k.startswith('PG') and k != 'DHAKA_LIBPQ'}
        env.setdefault('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
        env['DHAKA_TICKET'] = token
        return env

    def walk(self, token, log, replay=0, lag=False, render=True, packaged=False):
        switches = [s for s in COMMON if not render or s not in ('-nullrhi', '-nosound', '-unattended')]
        launcher = [ROOT / 'PlayPackaged.command'] if packaged else [EDITOR, PROJECT]
        command = [*launcher, f'127.0.0.1:{self.port}', '-game', *switches,
                   '-DhakaWalk', '-DhakaProfile=M4', '-windowed', '-ResX=1152', '-ResY=720']
        if replay:
            command.extend([f'-DhakaWalkTest={replay}', '-forcelogflush', '-ExecCmds=t.MaxFPS 30'])
            if render:
                command.extend(['-RenderOffscreen', '-nosound', '-unattended'])
        if lag:
            command.append('-DhakaWalkLag')
        if packaged:
            # Cooked Mac games redirect absolute log paths to the user directory.
            with log.open('wb') as output:
                return subprocess.Popen([*command, '-stdout', '-FullStdOutLogOutput'], cwd=ROOT,
                                        env=self.client_env(token), stdout=output, stderr=subprocess.STDOUT)
        command.append(f'-abslog={log}')
        return subprocess.Popen(command, cwd=ROOT, env=self.client_env(token), stdout=subprocess.DEVNULL,
                                stderr=subprocess.STDOUT)

    def probe(self, token, purchase=None):
        env = self.client_env(token)
        command = [EDITOR, PROJECT, f'127.0.0.1:{self.port}', '-game', *COMMON,
                   '-DhakaProbe', f'-abslog={self.client_log}']
        if purchase:
            command.extend(['-DhakaWalk', '-DhakaWalkTest=4', '-ExecCmds=t.MaxFPS 30', f'-DhakaBuyTea={purchase}'])
        subprocess.run(command, cwd=ROOT, env=env, stdout=subprocess.DEVNULL,
                       stderr=subprocess.STDOUT, timeout=60, check=True)
        log = self.client_log.read_text(errors='replace')
        check('Joined city instance ' in log and token not in log, 'Probe did not complete privately')
        result = [line.split('LogDhakaServer: Display: ')[-1] for line in log.splitlines()
                  if 'LogDhakaServer: Display:' in line]
        check(any(line.startswith('Character ') for line in result), 'No authenticated character')
        if purchase:
            check(any(line.startswith(f'Order {purchase.hex.upper()} receipt=') and 'receipt= ' not in line
                      for line in result), 'No purchase receipt')
        return result

    def test(self):
        try:
            first = self.start('m2-test', midnight=True)
            print('Ready', first, flush=True)
            check(first['minute'] == 1439 and first['rollovers'] == first['connected'] == 0, 'Bad initial state')
            midnight = self.wait(lambda d: d['minute'] >= 1440, 'empty city midnight', 30)
            check(midnight['schedule'] != first['schedule'] and midnight['residents'] > 0
                  and midnight['connected'] == midnight['joins'] == 0, 'Empty city did not replan at midnight')
            print('Midnight', midnight, flush=True)
            check(f'Created socket for bind address: 127.0.0.1:{self.port}' in self.log.read_text(errors='replace'),
                  'Expected the game socket on loopback')
            with subprocess.Popen([EDITOR, PROJECT, f'127.0.0.1:{self.port}', '-game', *COMMON,
                                   '-DhakaProbe', f'-abslog={self.client_log}'], cwd=ROOT,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT) as client:
                try:
                    joined = self.wait(lambda d: d['connected'] == 1, 'probe login')
                    print('Joined', joined, flush=True)
                    check(client.wait(30) == 0, 'Probe exited abnormally')
                finally:
                    if client.poll() is None:
                        client.kill()
            check(f"Joined city instance {first['instance']} at tick " in self.client_log.read_text(errors='replace'),
                  'Client did not receive server acknowledgement')
            left = self.wait(lambda d: d['leaves'] == 1 and d['connected'] == 0, 'probe logout')
            last = self.wait(lambda d: d['tick'] > left['tick'], 'continued city ticks')
            check(last['joins'] == 1, 'Unexpected extra login')
            for data in [first, midnight, joined, left, last]:
                check(data['instance'] == first['instance'] and data['world'] == 'm2-test'
                      and data['build'] == first['build'] and data['schedule_minute'] == data['minute']
                      and data['tick_hz'] == 16 and data['tick'] == (data['minute'] - 1439 + data['fraction']) * 128,
                      'Simulation or clock discontinuity')
            check(first['tick'] < midnight['tick'] < joined['tick'] < left['tick'] < last['tick']
                  and last['rollovers'] == 1, 'Unexpected tick order or rollover count')
            print('After logout', last, flush=True)
            self.stop()
            restarted = self.start('m2-test')
            check(restarted['instance'] != first['instance'] and restarted['minute'] == 480
                  and restarted['connected'] == 0, 'M2 should restart with a new 08:00 city')
            print('Restart', restarted, flush=True)
            self.stop()
            print('M2 dedicated server passed')
        finally:
            self.cleanup()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['build', 'build-target', 'start', 'status', 'stop', 'restart', 'test', 'probe', 'walk'])
    parser.add_argument('--port', type=int)
    parser.add_argument('--packaged', action='store_true', help='walk using the staged Mac client')
    parser.add_argument('--durable', action='store_true', help='start a PostgreSQL world')
    parser.add_argument('--buy-tea', type=uuid.UUID, metavar='REQUEST_UUID')
    parser.add_argument('--world', default='dhaka')
    args = parser.parse_args()
    if args.action in ('build', 'build-target'):
        return build('DhakaLifeEditor' if args.action == 'build' else 'DhakaLifeServer')
    port = args.port if args.port is not None else (17777 if args.action == 'test' else 7777)
    if not 1024 <= port <= 65535 or not re.fullmatch(r'[A-Za-z0-9_-]{1,48}', args.world):
        parser.error('Use a port from 1024 to 65535 and a short alphanumeric world ID')
    if args.durable and args.action != 'start':
        parser.error('--durable applies to start only. Restart retains the current mode')
    if args.buy_tea and args.action != 'probe':
        parser.error('--buy-tea applies to probe only')
    if args.buy_tea and not args.buy_tea.int:
        parser.error('Use a nonzero request UUID')
    server = Server(port)
    try:
        if args.action == 'test':
            return server.test()
        if args.action == 'walk':
            token = os.environ.get('DHAKA_TICKET')
            check(token and server.status().get('durable') and server.status().get('state') == 'running',
                  'Set DHAKA_TICKET for a running durable server')
            with server.walk(token, SAVED / f'{port}-walk-{os.getpid()}.log', packaged=args.packaged) as client:
                check(client.wait() == 0, 'Walking client failed')
            return
        if args.action == 'probe':
            token = os.environ.get('DHAKA_TICKET')
            check(token and server.status().get('durable'), 'Set DHAKA_TICKET for a running durable server')
            return print(*server.probe(token, args.buy_tea), sep='\n')
        if args.action == 'status':
            data = server.status()
            check(data, 'No server status on this port')
            if data['state'] == 'running' and time.time() - server.file.stat().st_mtime > 5:
                data['state'] = 'stale'
        elif args.action == 'stop':
            data = server.stop()
        elif args.action == 'restart':
            if server.status().get('durable'):
                check(os.environ.get('PGDATABASE'), 'Set PGDATABASE to restart the durable world')
            prior = server.stop()
            data = server.start(prior['world'], durable=prior.get('durable', False))
        else:
            data = server.start(args.world, durable=args.durable)
        print(json.dumps(data, indent=2))
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        sys.exit(f'{error}. Check {server.log} and {server.client_log}')


if __name__ == '__main__':
    main()
