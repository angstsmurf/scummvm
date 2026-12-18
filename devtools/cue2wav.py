#!/usr/bin/env python3
"""Split the audio tracks of a single-file BINARY cue/bin into WAV files.

CD track N is written as track{N-1}.wav (the first audio track is track1),
which is how ScummVM's Director CD XObjects look them up. Each track runs
from its INDEX 01 to the next track's INDEX 00 (or INDEX 01), so pregaps
are dropped.

Encode the result to FLAC with "flac --best --delete-input-file track*.wav".

usage: cue2wav.py <cuefile> <outdir>
"""
import os
import re
import struct
import sys

SECTOR = 2352


def msf(s):
    m, sec, f = (int(x) for x in s.split(':'))
    return (m * 60 + sec) * 75 + f


def main():
    cue, outdir = sys.argv[1], sys.argv[2]
    base = os.path.dirname(cue)
    tracks = []
    binfile = None
    for line in open(cue, encoding='latin-1'):
        w = line.split()
        if not w:
            continue
        if w[0] == 'FILE':
            binfile = os.path.join(base, re.search(r'"(.*)"', line).group(1))
        elif w[0] == 'TRACK':
            tracks.append({'num': int(w[1]), 'type': w[2], 'idx': {}})
        elif w[0] == 'INDEX':
            tracks[-1]['idx'][int(w[1])] = msf(w[2])
    total = os.path.getsize(binfile) // SECTOR
    os.makedirs(outdir, exist_ok=True)
    with open(binfile, 'rb') as f:
        for i, t in enumerate(tracks):
            if t['type'] != 'AUDIO':
                continue
            start = t['idx'][1]
            if i + 1 < len(tracks):
                nxt = tracks[i + 1]['idx']
                end = nxt.get(0, nxt[1])
            else:
                end = total
            f.seek(start * SECTOR)
            data = f.read((end - start) * SECTOR)
            name = os.path.join(outdir, 'track%d.wav' % (t['num'] - 1))
            with open(name, 'wb') as o:
                o.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVE')
                o.write(b'fmt ' + struct.pack('<IHHIIHH', 16, 1, 2, 44100, 44100 * 4, 4, 16))
                o.write(b'data' + struct.pack('<I', len(data)))
                o.write(data)
            print('%s  CD track %d  %d:%05.2f' % (os.path.basename(name), t['num'],
                  (end - start) // 4500, ((end - start) % 4500) / 75))


main()
