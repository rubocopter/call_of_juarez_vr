"""Inventoried-log tests for the lower-body render witness."""

import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1] / 'tools'
sys.path.insert(0, str(TOOLS))
import analyze_coj_lower_body_render as analysis
from analyze_coj_manual_reload import read_events

BUILD = 'a' * 64
RUN = 'lower-body-fixture'
START = f'run_start: run_id={RUN} build_manifest_id={BUILD} pid=1742'
END = f'run_end: run_id={RUN}'


def elements(*, turn=False, toe_shift=0, alias=False):
    records = []
    for i in range(9):
        x, y, z = (float(i), -float(i), float(i > 0))
        if i == 8:
            x += toe_shift
        position = (10+z, y, -x) if turn else (x, y, z)
        forward = (1, 0, 0) if turn else (0, 0, 1)
        row = (i-1 if alias and i == 8 else i, *position, 0, 1, 0, *forward)
        records.append(','.join(map(str, row)))
    return '|'.join(records)


def event(stage, *, status='observed', values=None, **overrides):
    fields = dict(frame_sequence=90, pose_sequence=152, device_at_frame_start=245,
                  device_generation_at_frame_start=3, being_generation=7,
                  stage=stage, read_only='true', body_restore_faulted=0)
    if status == 'observed' or values is not None:
        fields['pelvis_and_legs'] = elements() if values is None else values
    fields.update(overrides)
    return f'camera_probe_event: event=body_lower_render_probe result={status} detail=' + ';'.join(
        f'{key}={value}' for key, value in fields.items())


def full_frame():
    return [event(stage) for stage in
            ('pre_eye', 'left_view_returned', 'right_view_returned', 'post_body_restore')]


def walk_receipt(result='applied', **overrides):
    fields = dict(frame_sequence=90, being_generation=7, phase='0.25', weight='0.5',
                  local_only='true', mesh_consumption='unverified', foot_contact='unverified')
    fields.update(overrides)
    return f'camera_probe_event: event=body_physical_walk_pose result={result} detail=' + ';'.join(
        f'{key}={value}' for key, value in fields.items())


def phase_observation(**overrides):
    fields = dict(frame_sequence=90, pose_sequence=152, being_generation=7,
                  eligible=1, fresh=1, discontinuity=0, direction_changed=0,
                  track='Unarmed_WalkForward', right_cm=0, forward_cm=2,
                  speed_mps=0.4, distance_cm=58.61875, phase='0.25',
                  ode_walk_state=0, native_forward=0, native_side=0,
                  read_only=0, foot_contact='unverified')
    fields.update(overrides)
    return 'camera_probe_event: event=body_physical_walk_phase result=observed detail=' + ';'.join(
        f'{key}={value}' for key, value in fields.items())


class LowerBodyRenderAnalysis(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / 'evidence'
        (self.root / 'runtime').mkdir(parents=True)

    def write_evidence(self, lines, *, ended=True, preamble=(), end_marker=END):
        build = json.dumps({'manifestId': BUILD}).encode()
        run = dict(runId=RUN, buildManifestId=BUILD, buildManifestSha256=hashlib.sha256(build).hexdigest(),
                   deployment=[dict(destination='d3d9.dll', sha256='d'*64)])
        files = {
            'build-manifest.json': build,
            'run-manifest.json': json.dumps(run).encode(),
            'runtime/cojvr.log': ('\n'.join([*preamble, START, *lines] +
                                          ([end_marker] if ended else []))+'\n').encode(),
        }
        inventory = []
        for name, data in files.items():
            (self.root / name).write_bytes(data)
            inventory.append(dict(path=name, size=len(data), sha256=hashlib.sha256(data).hexdigest()))
        manifest = dict(schemaVersion=1, manifestType='cojvr-run-evidence', runId=RUN,
                        buildManifestId=BUILD, runtimeStarted=True, runtimeEnded=ended,
                        incomplete=not ended, files=inventory,
                        deploymentChecks=[dict(destination='d3d9.dll', matches=True,
                                               expectedSha256='d'*64, actualSha256='d'*64)])
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest), encoding='utf-8')

    def report(self, lines, **kwargs):
        self.write_evidence(lines, **kwargs)
        return analysis.analyze_evidence(self.root)

    def test_distinguishes_pelvis_motion_from_pose_change_between_eyes(self):
        rows = full_frame()
        rows[1] = event('left_view_returned', values=elements(turn=True))
        rows[2] = event('right_view_returned', values=elements(turn=True, toe_shift=3))
        report = self.report(rows)
        self.assertEqual(report['status'], 'observed')
        self.assertEqual(report['provenance']['processId'], 1742)
        self.assertFalse(report['headset_validated'])
        frame, = report['frames']
        self.assertEqual([row['line'] for row in frame['stages']], [2, 3, 4, 5])
        first, eyes, restoration = frame['comparisons']
        self.assertAlmostEqual(first['pelvis']['world_position_cm'], 10)
        self.assertAlmostEqual(first['pelvis']['world_rotation_deg'], 90)
        for leg in first['legs']:
            self.assertAlmostEqual(leg['pelvis_relative_position_cm'], 0)
            self.assertAlmostEqual(leg['pelvis_relative_rotation_deg'], 0)
        self.assertEqual((eyes['from_stage'], eyes['to_stage']), ('left_view_returned', 'right_view_returned'))
        self.assertEqual(eyes['legs'][-1]['element'], 'right_toe')
        self.assertAlmostEqual(eyes['legs'][-1]['pelvis_relative_position_cm'], 3)
        self.assertEqual(restoration['to_stage'], 'post_body_restore')

    def test_conflicting_identity_order_or_duplicate_stage_never_yields_comparisons(self):
        rows = full_frame()
        cases = [[rows[0], event('left_view_returned', being_generation=8), *rows[2:]],
                 [rows[0], event('left_view_returned', pose_sequence=153), *rows[2:]],
                 [rows[0], event('left_view_returned', device_generation_at_frame_start=4), *rows[2:]],
                 [rows[0], rows[2], rows[1], rows[3]],
                 [rows[0], rows[1], rows[1], *rows[2:]]]
        changed_ids = elements().split('|')
        changed_ids[8] = changed_ids[8].replace('8,', '9,', 1)
        cases.append([rows[0], event('left_view_returned', values='|'.join(changed_ids)), *rows[2:]])
        for events in cases:
            with self.subTest(events=[row.partition('stage=')[2].split(';')[0] for row in events]):
                frame, = self.report(events)['frames']
                self.assertEqual(frame['state'], 'conflicting')
                self.assertEqual(frame['comparisons'], [])

    def test_direct_restore_and_adjacent_frame_comparisons(self):
        rows = full_frame()
        rows[1] = event('left_view_returned', values=elements(turn=True, toe_shift=3))
        rows[2] = event('right_view_returned', values=elements(turn=True, toe_shift=3))
        next_rows = [event(stage, frame_sequence=91, pose_sequence=153,
                           values=elements(turn=True, toe_shift=2))
                     for stage in ('pre_eye', 'left_view_returned', 'right_view_returned', 'post_body_restore')]
        report = self.report(rows + next_rows)
        first, second = report['frames']
        closure = first['entry_to_restore']
        self.assertEqual((closure['from_stage'], closure['to_stage']), ('pre_eye', 'post_body_restore'))
        self.assertAlmostEqual(closure['legs'][-1]['pelvis_relative_position_cm'], 0)
        self.assertAlmostEqual(first['comparisons'][0]['legs'][-1]['pelvis_relative_position_cm'], 3)
        transition, = report['frame_transitions']
        self.assertEqual((transition['from_frame'], transition['to_frame']), (90, 91))
        self.assertEqual(transition['state'], 'compared')
        self.assertAlmostEqual(transition['restore_to_entry']['legs'][-1]['pelvis_relative_position_cm'], 2)
        self.assertAlmostEqual(transition['entry_to_entry']['pelvis']['world_rotation_deg'], 90)
        self.assertEqual(report['summary']['adjacent_compared'], 1)

    def test_interframe_comparisons_require_continuity(self):
        for overrides, reason in (({'frame_sequence': 92}, 'frame_gap'),
                                  ({'being_generation': 8}, 'owner_changed'),
                                  ({'device_at_frame_start': 246}, 'owner_changed'),
                                  ({'device_generation_at_frame_start': 4}, 'owner_changed'),
                                  ({'pose_sequence': 151}, 'pose_regressed')):
            fields = dict(frame_sequence=91, pose_sequence=153)
            fields.update(overrides)
            next_rows = [event(stage, **fields) for stage in
                         ('pre_eye', 'left_view_returned', 'right_view_returned', 'post_body_restore')]
            with self.subTest(reason=reason, overrides=overrides):
                report = self.report(full_frame() + next_rows)
                transition, = report['frame_transitions']
                self.assertEqual(transition['state'], 'inconclusive')
                self.assertIn(reason, transition['issues'])
                self.assertIsNone(transition['restore_to_entry'])
                self.assertIsNone(transition['entry_to_entry'])
        report = self.report(full_frame()[:3] + [event('pre_eye', frame_sequence=91, pose_sequence=153)])
        self.assertIsNone(report['frames'][0]['entry_to_restore'])
        self.assertIn('frame_incomplete', report['frame_transitions'][0]['issues'])
        changed_ids = elements().split('|')
        changed_ids[8] = changed_ids[8].replace('8,', '9,', 1)
        next_rows = [event(stage, frame_sequence=91, pose_sequence=153, values='|'.join(changed_ids))
                     for stage in ('pre_eye', 'left_view_returned', 'right_view_returned', 'post_body_restore')]
        report = self.report(full_frame() + next_rows)
        self.assertIn('element_layout_changed', report['frame_transitions'][0]['issues'])
        self.assertIsNone(report['frame_transitions'][0]['restore_to_entry'])

    def test_incomplete_and_faulted_frames_are_retained_without_deltas(self):
        rows = full_frame()
        for events, reason in (([rows[0], rows[1], rows[3]], 'missing_stage'),
                ([rows[0], event('left_view_returned', status='unavailable'), *rows[2:]], 'unavailable_stage'),
                ([*rows[:3], event('body_restore_pending')], 'restore_pending'),
                ([*rows[:3], event('post_body_restore', body_restore_faulted=1)], 'restore_faulted')):
            with self.subTest(reason=reason):
                report = self.report(events)
                self.assertEqual(report['status'], 'inconclusive')
                frame, = report['frames']
                self.assertEqual(frame['state'], 'incomplete')
                self.assertIn(reason, frame['issues'])
                self.assertEqual(frame['comparisons'], [])

    def test_incomplete_runtime_and_historical_absence_are_inconclusive(self):
        report = self.report(full_frame(), ended=False)
        self.assertFalse(report['provenance']['runtime_complete'])
        self.assertEqual(report['frames'][0]['comparisons'], [])
        self.assertEqual(report['status'], 'inconclusive')
        report = self.report([])
        self.assertEqual(report['status'], 'inconclusive')
        self.assertEqual(report['frames'], [])

    def test_walk_receipt_correlates_only_with_same_owner_and_ordered_render_frame(self):
        report = self.report([walk_receipt(), *full_frame()])
        walk = report['physical_walk']
        receipt, = walk['receipts']
        self.assertEqual(receipt['state'], 'correlated')
        self.assertEqual(receipt['line'], 2)
        self.assertEqual(receipt['render_frame_sequence'], 90)
        self.assertEqual(receipt['weight'], 0.5)
        self.assertEqual(walk['summary']['correlated'], 1)
        self.assertFalse(report['headset_validated'])
        for rows, reason in (([walk_receipt(being_generation=8), *full_frame()], 'owner_changed'),
                             ([*full_frame()[:1], walk_receipt(), *full_frame()[1:]], 'receipt_order'),
                             ([walk_receipt(), *full_frame()[:2]], 'frame_incomplete'),
                             ([walk_receipt()], 'missing_render_frame'),
                             ([walk_receipt(), walk_receipt(), *full_frame()], 'duplicate_receipt')):
            with self.subTest(reason=reason):
                walk = self.report(rows)['physical_walk']
                self.assertEqual(walk['summary']['correlated'], 0)
                self.assertTrue(all(reason in row['issues'] for row in walk['receipts']))
        rejected, = self.report([walk_receipt('rejected'), *full_frame()])['physical_walk']['receipts']
        self.assertEqual(rejected['state'], 'rejected')
        self.assertIsNone(rejected['render_frame_sequence'])
        self.assertEqual(self.report(full_frame())['physical_walk']['summary']['correlated'], 0)

    def test_walk_receipt_rejects_malformed_and_out_of_interval_records(self):
        for row in (walk_receipt(weight='nan'), walk_receipt(weight='1.1'),
                    walk_receipt(phase='-0.1'), walk_receipt(local_only='false'),
                    walk_receipt()+';weight=0.5', walk_receipt()+';malformed',
                    walk_receipt().replace(' result=applied', ' result=unknown')):
            with self.subTest(row=row), self.assertRaises(ValueError):
                self.report([row, *full_frame()])
        with self.assertRaisesRegex(ValueError, 'interval'):
            self.report(full_frame(), preamble=[walk_receipt()])
        with self.assertRaisesRegex(ValueError, 'regressing'):
            self.report([walk_receipt(frame_sequence=91), *full_frame()])

    def test_walk_measurements_exclude_unmatched_and_rejected_receipts(self):
        rows = full_frame()
        rows[1] = event('left_view_returned', values=elements(turn=True))
        rows[2] = event('right_view_returned', values=elements(turn=True, toe_shift=3))
        next_rows = [event(stage, frame_sequence=91, pose_sequence=153)
                     for stage in ('pre_eye', 'left_view_returned', 'right_view_returned', 'post_body_restore')]
        walk = self.report([walk_receipt(phase='0.25'), *rows,
                            walk_receipt(frame_sequence=91, phase='1', weight='0.75'), *next_rows,
                            walk_receipt('rejected', frame_sequence=92, phase='0'),
                            walk_receipt(frame_sequence=93, phase='0.5')])['physical_walk']
        measurements = walk['measurements']
        self.assertEqual(measurements['sample_count'], 2)
        self.assertEqual(measurements['phase_quartile_counts'], [0, 1, 0, 1])
        self.assertEqual(measurements['weight_range'], [0.5, 0.75])
        eyes = measurements['between_eyes']
        self.assertAlmostEqual(eyes['position']['value_cm'], 3)
        self.assertEqual(eyes['position']['frame_sequence'], 90)
        self.assertEqual(eyes['position']['element'], 'right_toe')
        self.assertAlmostEqual(eyes['rotation']['value_deg'], 0)
        self.assertAlmostEqual(measurements['pre_eye_to_post_restore']['position']['value_cm'], 0)
        empty = self.report(full_frame())['physical_walk']['measurements']
        self.assertEqual(empty['sample_count'], 0)
        self.assertEqual(empty['phase_quartile_counts'], [0, 0, 0, 0])
        self.assertIsNone(empty['weight_range'])
        self.assertIsNone(empty['between_eyes'])
        self.assertIsNone(empty['pre_eye_to_post_restore'])

    def test_phase_trace_joins_same_pose_and_write_with_rounding(self):
        report = self.report([walk_receipt(), phase_observation(phase='0.2500002'), *full_frame()])
        trace = report['physical_walk']['phase_trace']
        row, = trace['observations']
        self.assertEqual(row['track'], 'Unarmed_WalkForward')
        self.assertEqual(row['forward_cm'], 2)
        self.assertEqual(row['render_frame_sequence'], 90)
        self.assertEqual(row['write_receipt_line'], 2)
        self.assertEqual(trace['correlated_track_counts'], {'Unarmed_WalkForward': 1})
        self.assertFalse(report['headset_validated'])

    def test_phase_trace_retains_unmatched_or_conflicting_samples(self):
        cases = [([phase_observation(read_only=1), *full_frame()], 'missing_write_receipt'),
                 ([walk_receipt(), phase_observation(read_only=1), *full_frame()], 'write_ineligible'),
                 ([walk_receipt(), phase_observation(eligible=0), *full_frame()], 'write_ineligible'),
                 ([walk_receipt('rejected'), phase_observation(), *full_frame()], 'write_unqualified'),
                 ([walk_receipt(), walk_receipt(), phase_observation(), *full_frame()], 'write_unqualified'),
                 ([walk_receipt(), *full_frame()[:1], phase_observation(), *full_frame()[1:]], 'phase_order'),
                 ([walk_receipt(), phase_observation(pose_sequence=153), *full_frame()], 'pose_changed'),
                 ([walk_receipt(), phase_observation(being_generation=8), *full_frame()], 'owner_changed'),
                 ([walk_receipt(), phase_observation(phase='0.5'), *full_frame()], 'phase_mismatch'),
                 ([walk_receipt(), phase_observation(), phase_observation(), *full_frame()], 'duplicate_phase'),
                 ([phase_observation(), walk_receipt(), *full_frame()], 'write_order'),
                 ([walk_receipt(), phase_observation(), *full_frame()[:2]], 'frame_incomplete'),
                 ([phase_observation()], 'missing_render_frame')]
        for rows, reason in cases:
            with self.subTest(reason=reason):
                trace = self.report(rows)['physical_walk']['phase_trace']
                self.assertEqual(trace['correlated_track_counts'], {})
                self.assertTrue(all(reason in row['issues'] for row in trace['observations']))
                self.assertTrue(all(row['write_receipt_line'] is None for row in trace['observations']))

    def test_phase_trace_rejects_malformed_or_out_of_interval_samples(self):
        for row in (phase_observation(track='unknown'), phase_observation(speed_mps='nan'),
                    phase_observation(eligible=2), phase_observation(distance_cm=-1),
                    phase_observation()+';phase=0.5', phase_observation()+';malformed'):
            with self.subTest(row=row), self.assertRaises(ValueError):
                self.report([row, *full_frame()])
        with self.assertRaisesRegex(ValueError, 'interval'):
            self.report(full_frame(), preamble=[phase_observation()])
        self.assertEqual(self.report(full_frame())['physical_walk']['phase_trace']['observations'], [])

    def test_unrelated_reload_diagnostics_do_not_invalidate_a_lower_body_frame(self):
        unrelated = 'camera_probe_event: event=reload_trace result=ok detail=phase=first;phase=second'
        report = self.report([unrelated, *full_frame()])
        self.assertEqual(report['summary']['compared'], 1)

    def test_reads_the_outer_event_when_its_detail_quotes_a_lower_body_record(self):
        quoted = ('camera_probe_event: event=reload_trace result=ok detail=phase=first;detail=quoted '
                  + event('pre_eye'))
        report = self.report([quoted, *full_frame()])
        self.assertEqual(report['summary']['compared'], 1)
        manifest = json.loads((self.root/'evidence-manifest.json').read_text(encoding='utf-8'))
        legacy, = read_events(self.root/'runtime/cojvr.log', manifest)
        self.assertEqual((legacy['event'], legacy['fields']), ('reload_trace', {'phase': 'first'}))

    def test_malformed_rows_are_rejected(self):
        valid = event('pre_eye')
        for row in (event('pre_eye', values=elements(alias=True)),
                    event('pre_eye', values=elements().replace(',1,0,0,0,1', ',1,0,0,1,0', 1)),
                    event('pre_eye', values=elements().replace(',0.0,', ',nan,', 1)),
                    event('pre_eye', status='unavailable', values=elements()),
                    event('pre_eye', read_only='false'), valid+';being_generation=7',
                    valid.replace(' result=observed detail=', ' detail='),
                    valid.replace(' result=', ';result=')):
            with self.subTest(row=row), self.assertRaises(ValueError):
                self.report([row, *full_frame()])

    def test_refuses_out_of_interval_observations_regressing_frames_and_modified_inventory(self):
        with self.assertRaisesRegex(ValueError, 'interval'):
            self.report(full_frame(), preamble=[event('pre_eye')])
        with self.assertRaisesRegex(ValueError, 'interval'):
            self.report(['unrelated log prefix '+event('pre_eye')], preamble=[event('pre_eye')])
        with self.assertRaisesRegex(ValueError, 'regressing'):
            self.report([event('pre_eye'), event('pre_eye', frame_sequence=89)])
        self.write_evidence(full_frame())
        (self.root / 'runtime/cojvr.log').write_text(START+'\n'+END+'\n', encoding='utf-8')
        with self.assertRaisesRegex(ValueError, 'hash/size'):
            analysis.analyze_evidence(self.root)

    def test_run_end_marker_must_be_a_standalone_record(self):
        for marker in ('unrelated log prefix '+END, END+' irrelevant_suffix'):
            with self.subTest(marker=marker), self.assertRaisesRegex(ValueError, 'end marker'):
                self.report(full_frame(), end_marker=marker)

    def test_cli_writes_only_a_new_report_outside_evidence(self):
        self.write_evidence(full_frame())
        output = self.root.parent / 'result.json'
        command = [sys.executable, '-B', str(TOOLS/'analyze_coj_lower_body_render.py'), str(self.root), '--output']
        first = subprocess.run([*command, str(output)], capture_output=True)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(json.loads(output.read_text(encoding='utf-8'))['status'], 'observed')
        for path in (output, self.root/'result.json'):
            self.assertEqual(subprocess.run([*command, str(path)], capture_output=True).returncode, 2)

    def test_cli_uses_the_checked_destination_when_the_original_alias_changes(self):
        self.write_evidence(full_frame())
        alias = self.root/'redirected.json'
        destination = self.root.parent/'checked.json'
        resolve = Path.resolve

        def resolve_before_write(path, *args, **kwargs):
            return destination if path == alias else resolve(path, *args, **kwargs)

        with patch.object(sys, 'argv', ['analyze', str(self.root), '--output', str(alias)]), \
                patch.object(Path, 'resolve', resolve_before_write), patch('builtins.print'):
            self.assertEqual(analysis.main(), 0)
        self.assertTrue(destination.is_file())
        self.assertFalse(alias.exists())


if __name__ == '__main__':
    unittest.main()
