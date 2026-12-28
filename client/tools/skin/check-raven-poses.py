"""Copy compatible actions into an isolated BMD and preview their skeletons."""
import html
import pathlib
import sys

import bmdfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'fortnite'))
from fk import fk, mu_euler_quat


def structure(model):
    return [None if b is None else (b['name'], b['parent']) for b in model['bones']]


def frame(model, action):
    bones = model['bones']
    selected = (model['actions'][action]['frames'] - 1) // 2
    parents, positions, rotations = [], [], []
    for bone in bones:
        parent = bone['parent'] if bone else -1
        pos, rot = ((0, 0, 0), (0, 0, 0))
        if bone:
            p, a = bone['keys'][action]
            pos, rot = p[selected], a[selected]
        parents.append(parent)
        positions.append(pos)
        rotations.append(mu_euler_quat(rot))
    return parents, [p for p, _ in fk(parents, positions, rotations)]


def preview(model, actions, out, title='1.02N — mãos em dourado'):
    cols, tile = min(7, len(actions)), 150
    include = (2, 3, 4, 5, 8, 9, 10, 13, 14, 15, 19, 20, 21, 25, 26, 27, 28, 34, 35, 36, 37)
    rows = (len(actions) + cols - 1) // cols
    width, height = cols * tile, rows * tile + 46
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}">',
             '<rect width="100%" height="100%" fill="#131821"/>',
             f'<text x="12" y="25" fill="white" font-family="sans-serif" font-size="14">{html.escape(title)}</text>']
    for i, action in enumerate(actions):
        parents, points = frame(model, action)
        x0, y0 = i % cols * tile, i // cols * tile + 46
        root = points[2]
        def project(index):
            x, y, z = (a - b for a, b in zip(points[index], root))
            return x0 + 75 + (x*.8 - y*.6)*.7, y0 + 80 - z*.8
        parts.append(f'<rect x="{x0+3}" y="{y0}" width="144" height="144" rx="6" fill="#232d3c"/>')
        for j in include:
            if parents[j] < 0:
                continue
            x, y = project(j)
            px, py = project(parents[j])
            parts.append(f'<path d="M {px:.1f} {py:.1f} L {x:.1f} {y:.1f}" stroke="#9bd7ff" stroke-width="2"/>')
        for j in (28, 37):
            x, y = project(j)
            parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3" fill="#ffc764"/>')
        label = html.escape(f'{action} · {model["actions"][action]["frames"]} quadros')
        parts.append(f'<text x="{x0+10}" y="{y0+132}" fill="white" font-family="sans-serif" font-size="12">{label}</text>')
    out.write_text(''.join(parts) + '</svg>', encoding='utf-8')


if __name__ == '__main__':
    paths = [pathlib.Path(x) for x in sys.argv[1:]]
    base, ref = [bmdfile.read(p) for p in paths[:2]]
    assert structure(base) == structure(ref), 'Esqueletos incompatíveis'
    start = len(base['actions'])
    previous = base['actions'][:]
    base['actions'].extend(ref['actions'][start:])
    for a, b in zip(base['bones'], ref['bones']):
        if a is not None:
            a['keys'].extend(b['keys'][start:])
    out = paths[2]
    out.mkdir(parents=True, exist_ok=True)
    bmdfile.write(out/'player-corvo-teste.bmd', base)
    check = bmdfile.read(out/'player-corvo-teste.bmd')
    assert structure(check) == structure(base) and check['actions'][:start] == previous
    assert check['actions'] == base['actions'] and check['bones'] == base['bones'], 'Quadros ou ossos mudaram ao gravar'
    preview(check, range(start, len(check['actions'])), out/'poses-102.svg')
    print(f'{start} ações originais preservadas; {len(check["actions"])-start} extras copiadas e relidas')
