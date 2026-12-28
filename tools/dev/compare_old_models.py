#!/usr/bin/env python3
# Compares what ParseOldModel read with what the pes-model Blender add-on's own reader reads of the same .model files.
# usage: compare_old_models.py ADDON/ModelFile.py DUMP_DIR   (DUMP_DIR: pes_old_model_check --dump, without --pes21)
import glob
import importlib.util
import json
import os
import sys

TOLERANCE = 1e-5


def load(path):
    spec = importlib.util.spec_from_file_location('ModelFile', path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def near(a, b):
    return len(a) == len(b) and all(abs(x - y) <= TOLERANCE * max(1.0, abs(x)) for x, y in zip(a, b))


def rest_place(m):
    """The bone's place from its 3x4 inverse bind matrix."""
    a, b, c, tx, d, e, f, ty, g, h, i, tz = m
    det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)
    r = [(e * i - f * h), (c * h - b * i), (b * f - c * e), (f * g - d * i), (a * i - c * g), (c * d - a * f),
         (d * h - e * g), (b * g - a * h), (a * e - b * d)]
    return [-(r[k] * tx + r[k + 1] * ty + r[k + 2] * tz) / det for k in (0, 3, 6)]


def compare(theirs, ours):
    """The differences between the add-on's model and the dump, as texts."""
    if len(theirs.bones) != len(ours['bones']):
        return ['%d bones against %d' % (len(theirs.bones), len(ours['bones']))]
    number = {id(bone): i for i, bone in enumerate(theirs.bones)}
    for i, bone in enumerate(theirs.bones):
        if not near(rest_place(bone.matrix), ours['bones'][i]['pos']):
            return ['bone %s rests elsewhere' % bone.name]
    # A mesh without a face draws nothing: ParseOldModel leaves it out, and one of degenerate faces only is nothing too.
    mine = [m for m in ours['meshes']
            if any(len(set(m['indices'][k:k + 3])) == 3 for k in range(0, len(m['indices']), 3))]
    other = [m for m in theirs.meshes if m.faces]
    if len(other) != len(mine):
        return ['%d meshes against %d' % (len(other), len(mine))]
    out = []
    for n, (a, b) in enumerate(zip(other, mine)):
        if len(a.vertices) != len(b['pos']):
            out.append('mesh %d: %d vertices against %d' % (n, len(a.vertices), len(b['pos'])))
            continue
        index = {id(v): i for i, v in enumerate(a.vertices)}
        for i, v in enumerate(a.vertices):
            if not near([v.position.x, v.position.y, v.position.z], b['pos'][i]):
                out.append('mesh %d vertex %d: position' % (n, i))
                break
            if v.normal is not None and not near([v.normal.x, v.normal.y, v.normal.z], b['nrm'][i]):
                out.append('mesh %d vertex %d: normal' % (n, i))
                break
            if v.uv and not near([v.uv[0].u, v.uv[0].v], b['uv0'][i]):
                out.append('mesh %d vertex %d: uv' % (n, i))
                break
            weights = {}
            if v.boneMapping and a.boneGroup:
                for local, weight in v.boneMapping.items():
                    bone = number[id(a.boneGroup.bones[local])]
                    weights[bone] = weights.get(bone, 0) + weight
            got = {}
            seen = set()
            if b['joints'] and b['group']:
                for local, weight in zip(b['joints'][i], b['weights'][i]):
                    if weight > 0 and local not in seen:
                        seen.add(local)
                        got[b['group'][local]] = got.get(b['group'][local], 0) + weight
            if set(weights) != set(got) or not all(near([weights[k]], [got[k]]) for k in weights):
                out.append('mesh %d vertex %d: weights %s against %s' % (n, i, weights, got))
                break
        # .fmdl faces turn the other way; the add-on leaves degenerate ones out.
        faces = [[index[id(v)] for v in f.vertices] for f in a.faces]
        ind = b['indices']
        got = [[ind[k], ind[k + 2], ind[k + 1]] for k in range(0, len(ind), 3)]
        got = [f for f in got if len(set(f)) == 3]
        if faces != got:
            out.append('mesh %d: faces differ (%d against %d)' % (n, len(faces), len(got)))
    return out


def main():
    if len(sys.argv) != 3:
        sys.exit('usage: compare_old_models.py ADDON/ModelFile.py DUMP_DIR')
    addon = load(sys.argv[1])
    files = sorted(glob.glob(os.path.join(glob.escape(sys.argv[2]), '*.model')))
    differing = refused = vertices = meshes = 0
    for path in files:
        with open(path, 'rb') as f:
            data = f.read()
        with open(path[:-len('.model')] + '.json') as f:
            ours = json.load(f)
        try:
            theirs, _ = addon.readModelBuffer(data, addon.ParserSettings())
        except Exception as e:  # the other reader's own limits are reported, not differences
            refused += 1
            print('%s: the add-on refuses it: %s' % (os.path.basename(path), e))
            continue
        found = compare(theirs, ours)
        meshes += len(ours['meshes'])
        vertices += sum(len(m['pos']) for m in ours['meshes'])
        if found:
            differing += 1
            print('%s: %s' % (os.path.basename(path), '; '.join(found[:4])))
    print('%d files compared (%d meshes, %d vertices): %d differ, %d refused by the add-on'
          % (len(files) - refused, meshes, vertices, differing, refused))
    sys.exit(1 if differing or not files else 0)


if __name__ == '__main__':
    main()
