"""Generate a local-only gait table from the user's pinned original archive."""
import argparse
from pathlib import Path
import struct

from coj_lower_body_profiles import DATA0_SHA256, TRACKS, sample_original_frames


MODELS = ('Ray', 'Billy')
DIRECTIONS = ('Forward', 'Backward', 'Left', 'Right')
SAMPLES = 64


def build_table(data0):
    result = bytearray(b'COJWLK1\n' + DATA0_SHA256.encode('ascii'))
    for model in MODELS:
        for direction in DIRECTIONS:
            track = 'Unarmed_Walk' + direction
            start, end = TRACKS[track].frames
            frames = [start + (end - start) * i / SAMPLES for i in range(SAMPLES)]
            for pose in sample_original_frames(data0, model, track, frames):
                for leg in pose['legs']:
                    result.extend(struct.pack('<7f', *leg['translation_cm'], *leg['quaternion_xyzw']))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data0-pak', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    # Keep derived original animation data out of tracked files and public packages.
    work = Path(__file__).resolve().parents[1] / 'work'
    output = args.output.resolve()
    if not output.is_relative_to(work.resolve()):
        parser.error('output must be inside the ignored repository work directory')
    table = build_table(args.data0_pak)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('xb') as stream:
        stream.write(table)
    print(f'{output} ({len(table)} bytes)')


if __name__ == '__main__':
    main()
