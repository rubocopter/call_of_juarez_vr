"""Measure authored walk direction discontinuities without evaluating game events."""

import argparse
import json
import math
from pathlib import Path
import sys
import zipfile

from coj_animation_channels import Pose, _number, compose, validate_matrix
from coj_lower_body_profiles import (DATA0_SHA256, MESH_HASHES, TRACKS, _NAMES,
                                     sample_original_frame_batches, sample_original_frames,
                                     walk_cycle_frame)


DIRECTIONS = ('Forward', 'Backward', 'Left', 'Right')
ROTATION_INDICES = (0, 1, 2, 4, 5, 6, 8, 9, 10)
DISTAL_INDICES = tuple(i for i, name in enumerate(_NAMES[2:])
                       if name.endswith((' Foot', ' Toe0')))
DISTAL_BY_SIDE = {side: tuple(i for i in DISTAL_INDICES if f' {letter} ' in _NAMES[i+2])
                  for side, letter in (('left', 'L'), ('right', 'R'))}


def _cycle_matrices(cycle):
    names = tuple(row['name'] for row in cycle[0]['legs'])
    if names != _NAMES[2:]:
        raise ValueError('expected the eight leg nodes in canonical order')
    matrices = []
    for pose in cycle:
        if tuple(row['name'] for row in pose['legs']) != names:
            raise ValueError('inconsistent leg node order')
        matrices.append(tuple(validate_matrix(row['world_matrix']) for row in pose['legs']))
    return names, matrices


def _difference(source, target):
    positions = [math.dist(a[12:15], b[12:15]) for a, b in zip(source, target)]
    angles = []
    for a, b in zip(source, target):
        if all(a[i] == b[i] for i in ROTATION_INDICES):
            angles.append(0.)
        else:
            cosine = (sum(a[i]*b[i] for i in ROTATION_INDICES)-1.)/2.
            angles.append(math.degrees(math.acos(max(-1., min(1., cosine)))))
    result = {'position_rms_cm': math.sqrt(sum(x*x for x in positions)/len(positions)),
            'position_max_cm': max(positions),
            'rotation_rms_deg': math.sqrt(sum(x*x for x in angles)/len(angles)),
            'rotation_max_deg': max(angles),
            'distal_position_max_cm': max(positions[i] for i in DISTAL_INDICES),
            'distal_rotation_max_deg': max(angles[i] for i in DISTAL_INDICES)}
    for side, indices in DISTAL_BY_SIDE.items():
        result[f'{side}_distal_position_max_cm'] = max(positions[i] for i in indices)
        result[f'{side}_distal_rotation_max_deg'] = max(angles[i] for i in indices)
    return result


def distal_phase_steps(cycle):
    """Measure successive foot/toe origins under a fixed pelvis, including wrap."""
    count = len(cycle)
    if not 4 <= count <= 64:
        raise ValueError('expected 4 to 64 samples')
    _, matrices = _cycle_matrices(cycle)
    rows = []
    for i, pose in enumerate(matrices):
        next_index = (i+1) % count
        differences = _difference(pose, matrices[next_index])
        rows.append({'phase': i/count, 'next_phase': next_index/count,
                     **{key: value for key, value in differences.items()
                        if key.startswith(('left_distal_', 'right_distal_'))}})
    return rows


def blend_leg_frames(source, target, weight):
    """Interpolate authored locals, then recompose under their shared pelvis."""
    weight = _number(weight, 0., 1., 'blend weight')
    if (source['model'] != target['model'] or source['binding'] != target['binding']
            or source['anchor'] != target['anchor']):
        raise ValueError('incompatible blend anchors or bindings')
    _cycle_matrices([source, target])
    anchor = source['anchor']
    worlds = {anchor['mesh_index']: validate_matrix(anchor['world_matrix'])}
    frames = []
    for a, b in zip(source['legs'], target['legs']):
        index, parent = a['mesh_index'], a['parent_index']
        if (index != b['mesh_index'] or parent != b['parent_index']
                or index in worlds or parent not in worlds):
            raise ValueError('incompatible leg hierarchy')
        poses = [Pose(tuple(row['translation_cm']), tuple(row['quaternion_xyzw'])) for row in (a, b)]
        for pose, row in zip(poses, (a, b)):
            if pose.matrix() != validate_matrix(row['local_matrix']):
                raise ValueError('inconsistent authored local pose')
        if weight in (0., 1.):
            local = poses[int(weight)].matrix()
        else:
            first, second = poses
            qa, qb = (tuple(x/math.hypot(*p.quaternion) for x in p.quaternion) for p in poses)
            dot = sum(x*y for x, y in zip(qa, qb))
            if dot < 0.:
                qb, dot = tuple(-x for x in qb), -dot
            dot = min(1., dot)
            if dot > .9995:
                rotation = tuple((1.-weight)*x+weight*y for x, y in zip(qa, qb))
            else:
                angle = math.acos(dot)
                left = math.sin((1.-weight)*angle)/math.sin(angle)
                right = math.sin(weight*angle)/math.sin(angle)
                rotation = tuple(left*x+right*y for x, y in zip(qa, qb))
            rotation = tuple(x/math.hypot(*rotation) for x in rotation)
            translation = tuple((1.-weight)*x+weight*y for x, y in zip(first.translation, second.translation))
            local = Pose(translation, rotation).matrix()
        worlds[index] = compose(local, worlds[parent])
        frames.append(worlds[index])
    return tuple(frames)


def compare_cycles(source, target):
    """Compare equally spaced normalized phases under one common pelvis anchor."""
    count = len(source)
    if not 4 <= count <= 64 or len(target) != count:
        raise ValueError('expected matching cycles with 4 to 64 samples')
    source_names, source_matrices = _cycle_matrices(source)
    target_names, target_matrices = _cycle_matrices(target)
    if source_names != target_names:
        raise ValueError('different leg node order between cycles')
    rows = []
    for index, pose in enumerate(source_matrices):
        differences = [_difference(pose, candidate) for candidate in target_matrices]
        best = min(range(count), key=lambda i: (differences[i]['position_rms_cm'],
                                                differences[i]['rotation_rms_deg'], i))
        rows.append({'source_phase': index/count, 'same_phase': differences[index],
                     'best_position_phase': best/count, 'best_position': differences[best]})
    return rows


def measure_blend(source, target, rows, steps):
    """Advance both sampled cycles; compare a smoothstep blend with a hard cut."""
    count = len(source)
    if type(steps) is not int or not 1 <= steps <= count:
        raise ValueError('blend steps must be between 1 and the sample count')
    source_batches = [source[step:] + source[:step] for step in range(steps+1)]
    target_batches = [target[step:] + target[:step] for step in range(steps+1)]
    return _measure_blend(rows, source_batches, target_batches)


def _measure_blend(rows, source_batches, target_batches):
    count = len(source_batches[0])
    results = []
    for i, row in enumerate(rows):
        j = round(row['best_position_phase']*count)
        paths = _measure_paths(source_batches, target_batches, i, j)
        results.append({'source_phase': row['source_phase'], 'target_phase': row['best_position_phase'],
                        'blended_max_step': paths['blended'], 'abrupt_max_step': paths['abrupt']})
    return results


def _measure_paths(source_batches, target_batches, i, j):
    steps = len(source_batches)-1
    previous = abrupt_previous = tuple(r['world_matrix'] for r in source_batches[0][i]['legs'])
    blended_steps, abrupt_steps = [], []
    for step in range(1, steps+1):
        progress = step/steps
        weight = progress*progress*(3.-2.*progress)
        a, b = source_batches[step][i], target_batches[step][j]
        blended = blend_leg_frames(a, b, weight)
        abrupt = tuple(r['world_matrix'] for r in b['legs'])
        blended_steps.append(_difference(previous, blended))
        abrupt_steps.append(_difference(abrupt_previous, abrupt))
        previous, abrupt_previous = blended, abrupt
    return {path: {key: max(r[key] for r in metrics) for key in metrics[0]}
            for path, metrics in (('blended', blended_steps), ('abrupt', abrupt_steps))}


def search_reversal_paths(source_batches, target_batches):
    """Independently minimize worst sampled distal displacement for each path."""
    count = len(source_batches[0]) if source_batches else 0
    steps = len(source_batches)-1
    if (not 4 <= count <= 64 or not 1 <= steps <= min(16, count)
            or len(target_batches) != steps+1
            or any(len(batch) != count for batch in (*source_batches, *target_batches))):
        raise ValueError('expected matching bounded distance phase batches')

    def score(metrics, index):
        return (metrics['distal_position_max_cm'], metrics['position_rms_cm'],
                metrics['distal_rotation_max_deg'], metrics['rotation_rms_deg'], index)

    results = []
    for i in range(count):
        best = {}
        for j in range(count):
            for path, metrics in _measure_paths(source_batches, target_batches, i, j).items():
                if path not in best or score(metrics, j) < score(*best[path]):
                    best[path] = (metrics, j)
        results.append({'source_phase': i/count, **{
            path: {'target_phase': j/count, 'max_step': metrics}
            for path, (metrics, j) in best.items()}})
    return results


def _phase_frames(track, count):
    start, end = TRACKS[track].frames
    return [start+(end-start)*i/count for i in range(count)]


def distance_frame_batches(track, count, steps, step_cm):
    """Index each distance offset by the original normalized phase sample."""
    if type(count) is not int or not 4 <= count <= 64:
        raise ValueError('expected 4 to 64 samples')
    if type(steps) is not int or not 1 <= steps <= min(count, 16):
        raise ValueError('distance blend steps must be between 1 and the smaller of 16 or the sample count')
    spec = TRACKS.get(track)
    if spec is None or spec.parameter_semantics != 'movement_distance_cm_per_cycle':
        raise ValueError('distance sampling requires an active distance-normalized walk track')
    step_cm = _number(step_cm, 0., spec.parameter/steps, 'distance step in centimetres')
    if step_cm == 0.:
        raise ValueError('distance step must be positive')
    starts = [spec.parameter*i/count for i in range(count)]
    return [_phase_frames(track, count)] + [
        [walk_cycle_frame(track, start+step*step_cm)[1] for start in starts]
        for step in range(1, steps+1)
    ]


def analyze(data0_path, model, count, blend_steps=4, *, distance_step_cm=None,
            reversal_phase_search=False):
    if type(count) is not int or not 4 <= count <= 64:
        raise ValueError('expected 4 to 64 samples')
    if type(blend_steps) is not int or not 1 <= blend_steps <= count:
        raise ValueError('blend steps must be between 1 and the sample count')
    if reversal_phase_search and distance_step_cm is None:
        raise ValueError('reversal phase search requires distance progression')
    cycles = {}
    advance = {}
    for direction in DIRECTIONS:
        track = 'Unarmed_Walk'+direction
        if distance_step_cm is None:
            cycles[direction] = sample_original_frames(data0_path, model, track, _phase_frames(track, count))
        else:
            frames = distance_frame_batches(track, count, blend_steps, distance_step_cm)
            advance[direction] = sample_original_frame_batches(data0_path, model, track, frames)
            cycles[direction] = advance[direction][0]
    anchor = cycles['Forward'][0]['anchor']['sha256']
    if any(pose['anchor']['sha256'] != anchor for poses in cycles.values() for pose in poses):
        raise ValueError('walk cycles have different pelvis anchors')
    transitions = []
    for source in DIRECTIONS:
        for target in DIRECTIONS:
            if source == target:
                continue
            rows = compare_cycles(cycles[source], cycles[target])
            if distance_step_cm is None:
                blend = measure_blend(cycles[source], cycles[target], rows, blend_steps)
            else:
                blend = _measure_blend(rows, advance[source], advance[target])
            worst_step = {
                path: {metric: max(row[f'{path}_max_step'][metric] for row in blend)
                       for metric in blend[0][f'{path}_max_step']}
                for path in ('blended', 'abrupt')
            }
            transitions.append({'source': source, 'target': target, 'samples': rows,
                                'same_phase_worst_rms_cm': max(row['same_phase']['position_rms_cm'] for row in rows),
                                'best_position_worst_rms_cm': max(row['best_position']['position_rms_cm'] for row in rows),
                                'blend_samples': blend,
                                'worst_step': worst_step,
                                'blend_worst_step_rms_cm': worst_step['blended']['position_rms_cm'],
                                'abrupt_worst_step_rms_cm': worst_step['abrupt']['position_rms_cm']})
            if reversal_phase_search and {source, target} == {'Forward', 'Backward'}:
                optimized = search_reversal_paths(advance[source], advance[target])
                transitions[-1]['reversal_phase_search'] = {
                    'samples': optimized,
                    'worst_step': {path: {metric: max(row[path]['max_step'][metric] for row in optimized)
                                          for metric in optimized[0][path]['max_step']}
                                   for path in ('blended', 'abrupt')}
                }
    tracks = {direction: {'clip': poses[0]['clip']['source'],
                          'distal_phase_steps': distal_phase_steps(poses),
                          'samples': [{'pose_sha256': pose['pose_sha256'],
                                       'native_ticks': pose['clip']['native_truncated_ticks']}
                                      for pose in poses]}
              for direction, poses in cycles.items()}
    if distance_step_cm is not None:
        for direction, track in tracks.items():
            track['distance_cm_per_cycle'] = TRACKS['Unarmed_Walk'+direction].parameter
            track['advance_native_ticks'] = [[pose['clip']['native_truncated_ticks'] for pose in batch]
                                             for batch in advance[direction][1:]]
    return {'model': model, 'pelvis_sha256': anchor, 'tracks': tracks, 'transitions': transitions}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data0-pak', required=True, type=Path)
    parser.add_argument('--model', choices=tuple(MESH_HASHES))
    parser.add_argument('--samples', type=int, default=16)
    parser.add_argument('--blend-steps', type=int, default=4)
    parser.add_argument('--distance-step-cm', type=float,
                        help='advance each clip by this distance per step, wrapping by its own cycle length')
    parser.add_argument('--reversal-phase-search', action='store_true',
                        help='search longitudinal reversal trajectories independently for blend and hard cut')
    args = parser.parse_args(argv)
    try:
        models = [args.model] if args.model else MESH_HASHES
        by_distance = args.distance_step_cm is not None
        report = {'schema_version': 4 if args.reversal_phase_search else 3 if by_distance else 2,
                  'archive_sha256': DATA0_SHA256,
                  'samples_per_cycle': args.samples, 'runtime_writer_implemented': False,
                  'blend_steps': args.blend_steps, 'blend_curve': 'smoothstep',
                  'headset_validated': False,
                  'limitations': ['Shared bind pelvis; no root motion, events or live actor.',
                                  'Best position is a discrete grid search.',
                                  'Per-side phase steps are displacements between successive sampled poses, including the wrap; they do not label a support foot.',
                                  'Distal maxima measure foot/toe bone origins and rotation under the fixed pelvis; they do not establish sole contact, ground height or physical gait.'],
                  'models': [analyze(args.data0_pak, model, args.samples, args.blend_steps,
                                     distance_step_cm=args.distance_step_cm,
                                     reversal_phase_search=args.reversal_phase_search) for model in models]}
        if args.reversal_phase_search:
            report['limitations'].append('Reversal search independently minimizes worst sampled distal displacement for each path; it is an offline grid optimum, with no foot contact or runtime selection authority.')
        if by_distance:
            report['distance_step_cm'] = args.distance_step_cm
            report['blend_distance_cm'] = args.blend_steps * args.distance_step_cm
            report['limitations'].insert(2, 'Distances advance authored phase only; no root travel or gait duration is modeled.')
        else:
            report['limitations'].insert(2, 'Blend advances both cycles by equal normalized phase steps; no physical distance or duration is inferred.')
        print(json.dumps(report, indent=2, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
        print(f'walk transition analysis rejected: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
