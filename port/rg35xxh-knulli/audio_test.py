"""Stereo checks shared with the original Apple Silicon port."""
from array import array
import math
import subprocess

RATE = 44100


def check_music(pcm, reference=None):
    samples = array('h', pcm[:len(pcm) // 4 * 4])
    start = next((i for i in range(0, len(samples), 2)
                  if max(abs(samples[i]), abs(samples[i+1])) > 4), len(samples))
    # Skip the centered voice over the opening bars. The music shares a beat
    # across channels but contains independent left and right material.
    music = samples[start + 6 * RATE:start + 16 * RATE]
    if len(music) != 10 * RATE:
        raise ValueError('Missing title music or incomplete capture')
    left, right = music[::2], music[1::2]
    ll = sum(x*x for x in left)
    rr = sum(x*x for x in right)
    if min(ll, rr) < 100**2 * len(left):
        raise ValueError('Silent music channel')
    corr = sum(x*y for x, y in zip(left, right)) / math.sqrt(ll * rr)
    balance = 10 * math.log10(rr / ll)
    print(f'Right/left {balance:+.2f} dB, stereo correlation {corr:.4f}')
    if abs(balance) > 3 or not 0.4 < corr < 0.9999:
        raise ValueError('Unbalanced, unrelated or duplicated music channels')

    if reference:
        # The first audible sample is one frame after the track starts.
        # Compare seconds 3–5 across several complete PCM buffer wraps.
        track = reference
        raw = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', track,
                                       '-t', '6', '-f', 's16le', '-'])
        expected = array('h', raw)[6 * RATE + 2:10 * RATE + 2]
        for side, actual in enumerate((left, right)):
            target = expected[side::2]
            part = actual[:len(target)]
            score = sum(x*y for x, y in zip(part, target)) / math.sqrt(
                sum(x*x for x in part) * sum(y*y for y in target))
            print(f'Channel {side + 1} correlation with disc {score:.5f}')
            if score < 0.99:
                raise ValueError('Music differs from disc or drifted out of sync')
