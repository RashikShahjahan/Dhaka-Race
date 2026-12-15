"""Bake mono source material. Spatialisation, timing and mixing happen in the game."""
import array
import math
from pathlib import Path
import random
import shutil
import subprocess
import sys
from math import sin, exp, tau

RATE = 24000
ROOT = Path(__file__).resolve().parent
BANGLA = ROOT / 'Data/Bangla'
# Each numbered take keeps its natural pauses and pitch.
EXCHANGES = {
    'hello': ('01-1', '01-2'), 'coffee': ('02-1', '02-2'),
    'tea': ('03-1', '03-2'), 'bill': ('04-1', '04-2'),
    'directions': ('05-1',), 'weather': ('06-1',),
    'cricket': ('07-1', '07-2'), 'goodbye': ('08-1', '08-2'),
}
OUT = ROOT / 'Content/Runtime/Ambience'
rng = random.Random(1971)
generated = set()


def samples(seconds):
    return range(round(seconds * RATE))


def silence(seconds):
    return [0.] * len(samples(seconds))


def add(track, start, sound, gain=1.):
    pos = round(start * RATE)
    for i, value in enumerate(sound):
        track[(pos + i) % len(track)] += gain * value


def save(name, sound, loop=False):
    # Crossfade the duplicated head into the tail so even noise loops join quietly.
    if loop:
        n = RATE // 7
        for i in range(n):
            a = i / n * tau / 4
            sound[i-n] = math.cos(a) * sound[i-n] + sin(a) * sound[i]
        sound = sound[n:]
    else:
        for i in range(100):
            sound[i] *= i / 100
            sound[-1-i] *= i / 100
    rms = math.sqrt(sum(x*x for x in sound) / len(sound))
    scale = min(.155 / rms, .94 / max(map(abs, sound)))
    pcm = array.array('h', (round(x * scale * 32767) for x in sound))
    if sys.byteorder != 'little':
        pcm.byteswap()
    (OUT / (name + '.pcm')).write_bytes(pcm.tobytes())
    generated.add(name + '.pcm')


def lowpass(track, hz):
    state = 0.
    k = 1 - exp(-tau * hz / RATE)
    for v in track:
        state += k * (v - state)
        yield state


def noise(seconds, hz):
    return list(lowpass((rng.uniform(-1, 1) for _ in samples(seconds)), hz))


def ring(track, start, hz, decay, level, sweep=0):
    # Exponentially decaying partial, with optional pitch glide.
    add(track, start, (exp(-t / decay) * sin(tau * t * (hz + sweep*t))
                       for t in (i / RATE for i in samples(6*decay))), level)


def traffic():
    for name, hz, knock in [('motor', 52, .16), ('diesel', 34, .48), ('launch', 26, .8)]:
        sound = noise(3.6, 720)
        phase = 0.
        for i, x in enumerate(sound):
            t = i / RATE
            phase += tau*hz/RATE * (1 + .012*sin(13*t) + .007*sin(27*t))
            pulse = max(0., sin(phase))**6
            sound[i] = (.28*sin(phase) + .14*sin(2*phase) + .1*sin(3*phase + .7)
                        + (.16 + knock*pulse)*(x + .33*sin(5*phase) + .27*sin(7*phase))
                        + knock*.15*sin(phase/2))
        save(name, sound, True)
    bell = silence(1.85)
    for onset, pitch in [(0., 1.), (.073, 1.015), (.31, 1.), (.375, 1.015)]:
        for hz, decay, level in [(1380, .23, 1), (1402, .16, .57), (2620, .125, .5),
                                  (3480, .09, .31), (5240, .045, .24)]:
            ring(bell, onset, hz*pitch, decay, level)
    save('bell', bell)
    for name, notes, pattern in [('toot', (410, 515), [(0, .115), (.19, .155)]),
                                 ('horn', (325, 407), [(0, .42)]),
                                 ('ferry', (112, 141, 167), [(0, 1.55), (1.91, .65)])]:
        deep = name == 'ferry'
        sound = silence(4 if deep else .95)
        for start, duration in pattern:
            for hz in notes:
                breath = noise(duration + .24, 1050)
                for i, x in enumerate(breath):
                    t = i/RATE
                    a = min(t / (.17 if deep else .018), 1.) * exp(-max(0, t-duration)*(16 if deep else 48))
                    p = tau*hz*(t - .0014*(1-exp(-t*50))) + .17*sin(t*22)
                    sound[round(start*RATE)+i] += a*(math.tanh(1.8*sin(p)) + .45*sin(2*p)
                                                       + .25*sin(4*p) + .14*sin(6*p) + .43*x)
        for delay, gain in [(.064, .18), (.133, .12), (.25, .08)]:
            add(sound, delay, sound[:int(-delay*RATE)], gain)
        save(name, sound)
    brake = noise(.86, 5600)
    for i, x in enumerate(brake):
        t = i/RATE
        brake[i] = min(1, 18*t)*exp(-5*t)*(x + .23*sin(tau*(1770*t-520*t*t)+.4*sin(78*t)))
    save('brake', brake)


def surfaces():
    for name, hz, body, scrape in [('asphalt', 1800, 109, .35), ('paving', 3100, 155, .19),
                                    ('tile', 5800, 225, .09), ('soil', 970, 82, .85),
                                    ('splash', 4300, 68, 1.2)]:
        for variant in range(3):
            foot = silence(.43)
            for onset, level in [(.005, 1.), (rng.uniform(.068, .107), .53)]:
                ring(foot, onset, body*rng.uniform(.92, 1.08), .024, level, -140)
                grit = noise(.24, hz)
                for i, x in enumerate(grit):
                    t = i/RATE
                    grit[i] = x*(1.7*exp(-80*t) + scrape*exp(-((t-.056)*22)**2))
                add(foot, onset, grit, level)
                if name == 'tile':
                    ring(foot, onset, 1210, .017, .44*level)
                if name in ('soil', 'splash'):
                    for _ in range(26):
                        ring(foot, onset+rng.uniform(0, .15), rng.uniform(450, 2900), .004,
                             .19*level, 24000 if name == 'splash' else 0)
            save(name + str(variant), foot)
    for name, density, hz, decay in [('rain', 240, 3700, .002), ('tin', 79, 810, .019),
                                     ('lapping', 26, 480, .012), ('frying', 166, 6100, .003)]:
        sound = noise(7, 8200 if name == 'frying' else hz*.78)
        for i, x in enumerate(sound):
            t = i/RATE
            sound[i] = x*(.72+.14*sin(3*t)+.13*sin(7*t) if name != 'lapping' else (.7+.55*sin(4*t))**2)
        for _ in range(density*7):
            onset = rng.uniform(0, 7)
            tone = hz*rng.uniform(.52, 1.39)
            amp = rng.uniform(.08, .77)
            ring(sound, onset, tone, decay, amp, 12500 if name == 'lapping' else 0)
            if name == 'tin':
                ring(sound, onset, 362, .021, amp*.4)
                ring(sound, onset, 2560, .009, amp*.34)
        save(name, sound, True)
    for name, hz in [('street', 185), ('fan', 340), ('leaves', 1450), ('mill', 520)]:
        sound = noise(8, hz)
        for i, x in enumerate(sound):
            t = i/RATE
            if name == 'fan':
                sound[i] = x*(1+.33*sin(63*t)) + .066*sin(tau*99*t+.32*sin(10*t)) + .038*sin(tau*50*t)
            elif name == 'mill':
                sound[i] = x*(.8+.45*sin(89*t)) + .12*sin(tau*150*t) + .09*sin(tau*311*t)
            else:
                sound[i] = x*(.69+.25*sin(1.57*t)+.14*sin(4*t))
        save(name, sound, True)
    crickets = silence(6)
    for i in range(23):
        for j in range(3):
            ring(crickets, i*.26+j*.047, 3950+60*sin(i), .009, .6, 12000)
    save('crickets', crickets, True)


def speech():
    clips = {}
    for name, parts in EXCHANGES.items():
        clip = []
        for part in parts:
            raw = subprocess.check_output(['ffmpeg', '-loglevel', 'error', '-i', BANGLA / (part + '.wav'),
                                           '-ac', '1', '-ar', str(RATE), '-f', 's16le', 'pipe:1'])
            pcm = array.array('h', raw)
            if sys.byteorder != 'little':
                pcm.byteswap()
            if clip:
                clip.extend(silence(.04))
            clip.extend(x / 32768 for x in pcm)
        save(name, clip)
        clips[name] = clip

    # Keep location and weather remarks out of the general crowd loop.
    chatter = [clips[k] for k in ('hello', 'coffee', 'tea', 'bill', 'cricket', 'goodbye')]
    crowd = silence(23)
    for _ in range(9):
        start = rng.uniform(-3, 0)
        while start < 23:
            clip = rng.choice(chatter)
            add(crowd, start, clip, rng.uniform(.36, 1.))
            start += len(clip)/RATE + rng.uniform(.2, 1.1)
    save('crowd', list(lowpass(crowd, 1500)), True)

    # Sports coverage over a distant crowd, with a short station jingle.
    tv = noise(32, 6000)
    peak = max(map(abs, crowd))
    for i in range(len(tv)):
        tv[i] = .002*tv[i] + .06*crowd[i % len(crowd)]/peak
    add(tv, 3.5, clips['cricket'])
    for i, hz in enumerate([523, 659, 784, 1046]):
        ring(tv, 29.8+i*.16, hz, .19, .07)
    save('tv', [a-b for a, b in zip(lowpass(tv, 3150), lowpass(tv, 430))], True)


def bake_soundscape():
    stamp = OUT / 'bank.txt'
    credits = OUT.parent / 'Bangla'
    credits.mkdir(parents=True, exist_ok=True)
    for name in ('CREDITS.txt', 'LICENSE.txt'):
        if not (credits / name).exists() or (BANGLA / name).read_bytes() != (credits / name).read_bytes():
            shutil.copy2(BANGLA / name, credits / name)
    sources = [Path(__file__), ROOT/'Data/Media/bird.wav', ROOT/'Data/Media/cup.wav']
    sources.extend(BANGLA / (part + '.wav') for parts in EXCHANGES.values() for part in parts)
    if stamp.exists() and all(p.stat().st_mtime_ns <= stamp.stat().st_mtime_ns for p in sources):
        files = stamp.read_text().splitlines()
        if ({name + '.pcm' for name in EXCHANGES}.issubset(files)
                and all((OUT / name).is_file() and (OUT / name).stat().st_size for name in files)):
            return
    print('Preparing ambient sounds and Bangla voices…', flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    generated.clear()
    rng.seed(1971)
    traffic()
    surfaces()
    speech()
    for name in ('cup', 'bird'):
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', ROOT/f'Data/Media/{name}.wav',
                        '-ac', '1', '-ar', str(RATE), '-f', 's16le', OUT/f'{name}.pcm'], check=True)
        generated.add(name + '.pcm')
    stamp.write_text('\n'.join(sorted(generated)))


if __name__ == '__main__':
    bake_soundscape()
