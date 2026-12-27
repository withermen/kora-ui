"""Check a single Arctian serial boot log, never a substitute for a board test."""
import argparse
import re
from pathlib import Path


def check(text, mode):
    match = re.findall(r'KORA_FRAME (\d+x\d+) backend=(CPU|IVB) draws=(\d+) status=(\d+)', text)
    if (len(match) != 3 or text.count('KORA_FRAME') != 3 or text.count('KORA_DONE') != 1
            or 'KORA error=' in text or 'quarantine' in text):
        raise ValueError('expected one complete demo with three frames and clean shutdown')
    if not (text.rfind('KORA_FRAME') < text.find('KORA_DONE') < text.rfind('jumping to desktop')):
        raise ValueError('incomplete boot after Studio')
    if mode == 'ivb':
        probes = re.findall(r'KORA_IVB device=(\w+) probe=(\d+)', text)
        if (len(probes) != 1 or int(probes[0][0], 16) not in (0x0166, 0x0162)
                or probes[0][1] != '8' or text.find('KORA_IVB device=') > text.find('KORA_FRAME')):
            raise ValueError('missing Gen7 depth and texture probe')
    for i, (resolution, path, draws, status) in enumerate(match, 1):
        expected = ('IVB', str(i), '8') if mode == 'ivb' else ('CPU', '0', '0')
        if resolution != match[0][0] or (path, draws, status) != expected:
            raise ValueError('unexpected frame %d %s' % (i, match[i-1]))
    return match[0][0]


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=['cpu', 'ivb'])
    parser.add_argument('log', type=Path)
    args = parser.parse_args()
    try:
        size = check(args.log.read_text(errors='replace'), args.mode)
    except ValueError as error:
        parser.error(str(error))
    print(f'Boot log OK, {size}, three {args.mode} frames, desktop started')
