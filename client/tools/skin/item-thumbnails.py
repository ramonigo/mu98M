"""Render inventory thumbnails from existing textured MU item models."""
import pathlib
import struct
import sys
from io import BytesIO

import cv2
import numpy as np
from PIL import Image

import bmdfile


def render(model_path, output, width=128, height=128):
    model = bmdfile.read(model_path)
    faces = []
    files = {p.name.casefold(): p for p in model_path.parent.iterdir()}
    angle = np.deg2rad(25 if model_path.stem.lower().startswith(
        ('helm', 'armor', 'pant', 'glove', 'boot')) else 35)
    c, s = np.cos(angle), np.sin(angle)
    for mesh in model['meshes']:
        stem = pathlib.Path(mesh['texture']).stem.casefold()
        texture = files.get(stem + '.ozj') or files.get(stem + '.ozt')
        if texture is None:
            if stem.startswith('level_man') or stem == 'hide':
                continue
            raise ValueError(f'{model_path.name}: {mesh["texture"]}')
        raw = texture.read_bytes()
        if texture.suffix.lower() == '.ozt':
            image = np.asarray(Image.open(BytesIO(raw[4:])).convert('RGB'))[:, :, ::-1].copy()
        else:
            image = cv2.imdecode(np.frombuffer(raw[24:], np.uint8), cv2.IMREAD_COLOR)
        vertices = np.asarray([v[1] for v in mesh['vertices']])
        xy = np.column_stack((vertices[:, 0]*c-vertices[:, 1]*s, -vertices[:, 2]))
        depth = vertices[:, 0]*s+vertices[:, 1]*c
        uv = np.asarray(mesh['uvs'])
        for triangle in mesh['triangles']:
            count = triangle[0]
            vi = struct.unpack_from('<4h', triangle, 2)[:count]
            ti = struct.unpack_from('<4h', triangle, 18)[:count]
            for i in range(1, count-1):
                a = [vi[j] for j in (0,i,i+1)]
                b = [ti[j] for j in (0,i,i+1)]
                faces.append((depth[a].mean(), xy[a], uv[b], image))
    points = np.concatenate([face[1] for face in faces])
    if width < height and np.ptp(points[:, 0]) > np.ptp(points[:, 1]):
        faces = [(d, xy[:, [1, 0]] * [1, -1], uv, image) for d, xy, uv, image in faces]
        points = np.concatenate([face[1] for face in faces])
    lo, hi = points.min(axis=0), points.max(axis=0)
    scale = min((width-20) / max(hi[0]-lo[0],1e-6), (height-20) / max(hi[1]-lo[1],1e-6))
    canvas = np.full((height, width, 3), (27, 24, 22), dtype=np.uint8)
    for _, pts, uv, image in sorted(faces, key=lambda face: face[0]):
        dst = ((pts-(hi+lo)/2)*scale+[width/2,height/2]).astype(np.float32)
        src = (uv*[image.shape[1]-1, image.shape[0]-1]).astype(np.float32)
        if abs(cv2.contourArea(dst)) < .1 or abs(cv2.contourArea(src)) < .01:
            continue
        warp = cv2.warpAffine(image, cv2.getAffineTransform(src,dst), (width,height),
                             borderMode=cv2.BORDER_WRAP)
        mask = np.zeros((height,width), np.uint8)
        cv2.fillConvexPoly(mask, np.round(dst).astype(np.int32), 255)
        canvas[mask!=0] = warp[mask!=0]
    output.parent.mkdir(parents=True, exist_ok=True)
    if not cv2.imwrite(str(output), canvas):
        raise OSError(output)


if __name__ == '__main__':
    render(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]))
