"""Extract only Wick's v3 constants and weights, without simulator dependencies."""
import argparse
from pathlib import Path
import re


def extract(tune, weights, knobs):
    defines = dict(re.findall(r'^#define\s+(WK_\w+)\s+(\S+)', tune, re.M))
    if 'WK_PIN_ARM' not in defines or 'WK_GUST_TELL' not in defines:
        raise ValueError('Expected the eight-action Wick v3 mob_tune.h')
    # Exported training knobs can differ from the compile-time defaults.
    # An explicit final knobs file takes precedence over the comment.
    params = '\n'.join(l for l in weights.splitlines() if 'Knobs used' in l)
    params = re.sub(r'wk_idle=(\d+)/(\d+)/(\d+)',
                    r'wk_idle_p1=\1 wk_idle_p2=\2 wk_idle_p3=\3', params)
    for name, value in re.findall(r'(\w+)=(\d+)', params + '\n' + knobs):
        key = name.upper()
        if not key.startswith('WK_'):
            key = 'WK_' + key
        if key in defines or key == 'WK_GUST_BAG':
            defines[key] = value
    defines['WK_MAX_CHARGES'] = '5'
    defines['WK_GUST_N'] = '5'
    out = ['// Generated with tools/sync_wick.py']
    out.extend(f'#define {k} {v}' for k, v in defines.items())
    for name, shape, dest in [('wick_w', '[8][8]', 'WK_WEIGHTS'),
                              ('wick_glide_w', '[8]', 'WK_GLIDE_W')]:
        hit = re.search(r'\b' + name + re.escape(shape) + r'\s*=\s*(\{[^;]*\});', weights)
        if not hit or re.search(r'[^,{}\s\d-]', hit[1]):
            raise ValueError(f'Expected v3 {name}{shape}, please re-export ai_weights.h')
        values = [int(v) for v in re.findall(r'-?\d+', hit[1])]
        if len(values) != 8**shape.count('[') or any(not -128 <= v <= 127 for v in values):
            raise ValueError(f'Bad int8 tensor {name}')
        out.append(f'static const int8_t {dest}{shape} = {hit[1]};')
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sim', type=Path, help='tools/sim directory')
    parser.add_argument('--knobs', type=Path)
    parser.add_argument('--out', type=Path, default=Path('src/wick_trained.h'))
    args = parser.parse_args()
    result = extract((args.sim / 'src/mob_tune.h').read_text(encoding='utf8'),
                     (args.sim / 'out/ai_weights.h').read_text(encoding='utf8'),
                     args.knobs.read_text(encoding='utf8') if args.knobs else '')
    args.out.write_bytes(result.encode('ascii'))
