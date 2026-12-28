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
FOLEY = ROOT / 'Data/Foley'
BANGLA = ROOT / 'Data/Bangla'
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
    for name, hz, knock in [('motor', 52, .16), ('launch', 26, .8)]:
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


def decode(path):
    raw = subprocess.check_output(['ffmpeg', '-loglevel', 'error', '-i', path,
                                   '-ac', '1', '-ar', str(RATE), '-f', 's16le', 'pipe:1'])
    pcm = array.array('h', raw)
    if sys.byteorder != 'little':
        pcm.byteswap()
    return [x / 32768 for x in pcm]


def surfaces():
    soles = []
    for name, starts in [('paving', (.315, 1.20, 3.29, 5.58)), ('tile', (.73, 1.25, 2.34, 2.89))]:
        steps = decode(FOLEY / (name + '.flac'))
        for take, start in enumerate(starts):
            foot = steps[round(start*RATE):round((start+.34)*RATE)]
            for i in range(1200):
                foot[-1-i] *= i / 1200
            if name == 'paving':
                peak = max(map(abs, foot))
                soles.append([x/peak for x in foot])
            save(name + str(take), foot)

    # A heel, then a shifting sole. Splash is just spray, with no second heel.
    for name, hz, scrape in [('asphalt', 2300, .32), ('soil', 900, .75), ('splash', 4400, .55)]:
        for take in range(4):
            foot = noise(.35, hz)
            roll = rng.uniform(.04, .105)
            for i, x in enumerate(foot):
                t = i / RATE
                heel = 0 if name == 'splash' else .8*exp(-65*t)
                foot[i] = x*(heel + scrape*exp(-((t-roll)*22)**2))
            if name == 'asphalt':
                ring(foot, .008, rng.uniform(175, 250), .013, .16, -180)
            else:
                for _ in range(25):
                    ring(foot, rng.uniform(.01, .18), rng.uniform(450, 2900), .004,
                         rng.uniform(.02, .15), 24000 if name == 'splash' else 0)
            if name != 'splash':
                # Keep the irregular heel transient. The ground changes the
                # high frequency response and the texture of the sole rolling.
                add(foot, 0, lowpass(soles[take], 1450 if name == 'asphalt' else 690), 2.4)
            save(name + str(take), foot)

    for name, density, hz, decay in [('rain', 240, 3700, .002), ('lapping', 26, 480, .012)]:
        sound = noise(7, hz*.78)
        for i, x in enumerate(sound):
            t = i/RATE
            sound[i] = x*(.72+.14*sin(3*t)+.13*sin(7*t) if name != 'lapping' else (.7+.55*sin(4*t))**2)
        for _ in range(density*7):
            ring(sound, rng.uniform(0, 7), hz*rng.uniform(.52, 1.39), decay,
                 rng.uniform(.08, .77), 12500 if name == 'lapping' else 0)
        save(name, sound, True)
    for name in ('tin', 'tyres', 'frying', 'diesel', 'busRun', 'cng', 'cngRun'):
        clip = decode(FOLEY / (name + '.flac'))
        if name == 'frying':
            # A few oil pops sit 38 dB above the sizzle. Tame those peaks
            # before matching levels so the bed is audible at the stove.
            rms = math.sqrt(sum(x*x for x in clip) / len(clip))
            clip = [math.tanh(x / (5*rms)) for x in clip]
        save(name, clip, True)
    drop = silence(.33)
    for hz, strength in [(362, .37), (825, .65), (2560, .29)]:
        ring(drop, .003, hz, .024, strength)
    save('drop', drop)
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


def crowd_and_tv():
    crowd = decode(FOLEY / 'crowd.flac')
    save('crowd', crowd.copy(), True)

    # Keep broadcast texture indistinct. Spoken lines belong to conversations.
    tv = noise(32, 6000)
    peak = max(map(abs, crowd))
    for i in range(len(tv)):
        tv[i] = .002*tv[i] + .06*crowd[i % len(crowd)]/peak
    for i, hz in enumerate([523, 659, 784, 1046]):
        ring(tv, 29.8+i*.16, hz, .19, .07)
    save('tv', [a-b for a, b in zip(lowpass(tv, 3150), lowpass(tv, 430))], True)


def neighbourhoods():
    # Two insects answer at slightly different rates, leaving quiet gaps.
    # Give each chirp a short attack instead of a sharp ringing transient.
    crickets = silence(9)
    for start, hz, strength in ((.19, 3790, 1.), (1.28, 4430, .54)):
        while start < 8.6:
            freq = hz + rng.uniform(-95, 95)
            for j in range(rng.randrange(2, 5)):
                pulse = (sin(tau*t/.062)**2 * sin(tau*t*(freq+2900*t))
                         for t in (i/RATE for i in samples(.031)))
                add(crickets, start+j*.045, pulse, strength*rng.uniform(.48,1))
            start += rng.uniform(.34,.56) + (rng.uniform(.7,1.5) if rng.random()<.28 else 0)
    save('crickets', crickets, True)

    # Short, irregular strokes of a stiff broom on paving.
    sweep = noise(2.6, 3300)
    for i, x in enumerate(sweep):
        t = i/RATE
        contact = sum(exp(-((t-start)*10)**2) for start in (.31, .96, 1.61, 2.14))
        sweep[i] = x*contact*(.63+.25*sin(137*t)+.12*sin(319*t))
    save('broom', sweep)

    # Wooden crates being set down, followed by a metal weighing pan.
    for take in range(2):
        scale = silence(1.65)
        for t in (.04, .11, .54+take*.27):
            tap = noise(.14, 1050)
            add(scale, t, (x*exp(-36*i/RATE) for i,x in enumerate(tap)), .8)
            ring(scale, t, rng.uniform(161, 234), .034, .28, -180)
        for t in (.77+take*.25, .86+take*.24):
            for hz in (693, 1174, 2681, 3347):
                ring(scale, t, hz*rng.uniform(.97,1.03), .083, .128)
        save('market'+str(take), scale)

    # Bubbles under a grate. A changing air pocket bends each pitch up.
    water = noise(5, 780)
    for _ in range(284):
        ring(water, rng.uniform(0,5), rng.uniform(310,1280), rng.uniform(.004,.021),
             rng.uniform(.07,.68), rng.uniform(2900,8900))
    save('runoff', water, True)

    # Throaty, pulsed calls on the bank at dusk.
    frog = silence(1.6)
    for onset, hz in ((.08, 340), (.79, 294)):
        for i in samples(.46):
            t = i/RATE
            phase = tau*(hz*t-106*t*t)+.6*sin(t*146)
            throat = sin(tau*t/.92)**2 * (.58+.42*sin(t*236))
            frog[i+round(onset*RATE)] = throat*(sin(phase)+.5*sin(2*phase)+.34*sin(3*phase))
    save('frog', frog)


def bake_soundscape():
    stamp = OUT / 'bank.txt'
    credits = OUT.parent / 'Bangla'
    credits.mkdir(parents=True, exist_ok=True)
    for name in ('CREDITS.txt', 'LICENSE.txt'):
        if not (credits / name).exists() or (BANGLA / name).read_bytes() != (credits / name).read_bytes():
            shutil.copy2(BANGLA / name, credits / name)
    shutil.copy2(FOLEY / 'CREDITS.txt', OUT.parent / 'Foley-CREDITS.txt')
    sources = [Path(__file__), *FOLEY.glob('*.flac'), ROOT/'Data/Media/bird.wav', ROOT/'Data/Media/cup.wav']
    if stamp.exists() and all(p.stat().st_mtime_ns <= stamp.stat().st_mtime_ns for p in sources):
        files = stamp.read_text().splitlines()
        if files and all((OUT / name).is_file() and (OUT / name).stat().st_size for name in files):
            return
    print('Preparing ambient sounds…', flush=True)
    OUT.mkdir(parents=True, exist_ok=True)
    generated.clear()
    rng.seed(1971)
    traffic()
    surfaces()
    crowd_and_tv()
    neighbourhoods()
    for name in ('cup', 'bird'):
        subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-i', ROOT/f'Data/Media/{name}.wav',
                        '-ac', '1', '-ar', str(RATE), '-f', 's16le', OUT/f'{name}.pcm'], check=True)
        generated.add(name + '.pcm')
    stamp.write_text('\n'.join(sorted(generated)))


if __name__ == '__main__':
    bake_soundscape()
