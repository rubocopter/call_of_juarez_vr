"""Compare lower-body render observations in an inventoried CoJ run."""

import argparse
from collections import Counter
import hashlib
import json
import math
from pathlib import Path
import re
from typing import NamedTuple

from analyze_coj_manual_reload import parse_events, process_id, verify_inventory

EVENT = 'body_lower_render_probe'
WALK_EVENT = 'body_physical_walk_pose'
PHASE_EVENT = 'body_physical_walk_phase'
OBSERVATION_EVENTS = (EVENT, WALK_EVENT, PHASE_EVENT)
ENVELOPE = re.compile(r'^camera_probe_event: event=(?:' + '|'.join(OBSERVATION_EVENTS) + r')\b')
ELEMENTS = ('pelvis', 'left_thigh', 'left_calf', 'left_foot', 'left_toe',
            'right_thigh', 'right_calf', 'right_foot', 'right_toe')
STAGE_RANK = dict(pre_eye=0, left_view_returned=1, right_view_returned=2,
                  post_body_restore=3, body_restore_pending=3)
IDENTITY = ('frame_sequence', 'pose_sequence', 'device_at_frame_start',
            'device_generation_at_frame_start', 'being_generation')
BASE_FIELDS = set(IDENTITY) | {'stage', 'read_only', 'body_restore_faulted'}
# Serialized float32 axes are already unit and orthogonal. This bound allows
# roundoff from the native getters while rejecting malformed bases.
AXIS_TOLERANCE = 2e-4


class Element(NamedTuple):
    index: int
    position: tuple
    axes: tuple


def uint(text, limit, minimum=0):
    if not re.fullmatch(r'[0-9]{1,20}', text) or not minimum <= int(text) < limit:
        raise ValueError('Invalid numeric identity')
    return int(text)


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])


def unit(vector):
    length = math.hypot(*vector)
    return tuple(x/length for x in vector)


def parse_element(value):
    index, *components = value.split(',')
    numbers = tuple(map(float, components))
    if len(numbers) != 9 or not all(math.isfinite(x) and abs(x) <= 3.403e38 for x in numbers):
        raise ValueError('Invalid element values')
    position, up, forward = numbers[:3], numbers[3:6], numbers[6:]
    if (abs(math.hypot(*up)-1) > AXIS_TOLERANCE or
            abs(math.hypot(*forward)-1) > AXIS_TOLERANCE or abs(dot(up, forward)) > AXIS_TOLERANCE):
        raise ValueError('Invalid element basis')
    up = unit(up)
    right = unit(cross(up, forward))
    return Element(uint(index, 2**31), position, (right, up, cross(right, up)))


def parse_observation(event):
    fields = event['fields']
    observed = event['result'] == 'observed'
    expected = BASE_FIELDS | {'pelvis_and_legs'} if observed else BASE_FIELDS
    if (event.get('parse_issues') or event['result'] not in ('observed', 'unavailable') or
            fields.keys() != expected or fields['read_only'] != 'true' or
            fields['stage'] not in STAGE_RANK or fields['body_restore_faulted'] not in ('0', '1')):
        raise ValueError('Invalid lower-body observation')
    identity = {key: uint(fields[key], 2**32 if key == 'device_at_frame_start' else 2**64, 1)
                for key in IDENTITY}
    elements = None
    if observed:
        values = fields['pelvis_and_legs'].split('|')
        if len(values) != len(ELEMENTS):
            raise ValueError('Invalid element count')
        elements = tuple(map(parse_element, values))
        if len({element.index for element in elements}) != len(ELEMENTS):
            raise ValueError('Repeated element identity')
    return dict(line=event['line'], result=event['result'], stage=fields['stage'], identity=identity,
                restore_faulted=fields['body_restore_faulted'] == '1', elements=elements)


def rotation_difference(a, b):
    if a == b:
        return 0.
    cosine = (sum(dot(u, v) for u, v in zip(a, b))-1)/2
    return math.degrees(math.acos(max(-1., min(1., cosine))))


def relative(element, pelvis):
    offset = tuple(x-y for x, y in zip(element.position, pelvis.position))
    return (tuple(dot(offset, axis) for axis in pelvis.axes),
            tuple(tuple(dot(axis, base) for base in pelvis.axes) for axis in element.axes))


def compare(before, after):
    first, last = before['elements'], after['elements']
    left_base, right_base = first[0], last[0]
    legs = []
    for name, old, new in zip(ELEMENTS[1:], first[1:], last[1:]):
        old_position, old_axes = relative(old, left_base)
        new_position, new_axes = relative(new, right_base)
        legs.append(dict(element=name, element_index=old.index,
                         world_position_cm=math.dist(old.position, new.position),
                         world_rotation_deg=rotation_difference(old.axes, new.axes),
                         pelvis_relative_position_cm=math.dist(old_position, new_position),
                         pelvis_relative_rotation_deg=rotation_difference(old_axes, new_axes)))
    return dict(from_stage=before['stage'], to_stage=after['stage'],
                pelvis=dict(world_position_cm=math.dist(left_base.position, right_base.position),
                            world_rotation_deg=rotation_difference(left_base.axes, right_base.axes)),
                legs=legs)


def summarize_frame(frame, rows, runtime_complete):
    ranks = [STAGE_RANK[row['stage']] for row in rows]
    layouts = {tuple(element.index for element in row['elements']) for row in rows if row['elements']}
    conflicts = []
    if any(row['identity'] != rows[0]['identity'] for row in rows[1:]):
        conflicts.append('identity_changed')
    if ranks != sorted(set(ranks)):
        conflicts.append('stage_order_or_duplicate')
    if len(layouts) > 1:
        conflicts.append('element_layout_changed')
    incomplete = []
    if set(ranks) != {0, 1, 2, 3}:
        incomplete.append('missing_stage')
    if any(row['elements'] is None for row in rows):
        incomplete.append('unavailable_stage')
    if any(row['stage'] == 'body_restore_pending' for row in rows):
        incomplete.append('restore_pending')
    if any(row['restore_faulted'] for row in rows):
        incomplete.append('restore_faulted')
    if not runtime_complete:
        incomplete.append('runtime_incomplete')
    state = 'conflicting' if conflicts else 'incomplete' if incomplete else 'compared'
    stages = [{key: row[key] for key in ('stage', 'line', 'result', 'identity', 'restore_faulted')}
              for row in rows]
    return dict(frame_sequence=frame, state=state, issues=conflicts+incomplete, stages=stages,
                comparisons=[compare(a, b) for a, b in zip(rows, rows[1:])] if state == 'compared' else [],
                entry_to_restore=compare(rows[0], rows[-1]) if state == 'compared' else None)


def summarize_transition(previous, current, previous_rows, current_rows):
    old_entry, old_restore = previous_rows[0], previous_rows[-1]
    new_entry = current_rows[0]
    old_identity, new_identity = old_entry['identity'], new_entry['identity']
    issues = []
    if current['frame_sequence'] != previous['frame_sequence'] + 1:
        issues.append('frame_gap')
    if previous['state'] != 'compared' or current['state'] != 'compared':
        issues.append('frame_incomplete')
    if any(old_identity[key] != new_identity[key] for key in (
            'device_at_frame_start', 'device_generation_at_frame_start', 'being_generation')):
        issues.append('owner_changed')
    if new_identity['pose_sequence'] < old_identity['pose_sequence']:
        issues.append('pose_regressed')
    if old_entry['elements'] and new_entry['elements']:
        if tuple(e.index for e in old_entry['elements']) != tuple(e.index for e in new_entry['elements']):
            issues.append('element_layout_changed')
    return dict(from_frame=previous['frame_sequence'], to_frame=current['frame_sequence'],
                state='inconclusive' if issues else 'compared', issues=issues,
                restore_to_entry=compare(old_restore, new_entry) if not issues else None,
                entry_to_entry=compare(old_entry, new_entry) if not issues else None)


def parse_walk_receipt(event):
    fields = event['fields']
    expected = {'frame_sequence', 'being_generation', 'phase', 'weight',
                'local_only', 'mesh_consumption', 'foot_contact'}
    if (event.get('parse_issues') or fields.keys() != expected or
            event['result'] not in ('applied', 'rejected') or fields['local_only'] != 'true' or
            fields['mesh_consumption'] != 'unverified' or fields['foot_contact'] != 'unverified'):
        raise ValueError('Invalid physical-walk receipt')
    phase, weight = float(fields['phase']), float(fields['weight'])
    # Native std::to_string rounds to six decimals, so a phase just below 1
    # and a positive weight close to zero can be serialized as endpoints.
    if not (0 <= phase <= 1 and 0 <= weight <= 1):
        raise ValueError('Invalid physical-walk phase or weight')
    return dict(line=event['line'], result=event['result'],
                frame_sequence=uint(fields['frame_sequence'], 2**64, 1),
                being_generation=uint(fields['being_generation'], 2**64, 1),
                phase=phase, weight=weight)


def parse_phase_observation(event):
    fields = event['fields']
    flags = ('eligible', 'fresh', 'discontinuity', 'direction_changed', 'read_only')
    scalars = ('right_cm', 'forward_cm', 'speed_mps', 'distance_cm', 'phase', 'native_forward', 'native_side')
    expected = set(flags + scalars) | {'frame_sequence', 'pose_sequence', 'being_generation',
                                      'track', 'ode_walk_state', 'foot_contact'}
    tracks = {'none', 'Unarmed_WalkForward', 'Unarmed_WalkBackward', 'Unarmed_WalkLeft', 'Unarmed_WalkRight'}
    if (event.get('parse_issues') or fields.keys() != expected or event['result'] != 'observed' or
            fields['track'] not in tracks or fields['foot_contact'] != 'unverified' or
            any(fields[key] not in ('0', '1') for key in flags)):
        raise ValueError('Invalid physical-walk phase observation')
    values = {key: float(fields[key]) for key in scalars}
    if (not all(math.isfinite(value) for value in values.values()) or
            values['speed_mps'] < 0 or values['distance_cm'] < 0 or not 0 <= values['phase'] <= 1):
        raise ValueError('Invalid physical-walk phase values')
    state = int(fields['ode_walk_state'])
    if not re.fullmatch(r'-?[0-9]{1,10}', fields['ode_walk_state']) or not -(2**31) <= state < 2**31:
        raise ValueError('Invalid native walk state')
    return dict(line=event['line'], frame_sequence=uint(fields['frame_sequence'], 2**64, 1),
                pose_sequence=uint(fields['pose_sequence'], 2**64),
                being_generation=uint(fields['being_generation'], 2**64, 1),
                track=fields['track'], ode_walk_state=state,
                **{key: fields[key] == '1' for key in flags}, **values)


def correlate_phase_observations(observations, frames, receipts):
    by_frame = {frame['frame_sequence']: frame for frame in frames}
    writes = {row['frame_sequence']: row for row in receipts}
    counts = Counter(row['frame_sequence'] for row in observations)
    correlated_tracks = Counter()
    for row in observations:
        number = row['frame_sequence']
        frame = by_frame.get(number)
        write = writes.get(number)
        issues = []
        if counts[number] != 1:
            issues.append('duplicate_phase')
        if frame is None:
            issues.append('missing_render_frame')
        else:
            if frame['state'] != 'compared':
                issues.append('frame_incomplete')
            if any(stage['identity']['being_generation'] != row['being_generation'] for stage in frame['stages']):
                issues.append('owner_changed')
            if any(stage['identity']['pose_sequence'] != row['pose_sequence'] for stage in frame['stages']):
                issues.append('pose_changed')
            if row['line'] >= frame['stages'][0]['line']:
                issues.append('phase_order')
        row['render_frame_sequence'] = number if not issues else None
        if write is None:
            issues.append('missing_write_receipt')
        else:
            if write['state'] != 'correlated':
                issues.append('write_unqualified')
            if write['being_generation'] != row['being_generation'] and 'owner_changed' not in issues:
                issues.append('owner_changed')
            if write['line'] >= row['line']:
                issues.append('write_order')
            # The write receipt uses std::to_string (six decimal places);
            # the phase observation uses nine significant digits.
            if abs(write['phase'] - row['phase']) > 5.01e-7:
                issues.append('phase_mismatch')
        if row['read_only'] or not row['eligible']:
            issues.append('write_ineligible')
        row['issues'] = issues
        row['write_receipt_line'] = write['line'] if not issues else None
        if not issues:
            correlated_tracks[row['track']] += 1
    return dict(observations=observations, observed_track_counts=dict(Counter(row['track'] for row in observations)),
                correlated_track_counts=dict(correlated_tracks))


def correlate_walk_receipts(receipts, frames):
    counts = Counter(row['frame_sequence'] for row in receipts)
    by_frame = {frame['frame_sequence']: frame for frame in frames}
    for row in receipts:
        frame = by_frame.get(row['frame_sequence'])
        issues = []
        if counts[row['frame_sequence']] != 1:
            issues.append('duplicate_receipt')
        if frame is None:
            issues.append('missing_render_frame')
        else:
            if frame['state'] != 'compared':
                issues.append('frame_incomplete')
            if any(stage['identity']['being_generation'] != row['being_generation']
                   for stage in frame['stages']):
                issues.append('owner_changed')
            if row['line'] >= frame['stages'][0]['line']:
                issues.append('receipt_order')
        state = ('rejected' if row['result'] == 'rejected' else
                 'inconclusive' if issues else 'correlated')
        row.update(state=state, issues=issues,
                   render_frame_sequence=row['frame_sequence'] if state == 'correlated' else None)
    states = Counter(row['state'] for row in receipts)
    correlated = [row for row in receipts if row['state'] == 'correlated']
    return dict(receipts=receipts, summary={state: states[state] for state in
                                          ('correlated', 'inconclusive', 'rejected')},
                measurements=walk_measurements(correlated, by_frame))


def walk_measurements(receipts, by_frame):
    """Summarize sampled getter deltas without assigning acceptance thresholds."""
    quartiles = [0, 0, 0, 0]
    for row in receipts:
        # A phase just below 1 may be serialized as 1 by the native logger.
        quartiles[min(3, int(row['phase'] * 4))] += 1
    weights = [row['weight'] for row in receipts]
    measurements = dict(sample_count=len(receipts), phase_quartile_counts=quartiles,
                        weight_range=[min(weights), max(weights)] if weights else None,
                        between_eyes=None, pre_eye_to_post_restore=None)
    for row in receipts:
        frame = by_frame[row['frame_sequence']]
        between_eyes = frame['comparisons'][1]
        for name, comparison in (('between_eyes', between_eyes),
                                 ('pre_eye_to_post_restore', frame['entry_to_restore'])):
            if measurements[name] is None:
                measurements[name] = {}
            maxima = measurements[name]
            for kind, field, unit in (('position', 'pelvis_relative_position_cm', 'value_cm'),
                                      ('rotation', 'pelvis_relative_rotation_deg', 'value_deg')):
                leg = max(comparison['legs'], key=lambda item: item[field])
                if kind not in maxima or leg[field] > maxima[kind][unit]:
                    maxima[kind] = {unit: leg[field], 'frame_sequence': row['frame_sequence'],
                                    'element': leg['element']}
    return measurements


def analyze_evidence(directory):
    root = Path(directory).resolve()
    evidence, _, paths = verify_inventory(root)
    log_name = 'runtime/cojvr.log'
    inventory, = (entry for entry in evidence['files'] if Path(entry['path']).as_posix() == log_name)
    # Analyze the same bytes whose hash is reported, even if a producer copies
    # over the original path after the inventory check.
    log_bytes = paths[log_name].read_bytes()
    log_hash = hashlib.sha256(log_bytes).hexdigest()
    if len(log_bytes) != inventory['size'] or log_hash != inventory['sha256'].lower():
        raise ValueError('Runtime log hash/size changed after inventory verification')
    lines = log_bytes.decode('utf-8-sig').splitlines()
    expected_end = [f"run_end: run_id={evidence['runId']}"] if evidence['runtimeEnded'] is True else []
    if [line for line in lines if line.startswith('run_end:')] != expected_end:
        raise ValueError('Missing or inconsistent native process end marker')
    events = parse_events(lines, evidence, only_events=OBSERVATION_EVENTS)
    observation_lines = {number for number, line in enumerate(lines, 1) if ENVELOPE.match(line)}
    if observation_lines != {entry['line'] for entry in events}:
        raise ValueError('Lower-body observation outside the runtime interval or unexpected log prefix')
    pid = process_id(lines, evidence['runId'], evidence['buildManifestId'])

    grouped = {}
    receipts = []
    phase_observations = []
    last_frame = 0
    for entry in events:
        try:
            if entry['event'] == WALK_EVENT:
                row = parse_walk_receipt(entry)
                frame = row['frame_sequence']
            elif entry['event'] == PHASE_EVENT:
                row = parse_phase_observation(entry)
                frame = row['frame_sequence']
            else:
                row = parse_observation(entry)
                frame = row['identity']['frame_sequence']
            if frame < last_frame:
                raise ValueError('regressing frame sequence')
        except (KeyError, ValueError, OverflowError) as error:
            raise ValueError(f'Lower-body observation on log line {entry["line"]}: {error}') from error
        if entry['event'] == WALK_EVENT:
            receipts.append(row)
        elif entry['event'] == PHASE_EVENT:
            phase_observations.append(row)
        else:
            grouped.setdefault(frame, []).append(row)
        last_frame = frame
    completed = evidence['runtimeEnded']
    frames = [summarize_frame(frame, rows, completed) for frame, rows in grouped.items()]
    counts = Counter(row['state'] for row in frames)
    transitions = [summarize_transition(a, b, grouped[a['frame_sequence']], grouped[b['frame_sequence']])
                   for a, b in zip(frames, frames[1:])]
    adjacent_counts = Counter(row['state'] for row in transitions)
    physical_walk = correlate_walk_receipts(receipts, frames)
    physical_walk['phase_trace'] = correlate_phase_observations(phase_observations, frames, receipts)
    return dict(schemaVersion=3, analysis_type='cojvr-offline-lower-body-render',
                status='observed' if counts['compared'] else 'inconclusive', headset_validated=False,
                provenance=dict(verified=True, runId=evidence['runId'], buildManifestId=evidence['buildManifestId'],
                                processId=pid, runtime_complete=completed, log_sha256=log_hash),
                summary=dict(sampled_frames=len(frames), compared=counts['compared'],
                             incomplete=counts['incomplete'], conflicting=counts['conflicting'],
                             adjacent_compared=adjacent_counts['compared'],
                             adjacent_inconclusive=adjacent_counts['inconclusive']),
                frames=frames, frame_transitions=transitions,
                physical_walk=physical_walk, limits=[
                    'Deltas compare getter results at the logged stage boundaries.',
                    'Renderer identity is recorded at frame start.',
                    'View returns do not qualify eye capture or compositor delivery.',
                    'Adjacent observations do not identify which native update changed the pose or establish elapsed time.',
                    'Pose comparisons do not establish skinning consumption, contact, visual restoration or headset behavior.',
                    'Physical-walk write receipts precede pre-eye observations; entry-to-restore may include deliberate overlay removal.',
                    'A correlated receipt joins native write and getter observations, without a pre-write baseline or proof of skinning.',
                    'Phase observations describe the native tracking-derived clock, not foot contact or visible steps.',
                ])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('evidence_directory', type=Path)
    parser.add_argument('--output', type=Path, required=True,
                        help='Path to a new JSON file outside the evidence directory')
    args = parser.parse_args()
    try:
        destination = args.output.resolve()
        if destination.is_relative_to(args.evidence_directory.resolve()):
            raise ValueError('Output must be outside the evidence directory')
        if args.output.exists() or args.output.is_symlink():
            raise ValueError('Output must be a new file')
        report = analyze_evidence(args.evidence_directory)
        data = json.dumps(report, indent=2, allow_nan=False)+'\n'
        with destination.open('x', encoding='utf-8') as stream:
            stream.write(data)
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.exit(2, f'Lower-body evidence analysis rejected: {error}\n')
    print(json.dumps(report['summary'], indent=2))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
