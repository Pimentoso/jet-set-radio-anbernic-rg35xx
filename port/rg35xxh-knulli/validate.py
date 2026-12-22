"""Compare a Linux validation capture with the PAL Flycast trace and disc music."""
import argparse
import math
from pathlib import Path
import struct

import audio_test

SAMPLES = 2324
GRIND = 0x8c020b1c


def xyz(words):
    return struct.unpack('>fff', bytes.fromhex(''.join(words)))


def reference(path):
    for line in path.read_text().splitlines():
        if line.startswith('P '):
            row = line.split()
            pad = struct.unpack('<4I', bytes.fromhex(row[1]))
            yield (pad[1], pad[3]), int(row[29], 16), xyz(row[48:51])


def capture(path):
    for line in path.read_text().splitlines():
        addr, repeat, state, *pos = line.split()
        yield (int(addr, 16), int(repeat)), int(state, 16), xyz(pos)


def compare(original, actual):
    # Anchor by pad pointer and repeat count, independently of startup frames.
    expected = list(reference(original))[:SAMPLES]
    rows = list(capture(actual))
    if len(expected) != SAMPLES:
        raise ValueError('Incomplete original PAL trace')
    start = next((i for i, row in enumerate(rows) if row[0] == expected[0][0]), None)
    if start is None or len(rows) - start < SAMPLES:
        raise ValueError(f'Incomplete first PAL segment ({len(rows)} updates, start {start})')
    rows = rows[start:start + SAMPLES]
    differences = 0
    worst = 0
    for i, (ref, got) in enumerate(zip(expected, rows)):
        if ref[0] != got[0]:
            raise ValueError(f'Pad mismatch at sample {i}: {ref[0]} vs {got[0]}')
        differences += ref[1] != got[1]
        distance = math.dist(ref[2], got[2])
        if not math.isfinite(distance):
            raise ValueError(f'Invalid position at sample {i}')
        worst = max(worst, distance)
    grinds = sum(a[1] != b[1] == GRIND for a, b in zip(rows, rows[1:]))
    print(f'{SAMPLES} paired updates, {differences} state differences, {grinds} grinds, '
          f'maximum XYZ distance {worst:.6f}')
    if differences or grinds != 23 or worst > 0.078:
        raise ValueError('Replay outside the Mac PAL baseline')


def check_intro(path):
    # ADXT status 3 plays, 4 drains, then 5 or 0 marks end or retirement.
    # A new request changes the voice ID before the old player resets.
    rows = [tuple(map(int, line.split())) for line in path.read_text().splitlines()]
    pos = 0
    for voice in range(159, 163):
        while pos < len(rows) and rows[pos][2:] != (voice, 3):
            pos += 1
        if pos == len(rows):
            raise ValueError(f'Missing narration {voice}')
        start = rows[pos][0]
        drained = False
        while pos < len(rows):
            frame, phase, current, status = rows[pos]
            if current != voice or phase > 14:
                break
            if status == 4:
                drained = True
            if status == 5 or (drained and status == 0):
                print(f'Voice {voice} completed at frame {frame} after {frame - start} frames')
                break
            pos += 1
        else:
            raise ValueError(f'Incomplete capture of narration {voice}')
        if current != voice or phase > 14:
            raise ValueError(f'Narration {voice} interrupted at frame {frame}')
    if not any(row[1] == 17 for row in rows[pos:]):
        raise ValueError('Comic did not exit')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run', type=Path)
    parser.add_argument('--trace', type=Path, help='original PAL Flycast P-record log')
    parser.add_argument('--audio', action='store_true', help='check stereo title music')
    parser.add_argument('--reference', type=Path, help='also compare title music with a local LET_F1.ADX using FFmpeg')
    parser.add_argument('--intro', action='store_true', help='check New Game narration through comic exit')
    args = parser.parse_args()
    if not (args.audio or args.reference or args.trace or args.intro):
        parser.error('specify --trace, --audio or --intro')
    if args.intro:
        check_intro(args.run / 'intro.txt')
    if args.audio or args.reference:
        audio_test.check_music((args.run / 'music.s16le').read_bytes(), reference=args.reference)
    if args.trace:
        compare(args.trace, args.run / 'player.txt')
