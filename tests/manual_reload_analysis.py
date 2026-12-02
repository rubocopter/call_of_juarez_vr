"""Offline evidence analysis: synthetic logs do not accept physical VR gates."""
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOL = Path(__file__).resolve().parents[1] / 'tools/analyze_coj_manual_reload.py'
if TOOL.exists():
    spec = importlib.util.spec_from_file_location('reload_analysis', TOOL)
    analysis = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(analysis)
else:
    analysis = None

RUN = 'synthetic-run'
BUILD = 'a' * 64


def event(name, result='observed', **fields):
    return f'camera_probe_event: event={name} result={result} detail=' + ';'.join(
        f'{key}={value}' for key, value in fields.items())


def trace(frame, status=2, **extra):
    fields = dict(frame_sequence=frame, observation_valid=1, context_allowed=1,
                  player_generation=7, native_context=5, weapon_id=42, armed_hand=0,
                  wait_probe_observed=1, wait_probe_status_after=status,
                  manual_session_enabled=1, ammo_readback_before=2, ammo_readback_after=2,
                  pistol_reserve_before=10, pistol_reserve_after=10, same_owner_delta=1)
    fields.update(extra)
    return event('reload_trace', **fields)


class GestureEvidenceTests(unittest.TestCase):
    def test_same_frame_gesture_native_and_feedback_keep_separate_receipts(self):
        inputs = [
            dict(event='schofield_motion', result='sampled',
                 fields=dict(frame_sequence='81', armed_hand='1', state='rebound')),
            dict(event='schofield_motion', result='classified',
                 fields=dict(frame_sequence='90', armed_hand='1', intent='schofield_downward_eject')),
            dict(event='schofield_unload', result='declined',
                 fields=dict(frame_sequence='90', armed_hand='1', reason='reserve_full')),
            dict(event='openvr_reload_haptic', result='submitted',
                 fields=dict(frame_sequence='90', hand='left', event='unload_refused')),
            dict(event='schofield_refusal_notice', result='queued',
                 fields=dict(frame_sequence='90', armed_hand='1')),
            dict(event='schofield_motion', result='sampled',
                 fields=dict(frame_sequence='100', armed_hand='0', state='sample_gap', interval_ms='1264')),
            dict(event='winchester_receiver_contact', result='release_admitted',
                 fields=dict(frame_sequence='150', weapon_class='WeaponRifleWinchester')),
            dict(event='manual_reload_insertion', result='accepted',
                 fields=dict(frame_sequence='150', ammo_before='10', ammo_after='11')),
        ]
        observations = analysis.reload_gesture_observations(inputs)
        self.assertEqual([r['frame_sequence'] for r in observations], [81, 90, 100, 150])
        self.assertEqual(observations[0]['samples'][0]['fields']['state'], 'rebound')
        self.assertEqual(observations[1]['native'][0]['fields']['reason'], 'reserve_full')
        self.assertEqual([r['result'] for r in observations[1]['feedback']], ['submitted', 'queued'])
        self.assertEqual(observations[2]['native'], [])
        self.assertEqual(observations[3]['native'][0]['fields']['ammo_after'], '11')

    def test_schofield_readback_checks_conservation_and_same_wait_owner(self):
        complete = dict(frame_sequence='90', weapon_id='42', armed_hand='1',
                        native_call_completed='1', same_wait_owner='1')
        accepted = dict(complete, reason='returned_to_reserve', loaded_before='4',
                        loaded_after='0', reserve_before='54', reserve_after='58')
        declined = dict(complete, reason='reserve_full', loaded_before='6',
                        loaded_after='6', reserve_before='97', reserve_after='97')
        spent = dict(complete, reason='spent_cases_ejected', loaded_before='0',
                     loaded_after='0', reserve_before='97', reserve_after='97',
                     spent_before='6', spent_after='0', support_loaded_before='3', support_loaded_after='3')
        cases = [
            ('accepted', accepted, 'return_readback_reported'),
            ('declined', declined, 'refusal_readback_reported'),
            ('declined', dict(declined, reason='native_guard'), 'refusal_readback_reported'),
            ('accepted', dict(accepted, reserve_after='57'), 'invalid_unload_readback'),
            ('accepted', dict(accepted, same_wait_owner='0'), 'invalid_unload_readback'),
            ('accepted', spent, 'cases_ejected_readback_reported'),
            ('accepted', dict(spent, support_loaded_after='4'), 'invalid_unload_readback'),
            ('accepted', dict(spent, reserve_after='98'), 'invalid_unload_readback'),
            ('declined', dict(declined, loaded_after='5'), 'invalid_unload_readback'),
            ('declined', dict(declined, loaded_before='-1'), 'invalid_unload_readback'),
            ('uncertain', dict(complete, reason='native_fault'), 'uncertain'),
            ('accepted', dict(frame_sequence='90'), 'inconclusive'),
        ]
        for result, fields, status in cases:
            with self.subTest(result=result, fields=fields):
                entry = dict(event='schofield_unload', result=result, fields=fields)
                observations = analysis.reload_gesture_observations([entry])
                self.assertEqual(observations[0]['native'][0]['readback_assessment'], status)


def insertion(frame=3, result='accepted', **extra):
    fields = dict(frame_sequence=frame, weapon_id=42, ammo_before=2, ammo_after=3,
                  reserve_before=10, reserve_after=9, after_valid=1,
                  native_call_completed=1, retry='false', transfer_owner='PawnArmed.WeaponReload')
    fields.update(extra)
    return event('manual_reload_insertion', result, **fields)


def indexed_insertion_fields(class_name, index, **changes):
    capacities, pools, kinds, reserves_after = {
        'WeaponRifleRemington': ('1,1', '2,2', ('shotgun', 'shotgun'),
                                ('12,20,29', '12,20,29')),
        'WeaponRifleRemingtonSawOff': ('1,1', '2,2', ('shotgun', 'shotgun'),
                                      ('12,20,29', '12,20,29')),
        'WeaponPistolDerringer': ('1,1', '0,0', ('pistol', 'pistol'),
                                 ('11,20,30', '11,20,30')),
        'WeaponPistolLemant': ('1,8', '1,0', ('rifle', 'pistol'),
                              ('12,19,30', '11,20,30')),
    }[class_name]
    kind = kinds[index]
    reserve_before, reserve_after = {'pistol': (12, 11), 'rifle': (20, 19),
                                     'shotgun': (30, 29)}[kind]
    fields = dict(reload_mode='indexed', weapon_class=class_name, selected_index=index,
                  loaded_before='0,0', loaded_after=('1,0', '0,1')[index],
                  capacities=capacities, reserve_indices=pools,
                  reserves_before='12,20,30', reserves_after=reserves_after[index],
                  reserve_kind=kind, ammo_before=0, ammo_after=1,
                  reserve_before=reserve_before, reserve_after=reserve_after,
                  native_body_cycle=1, probe_status_after=1, feedback_qualified=1)
    fields.update(changes)
    return fields


INDEXED_CLASSES = ('WeaponRifleRemington', 'WeaponRifleRemingtonSawOff',
                   'WeaponPistolDerringer', 'WeaponPistolLemant')


def winchester_sample(index=1, **changes):
    timestamp = 100000 + (index-1)*50000
    fields = dict(schema=1, frame_sequence=index+10, player_generation=7,
                  native_context=5, player_id=0x80000011, weapon_id=0x80000042,
                  weapon_class='WeaponRifleWinchester', sample_us=timestamp,
                  sample_gap_us=0 if index == 1 else 50000, sample_index=index,
                  states_right='1,1,1,1', states_left='0,0,0,0',
                  weapons_right='1,1,1', weapons_left='0,0,0',
                  two_handed_right='1,1,1', two_handed_left='0,0,0',
                  anim_right=31, anim_left=0, anim_time_right=0.2,
                  anim_time_left=0, anim_duration_right=1.5, anim_duration_left=0,
                  native_reloading=0, carrying=0, dead=0, ammo_readback=3,
                  rifle_reserve=14, ammo_readback_delta=0, reserve_delta=0,
                  pose_valid=0, source='native_read_only', units='cm',
                  manual_admission='false', phase='unclassified')
    fields.update(changes)
    return event('winchester_native_reload', **fields)


def winchester_end(index=1, reason='expired', **changes):
    fields = dict(schema=1, frame_sequence=index+10, player_generation=7,
                  native_context=5, weapon_id=0x80000042,
                  sample_us=100000+(index-1)*50000,
                  last_sample_us=100000+(index-1)*50000,
                  sample_index=index, reason=reason, manual_admission='false')
    fields.update(changes)
    return event('winchester_native_reload', 'window_end', **fields)


def indexed_sample(**changes):
    fields = dict(schema=1, frame_sequence=11, player_generation=7,
                  native_context=5, weapon_class='WeaponRifleRemington',
                  player_id=0x80000011, weapon_id=0x80000042, armed_hand=0,
                  loaded='0,1', reserve_pistol=0, reserve_rifle=0,
                  reserve_shotgun=14, sample_ms=100000, synchronous_scope=0,
                  transfer_proven='false', manual_admission='false')
    fields.update(changes)
    return event('indexed_native_reload', **fields)


def winchester_loading_sample(result='observed', **changes):
    fields = dict(schema=1, frame_sequence=11, player_generation=7,
                  native_context=5, weapon_id=0x80000042,
                  weapon_class='WeaponRifleWinchester', armed_hand=0,
                  source='pre_native', units='cm', native_status=2,
                  native_states_right='21,21,21,21', native_states_left='0,0,0,0',
                  animation_id_right=31, animation_id_left=-1,
                  native_time_right=3.2, native_time_left=0,
                  start_time_right=2.8, start_time_left=0,
                  play_time_right=0.4, play_time_left=0,
                  duration_right=0.35, duration_left=0,
                  loaded=3, reserve=14, native_phase_stable=1,
                  owner_qualified=1, native_restored=1, pair_verified=1,
                  socket_admission='false', gate_clearance='unverified',
                  interaction_enabled='false', tip_valid=0, tip_source='unavailable')
    for part in ('root', 'body', 'loader', 'holder', 'barrel'):
        fields.update({part: '(10,20,30)', part+'_up': '(0,1,0)',
                       part+'_forward': '(0,0,1)'})
    for index, point in enumerate(('(0,0,0)', '(1,0,0)', '(2,1,0)', '(2,2,0)',
                                   '(1,3,0)', '(0,3,0)', '(-1,2,0)', '(-1,1,0)')):
        fields['lip'+str(index)] = point
    fields.update(changes)
    return event('winchester_loading_geometry', result, **fields)


def winchester_loading_tip(**changes):
    fields = dict(source='post_overlay', tip_valid=1,
                  tip_source='displayed_textured_mesh', tip='(10,20,31)',
                  tip_up='(0,1,0)', tip_forward='(0,0,1)',
                  tip_body_local='(0,0,1)', tip_axis_body_local='(0,0,1)',
                  tip_plane_cm=-0.25, tip_edge_cm=0.5, tip_projected_inside=1)
    fields.update(changes)
    return winchester_loading_sample(**fields)


def mouth_preview(shotgun=False, **changes):
    fields = dict(frame_sequence=11, pose_sequence=90, player_generation=7,
                  native_context=5, input_generation=13, weapon_id=0x80000042,
                  weapon_class='WeaponRifleRemingtonSawOff' if shotgun else 'WeaponRifleWinchester',
                  armed_hand=1 if shotgun else 0, selected_index=1 if shotgun else 0,
                  release=0, grip_release_admitted=0, tip_valid=1,
                  clearance_proven='false', socket_admission='false',
                  tip_cm='(13,24,31)', tip_axis='(1,0,0)')
    points = ('(1,0,0)', '(-1,0,0)') if shotgun else (
        '(1,0,0)', '(1,0,0)', '(2,1,0)', '(2,2,0)',
        '(1,3,0)', '(0,3,0)', '(-1,2,0)', '(-1,1,0)')
    fields.update({f'point{i}_cm': point for i, point in enumerate(points)})
    fields.update(changes)
    return event('manual_reload_mouth_preview', 'predicted', **fields)


def remington_loading_sample(**changes):
    fields = dict(pair.split('=', 1) for pair in winchester_loading_sample().split(' detail=', 1)[1].split(';'))
    for key in ('loaded', 'loader', 'loader_up', 'loader_forward', *(f'lip{i}' for i in range(8))):
        del fields[key]
    fields.update(weapon_class='WeaponRifleRemingtonSawOff', armed_hand=1,
                  source='post_overlay', selected_index=1, loaded0=0, loaded1=0,
                  mouth_order='barrel_plus_x_minus_x', ammo_slot_mapping='unverified')
    for part, point in (('lock', '(0,0,0)'), ('mouth_plus_x', '(1,0,0)'), ('mouth_minus_x', '(-1,0,2)')):
        fields.update({part: point, part+'_up': '(0,1,0)', part+'_forward': '(0,0,1)'})
    fields.update(changes)
    return event('remington_loading_geometry', **fields)


def depth_sample(frame=2, eye='left', **extra):
    matrix = ','.join('1' if index in (0, 5, 10, 15) else '0' for index in range(16))
    fields = dict(frame_sequence=frame, eye=eye, generation=3, device='0x1234',
                  target='0x1000', depth='0x2000', target_valid=1, depth_valid=1,
                  state_valid=1, layout_matches=1, transforms_valid=1,
                  target_width=100, target_height=80, depth_width=100, depth_height=80,
                  target_msaa=0, depth_msaa=0, target_quality=0, depth_quality=0,
                  viewport='0,0,100,80', min_z=0, max_z=1,
                  z_enable=1, z_write=1, z_func=4,
                  view=matrix, projection=matrix,
                  phase='full_eye_complete', read_only='true',
                  depth_content='unverified', occlusion_admission='false')
    fields.update(extra)
    return 'manual_reload_depth: ' + ';'.join(f'{key}={value}' for key, value in fields.items())


def finger_reference(frame=2, result='observed', **extra):
    fields = dict(frame_sequence=frame, hand=1, weapon_id=42, armed_hand=0,
                  native_context=5, player_generation=7, owner_snapshot_valid=1,
                  units='cm', basis='each_hand_local', sampling='pre_restore_verified',
                  mutation='false', finger_pad_contact='false', skin_pad_gap_cm=1.14,
                  case_span_cm=1.200042)
    for digit in ('thumb', 'index'):
        for phase in ('native', 'displayed'):
            prefix = f'{digit}_{phase}'
            fields[prefix+'_position'] = '(0,0,0)' if digit == 'thumb' else (
                '(0,3,0)' if phase == 'native' else '(0,1,0)')
            fields[prefix+'_up'] = '(0,1,0)'
            fields[prefix+'_forward'] = '(0,0,1)'
    fields.update(extra)
    return event('manual_reload_finger_reference', result, **fields)


class ReloadAnalysisTests(unittest.TestCase):
    def test_mouth_preview_compares_same_frame_rim_and_displayed_nose(self):
        report = self.evidence([mouth_preview(), winchester_loading_sample(), winchester_loading_tip()])
        row, = report['loading_mouth_comparisons']
        self.assertEqual(row['status'], 'compared')
        self.assertEqual(row['mouth_point_distances_cm'], [1.0] + [0.0]*7)
        self.assertEqual(row['tip_distance_cm'], 5.0)
        self.assertEqual(row['tip_axis_angle_degrees'], 90.0)
        self.assertEqual(row['render_line'], report['winchester_loading_observations'][1]['line'])
        self.assertFalse(row['socket_admitted'])
        self.assertFalse(row['headset_validated'])

    def test_missed_release_compares_shotgun_mouths_in_spatial_order_without_a_tip(self):
        report = self.evidence([mouth_preview(shotgun=True, release=1), remington_loading_sample()])
        row, = report['loading_mouth_comparisons']
        self.assertEqual(row['status'], 'compared')
        self.assertEqual(row['mouth_point_distances_cm'], [0.0, 2.0])
        self.assertTrue(row['release'])
        self.assertIsNone(row['tip_distance_cm'])
        self.assertFalse(row['ammo_slot_mapping_proven'])

    def test_receiver_trace_identifies_release_policy_without_claiming_socket_admission(self):
        for policy in ({}, {'release_policy': 'winchester_receiver'}):
            with self.subTest(policy=policy):
                report = self.evidence([mouth_preview(release=1, **policy), winchester_loading_sample(source='post_overlay')])
                row, = report['loading_mouth_comparisons']
                self.assertEqual(row['status'], 'compared')
                self.assertEqual(row['release_policy'], policy.get('release_policy', 'legacy_grip_zone'))
                self.assertFalse(row['socket_admitted'])
        report = self.evidence([mouth_preview(release=1, grip_release_admitted=1,
                                              release_policy='winchester_receiver'),
                                winchester_loading_sample(source='post_overlay')])
        row, = report['loading_mouth_comparisons']
        self.assertEqual(row['status'], 'pre_transfer')
        self.assertIsNone(row['render_line'])
        self.assertFalse(row['socket_admitted'])

    def test_sawed_off_breech_release_policy(self):
        report = self.evidence([mouth_preview(shotgun=True, release=1, grip_release_admitted=1,
                                              release_policy='sawed_off_breech')])
        row, = report['loading_mouth_comparisons']
        self.assertEqual(row['status'], 'pre_transfer')
        self.assertFalse(row['socket_admitted'])

    def test_wrong_class_cannot_claim_receiver_release_policy(self):
        report = self.evidence([mouth_preview(shotgun=True, release_policy='winchester_receiver'),
                                remington_loading_sample()])
        row, = report['loading_mouth_comparisons']
        self.assertEqual(row['status'], 'rejected')
        self.assertIn('invalid_release_policy', row['issues'])

    def test_mouth_preview_does_not_pair_across_transfer_wait_slot_or_owner(self):
        cases = (
            ([mouth_preview(release=1, grip_release_admitted=1), winchester_loading_tip()], 'pre_transfer'),
            ([mouth_preview(), winchester_loading_tip(native_status=1)], 'incomparable'),
            ([mouth_preview(shotgun=True), remington_loading_sample(selected_index=0)], 'incomparable'),
            ([mouth_preview(), winchester_loading_tip(native_context=7)], 'incomparable'),
            ([mouth_preview(), winchester_loading_tip(frame_sequence=12)], 'unmatched'),
            ([mouth_preview(), winchester_loading_sample()], 'unmatched'),
            ([winchester_loading_tip(), mouth_preview()], 'incomparable'),
            ([mouth_preview(), winchester_loading_tip(), winchester_loading_tip()], 'rejected'),
            ([mouth_preview(), mouth_preview(), winchester_loading_tip()], 'rejected'),
        )
        for lines, expected in cases:
            with self.subTest(lines=lines):
                report = self.evidence(lines)
                for row in report['loading_mouth_comparisons']:
                    self.assertEqual(row['status'], expected)
                    self.assertIsNone(row['mouth_point_distances_cm'])

    def test_mouth_preview_rejects_invalid_or_admission_claiming_geometry(self):
        for preview in (mouth_preview(tip_axis='(2,0,0)'), mouth_preview(socket_admission='true'),
                        mouth_preview(point1_cm='(0,0,nan)'), mouth_preview() + ';point0_cm=(2,0,0)',
                        mouth_preview(release=0, grip_release_admitted=1)):
            with self.subTest(preview=preview):
                report = self.evidence([preview, winchester_loading_tip()])
                row, = report['loading_mouth_comparisons']
                self.assertEqual(row['status'], 'rejected')
                self.assertIsNone(row['tip_distance_cm'])
                self.assertTrue(report['issues'])

    def test_incomplete_loading_envelopes_are_retained_as_rejected_observations(self):
        for name, key in (('manual_reload_mouth_preview','loading_mouth_comparisons'),
                          ('remington_loading_geometry','remington_loading_observations'),
                          ('winchester_loading_geometry','winchester_loading_observations')):
            with self.subTest(name=name):
                line=f'camera_probe_event: event={name} result=broken'
                report=self.evidence([line])
                row,=report[key]
                self.assertEqual(row['status'],'rejected')
                self.assertIn('malformed_event_envelope',row['issues'])

    def test_winchester_loading_observations_preserve_both_classes_and_rotated_frames(self):
        rotated = dict(root='(5,-2,7)', root_up='(0,0,1)', root_forward='(1,0,0)',
                       body_up='(0,0,1)', body_forward='(1,0,0)')
        lines = [winchester_loading_sample(**rotated),
                 winchester_loading_tip(weapon_class='WeaponRifleWinchesterScope')]
        report = self.evidence(lines)
        self.assertEqual([e['event'] for e in report['timeline']],
                         ['winchester_loading_geometry']*2)
        rows = report.get('winchester_loading_observations', [])
        self.assertEqual(len(rows), 2, 'loading geometry was silently discarded')
        self.assertEqual([r['status'] for r in rows], ['observed', 'observed'])
        self.assertEqual(report['summary']['winchester_loading_samples'], 2)
        self.assertEqual(report['summary']['winchester_loading_rejected_samples'], 0)
        self.assertEqual(rows[0]['weapon_id'], 0x80000042)
        self.assertEqual(rows[0]['frames']['root']['position'], [5.0, -2.0, 7.0])
        self.assertEqual(rows[0]['frames']['root']['forward'], [1.0, 0.0, 0.0])
        self.assertEqual(len(rows[0]['lip']), 8)
        self.assertIsNone(rows[0]['tip'])
        self.assertEqual(rows[1]['tip']['body_local'], [0.0, 0.0, 1.0])
        self.assertEqual(rows[1]['tip']['plane_cm'], -0.25)
        self.assertIs(rows[1]['tip']['projected_inside'], True)
        for row in rows:
            self.assertEqual(row['object_epoch'], 0)
            self.assertEqual(row['synchronous_scope'], 0)
            for claim in ('same_object_proven', 'transfer_proven', 'native_phase_proven',
                          'socket_admitted', 'interaction_enabled', 'headset_validated'):
                self.assertIs(row[claim], False)
            self.assertEqual(row['gate_clearance'], 'unverified')
        self.assertFalse(report['headset_validated'])
        self.assertEqual(report['summary']['accepted_insertions'], 0)

    def test_winchester_loading_legacy_runs_keep_empty_observation_list(self):
        report = self.evidence([trace(2)])
        self.assertEqual(report.get('winchester_loading_observations'), [])
        self.assertEqual(report['summary']['winchester_loading_samples'], 0)
        self.assertEqual(report['summary']['winchester_loading_rejected_samples'], 0)

    def assert_loading_rejected(self, line, **options):
        report = self.evidence([line], **options)
        rows = report.get('winchester_loading_observations', [])
        self.assertEqual(len(rows), 1, 'malformed loading geometry was silently discarded')
        row = rows[0]
        self.assertEqual(row['status'], 'rejected')
        self.assertTrue(row['issues'])
        self.assertEqual(row['raw_detail'], line.split(' detail=', 1)[1])
        self.assertEqual(report['summary']['winchester_loading_samples'], 0)
        self.assertEqual(report['summary']['winchester_loading_rejected_samples'], 1)
        self.assertEqual(report['summary']['issue_count'], 1)
        self.assertEqual(report['issues'][0]['kind'], 'invalid_winchester_loading_geometry')
        self.assertFalse(report['headset_validated'])

    def test_winchester_loading_rejects_missing_duplicate_and_partial_metadata(self):
        sample = winchester_loading_sample()
        fields = dict(pair.split('=', 1) for pair in sample.split(' detail=')[1].split(';'))
        malformed = [sample+';schema=1', sample+';broken', sample+';detail=opaque']
        for key, value in fields.items():
            malformed.append(sample.replace(f'{key}={value}', f'{key}='))
            malformed.append(event('winchester_loading_geometry',
                                   **{k: v for k, v in fields.items() if k != key}))
        for line in malformed:
            with self.subTest(line=line):
                self.assert_loading_rejected(line)

    def test_winchester_loading_rejects_nonfinite_and_nonrigid_geometry_and_bad_numbers(self):
        changes = []
        for key in ('frame_sequence', 'player_generation', 'native_context'):
            changes.extend({key: v} for v in (0, -1, 2**64, '+1', '1.0', 'nan', '１'))
        changes.extend(dict(weapon_id=v) for v in (0, -1, 0xffffffff, 2**32,
                                                   '0x80000042', '-2147483648', '9'*5000))
        changes.extend(dict(native_context=v) for v in (2, 6))
        changes.extend(dict(armed_hand=v) for v in (1, -1, 2))
        changes.extend(dict(native_status=v) for v in (0, 4, -1))
        changes.extend(dict(loaded=v) for v in (-1, 13, '1.5'))
        changes.extend(dict(reserve=v) for v in (-1, 2**31, 'nan'))
        for key in ('native_time_right', 'native_time_left', 'start_time_right', 'start_time_left',
                    'play_time_right', 'play_time_left', 'duration_right', 'duration_left'):
            changes.extend({key: v} for v in ('nan', 'inf', '-inf', '1e999', 'oops'))
        changes.extend([
            dict(native_states_right='21,21,21'), dict(native_states_left='0,0,0,nan'),
            dict(animation_id_right='1.5'), dict(animation_id_left=-2**31-1),
            dict(root='(1e999,0,0)'), dict(lip7='(nan,0,0)'), dict(lip0='(0,0)'),
            dict(root_up='(0,2,0)'), dict(body_up='(0,2,0)'), dict(loader_forward='(0,0,0)'),
            dict(holder_up='(0,0,1)'), dict(barrel_forward='(0,0,1.1)')])
        for change in changes:
            with self.subTest(change=change):
                self.assert_loading_rejected(winchester_loading_sample(**change))

    def test_remington_firing_reference_measures_only_the_queued_shell_in_wait(self):
        tip = dict(tip_valid=1, tip_source='queued_shotgun_mesh', tip='(1,2,3)',
                   tip_up='(0,1,0)', tip_forward='(0,0,-1)', native_status=2)
        for index, mouth, offset in ((0, 'plus_x', (0, 2, 3)), (1, 'minus_x', (2, 2, 1))):
            with self.subTest(index=index):
                line = remington_loading_sample(selected_index=index, **tip)
                report = self.evidence([line])
                row, = report['remington_loading_observations']
                reference = row['firing_slot_reference']
                self.assertEqual(reference['mouth'], mouth)
                self.assertEqual(tuple(reference['tip_offset_cm']), offset)
                self.assertEqual(reference['tip_axis_cosine'], -1)
                self.assertFalse(row['ammo_slot_mapping_proven'])
                self.assertFalse(row['socket_admitted'])
        for line in (remington_loading_sample(native_status=2),
                     remington_loading_sample(**dict(tip, tip_source='displayed_textured_mesh'))):
            report = self.evidence([line])
            row, = report['remington_loading_observations']
            self.assertEqual(row['status'], 'observed')
            self.assertNotIn('firing_slot_reference', row)
        report = self.evidence([remington_loading_sample(**dict(tip, native_status=1))])
        row, = report['remington_loading_observations']
        self.assertEqual(row['status'], 'rejected')

    def test_winchester_loading_rejects_stale_schema_and_promotion_claims(self):
        changes = [dict(schema=0), dict(schema=2), dict(source='natural'), dict(units='m'),
                   dict(weapon_class='WeaponHenry1863'), dict(weapon_class='DerivedWinchester'),
                   dict(tip_valid=2)]
        for field in ('native_phase_stable', 'owner_qualified', 'native_restored', 'pair_verified'):
            changes.extend({field: value} for value in (0, 'true', 'false'))
        for field in ('socket_admission', 'interaction_enabled'):
            changes.extend({field: value} for value in ('true', 'False', '0'))
        changes.extend(dict(gate_clearance=v) for v in ('verified', 'clear', 'false'))
        changes.extend({field: value} for field, value in
                       (('object_epoch', 1), ('same_object_proven', 'true'),
                        ('headset_validated', 'true'), ('native_phase_proven', 'true'),
                        ('transfer_proven', 'false'), ('manual_admission', 'true')))
        for change in changes:
            with self.subTest(change=change):
                self.assert_loading_rejected(winchester_loading_sample(**change))

    def test_winchester_loading_tip_requires_displayed_complete_current_metadata(self):
        tip = winchester_loading_tip()
        fields = dict(pair.split('=', 1) for pair in tip.split(' detail=')[1].split(';'))
        tip_fields = ('tip', 'tip_up', 'tip_forward', 'tip_body_local', 'tip_axis_body_local',
                      'tip_plane_cm', 'tip_edge_cm', 'tip_projected_inside')
        malformed = [winchester_loading_tip(source='pre_native'),
                     winchester_loading_tip(tip_source='unavailable'),
                     winchester_loading_tip(tip_valid=0),
                     winchester_loading_sample(tip_source='displayed_textured_mesh'),
                     winchester_loading_sample(tip='(0,0,0)'),
                     winchester_loading_tip(tip_up='(0,0,1)'),
                     winchester_loading_tip(tip_axis_body_local='(0,0,2)'),
                     winchester_loading_tip(tip_plane_cm='nan'),
                     winchester_loading_tip(tip_edge_cm='inf'),
                     winchester_loading_tip(tip_edge_cm=-0.01),
                     winchester_loading_tip(tip_body_local='(0,nan,0)'),
                     winchester_loading_tip(tip_projected_inside='true')]
        for key in tip_fields:
            malformed.append(event('winchester_loading_geometry',
                                   **{k: v for k, v in fields.items() if k != key}))
        for line in malformed:
            with self.subTest(line=line):
                self.assert_loading_rejected(line)

    def test_winchester_loading_nonobserved_and_malformed_results_are_retained(self):
        for result in ('accepted', 'unavailable', 'rejected', 'invalid-status', '', '?', 'observed accepted'):
            with self.subTest(result=result):
                self.assert_loading_rejected(winchester_loading_sample(result=result))
        self.assert_loading_rejected(winchester_loading_sample(), ended=False)

    def test_winchester_loading_zero_edge_distance_and_signed_plane_are_valid(self):
        report = self.evidence([winchester_loading_tip(tip_edge_cm=0, tip_plane_cm=-0.25)])
        row = report['winchester_loading_observations'][0]
        self.assertEqual(row['status'], 'observed')
        self.assertEqual(row['tip']['edge_cm'], 0.0)
        self.assertEqual(row['tip']['plane_cm'], -0.25)

    def test_winchester_loading_sparse_clocks_do_not_infer_phase_or_object_identity(self):
        report = self.evidence([winchester_loading_sample(),
                               winchester_loading_sample(native_time_right=0.1, loaded=4,
                                                         reserve=13, frame_sequence=12)])
        rows = report.get('winchester_loading_observations', [])
        self.assertEqual(len(rows), 2)
        self.assertTrue(all(row['status'] == 'observed' for row in rows))
        self.assertTrue(all(row['native_phase_proven'] is False for row in rows))
        self.assertTrue(all(row['same_object_proven'] is False for row in rows))
        self.assertEqual(report['summary']['unit_readbacks'], 0)

    def test_indexed_previously_unregistered_event_reaches_analyzed_timeline(self):
        report = self.evidence([indexed_sample()])
        self.assertEqual([e['event'] for e in report['timeline']], ['indexed_native_reload'])
        self.assertEqual(report['summary']['indexed_reload_samples'], 1)
        self.assertEqual(report['summary']['indexed_reload_rejected_samples'], 0)
        self.assertTrue(report['provenance']['verified'])
        self.assertTrue(report['provenance']['runtime_complete'])

    def test_indexed_exact_profiles_high_bit_ids_and_typed_pools(self):
        profiles = [
            ('WeaponRifleRemington', [1, 1], ['shotgun', 'shotgun'], dict(shotgun=14)),
            ('WeaponRifleRemingtonSawOff', [1, 1], ['shotgun', 'shotgun'], dict(shotgun=14)),
            ('WeaponPistolDerringer', [1, 1], ['pistol', 'pistol'], dict(pistol=14)),
            ('WeaponPistolLemant', [1, 8], ['rifle', 'pistol'], dict(pistol=14, rifle=9)),
        ]
        for cls, capacities, pools, reserves in profiles:
            with self.subTest(cls=cls):
                reserve_fields = dict(reserve_shotgun=0)
                reserve_fields.update({'reserve_'+k: v for k, v in reserves.items()})
                report = self.evidence([indexed_sample(
                    weapon_class=cls, armed_hand=1, loaded=','.join(map(str, capacities)),
                    **reserve_fields)])
                row = report['indexed_reload_observations'][0]
                self.assertEqual(row['status'], 'observed')
                self.assertEqual(row['player_id'], 0x80000011)
                self.assertEqual(row['weapon_id'], 0x80000042)
                self.assertEqual(row['armed_hand'], 1)
                self.assertEqual(row['capacity_by_index'], capacities)
                self.assertEqual(row['reserve_pool_by_index'], pools)
                self.assertEqual(row['loaded'], capacities)
                self.assertEqual(row['reserves'], dict(pistol=reserves.get('pistol', 0),
                    rifle=reserves.get('rifle', 0), shotgun=reserves.get('shotgun', 0)))
                # Each typed pool is copied once, even when both indices share it.
                self.assertEqual(sum(row['reserves'].values()), sum(reserves.values()))

    def test_indexed_sample_changes_never_infer_transfers_or_same_object(self):
        report = self.evidence([
            indexed_sample(loaded='0,0'),
            indexed_sample(frame_sequence=12, sample_ms=100350, loaded='1,0', reserve_shotgun=13),
            indexed_sample(frame_sequence=13, sample_ms=100700, loaded='1,1', reserve_shotgun=12),
            indexed_sample(weapon_class='WeaponPistolLemant', loaded='0,0',
                           reserve_shotgun=0, reserve_rifle=4, reserve_pistol=8),
            indexed_sample(weapon_class='WeaponPistolLemant', frame_sequence=12,
                           sample_ms=100350, loaded='1,1', reserve_shotgun=0,
                           reserve_rifle=3, reserve_pistol=7),
        ])
        self.assertEqual(report['summary']['indexed_reload_samples'], 5)
        self.assertEqual(report['summary']['unit_readbacks'], 0)
        self.assertEqual(report['summary']['accepted_insertions'], 0)
        self.assertEqual(report['insertions'], [])
        for row in report['indexed_reload_observations']:
            self.assertEqual(row['object_epoch'], 0)
            self.assertEqual(row['synchronous_scope'], 0)
            for claim in ('transfer_proven', 'manual_admitted', 'same_object_proven',
                          'callback_completion_proven', 'native_index_choice_proven'):
                self.assertIs(row[claim], False)
            for inference in ('delta', 'units', 'selected_index', 'transfer_classification'):
                self.assertNotIn(inference, row)
        self.assertFalse(report['headset_validated'])

    def test_indexed_rejects_missing_fields_forged_claims_and_malformed_payloads(self):
        sample = indexed_sample()
        fields = dict(pair.split('=', 1) for pair in sample.split(' detail=')[1].split(';'))
        malformed = [sample.replace('result=observed', 'result=accepted'),
                     sample+';schema=1', sample+';broken',
                     sample+';object_epoch=1', sample+';native_call_completed=1',
                     sample+';detail=opaque', sample.replace('loaded=0,1', 'loaded=0,1,0')]
        for key, value in fields.items():
            malformed.append(sample.replace(f'{key}={value}', f'{key}='))
            malformed.append(event('indexed_native_reload', **{k: v for k, v in fields.items() if k != key}))
        for key, value in [('schema', '2'), ('synchronous_scope', '1'),
                           ('synchronous_scope', '00'), ('transfer_proven', 'true'),
                           ('transfer_proven', '0'), ('manual_admission', 'true'),
                           ('manual_admission', 'False')]:
            malformed.append(indexed_sample(**{key: value}))
        for line in malformed:
            with self.subTest(line=line):
                report = self.evidence([line])
                row = report['indexed_reload_observations'][0]
                self.assertEqual(row['status'], 'rejected')
                self.assertTrue(row['issues'])
                self.assertEqual(row['raw_detail'], line.split(' detail=', 1)[1])
                self.assertEqual(report['summary']['indexed_reload_samples'], 0)
                self.assertEqual(report['summary']['indexed_reload_rejected_samples'], 1)
                self.assertEqual(report['summary']['issue_count'], 1)
                self.assertEqual(report['issues'][0]['kind'], 'invalid_indexed_reload_sample')
                self.assertEqual(report['issues'][0]['line'], row['line'])

    def test_indexed_malformed_result_tokens_retained_as_rejected_samples(self):
        for result in ('invalid-status', '', '?'):
            with self.subTest(result=result):
                line = indexed_sample().replace('result=observed', 'result='+result)
                report = self.evidence([line])
                self.assertEqual(len(report['timeline']), 1)
                self.assertEqual(report['indexed_reload_observations'][0]['status'], 'rejected')
                self.assertIn('invalid_result', report['indexed_reload_observations'][0]['issues'])

    def test_indexed_strict_numeric_ranges_and_class_capacities(self):
        changes = []
        for key in ('player_id', 'weapon_id'):
            changes.extend({key: v} for v in (0, -1, 0xffffffff, 0x100000000,
                                            '-2147483648', '0x80000001', '+1', '1.0', ' 1', '１'))
        for key in ('player_generation', 'native_context', 'frame_sequence', 'sample_ms'):
            changes.extend({key: v} for v in (0, -1, 2**64, '1e2', 'nan', '+1'))
        changes.extend({'armed_hand': v} for v in (-1, 2, 'right'))
        for key in ('reserve_pistol', 'reserve_rifle', 'reserve_shotgun'):
            changes.extend({key: v} for v in (-1, 2**31, 'nan', '1.5'))
        changes.extend([
            dict(player_id='9'*5000),
            dict(weapon_class='WeaponRifleWinchester'), dict(weapon_class='WeaponPistolLeMat'),
            dict(weapon_class='WeaponRifleRemington_Old'), dict(loaded='2,0'),
            dict(loaded='0,2'), dict(loaded='-1,0'), dict(loaded='0, 1'),
            dict(loaded='0,+1'), dict(loaded='0,1.0'), dict(reserve_pistol=1),
            dict(reserve_rifle=1),
            dict(weapon_class='WeaponPistolDerringer', reserve_shotgun=0, loaded='1,2'),
            dict(weapon_class='WeaponPistolLemant', reserve_shotgun=0, loaded='1,9'),
            dict(weapon_class='WeaponPistolLemant', reserve_shotgun=0, loaded='2,8'),
            dict(weapon_class='WeaponPistolLemant', reserve_shotgun=1),
        ])
        for change in changes:
            with self.subTest(change=change):
                report = self.evidence([indexed_sample(**change)])
                self.assertEqual(report['indexed_reload_observations'][0]['status'], 'rejected')
                self.assertEqual(report['summary']['indexed_reload_samples'], 0)
        report = self.evidence([indexed_sample(player_id=1, weapon_id=0xfffffffe,
            frame_sequence=2**64-1, sample_ms=2**64-1, player_generation=2**64-1,
            native_context=2**64-1, reserve_shotgun=2**31-1)])
        self.assertEqual(report['indexed_reload_observations'][0]['status'], 'observed')

    def test_indexed_duplicate_and_regressing_clocks_rejected_conservatively(self):
        for change in (dict(frame_sequence=11, sample_ms=100350),
                       dict(frame_sequence=11, sample_ms=100000),
                       dict(frame_sequence=10, sample_ms=100350),
                       dict(frame_sequence=12, sample_ms=100000),
                       dict(frame_sequence=12, sample_ms=99999)):
            with self.subTest(change=change):
                report = self.evidence([indexed_sample(), indexed_sample(**change),
                    indexed_sample(frame_sequence=13, sample_ms=100700)])
                self.assertEqual([r['status'] for r in report['indexed_reload_observations']],
                                 ['observed', 'rejected', 'observed'])
                self.assertEqual(report['summary']['indexed_reload_samples'], 2)
                self.assertIn('non_monotonic_numeric_owner_sample',
                              report['indexed_reload_observations'][1]['issues'])

    def test_indexed_rejected_payload_cannot_hide_duplicate_or_regressing_numeric_clocks(self):
        for change in (dict(frame_sequence=12, sample_ms=100350),
                       dict(frame_sequence=11, sample_ms=100700),
                       dict(frame_sequence=13, sample_ms=100000)):
            with self.subTest(change=change):
                report = self.evidence([
                    indexed_sample(frame_sequence=12, sample_ms=100350, transfer_proven='true'),
                    indexed_sample(**change),
                    indexed_sample(frame_sequence=14, sample_ms=101050),
                ])
                self.assertEqual([r['status'] for r in report['indexed_reload_observations']],
                                 ['rejected', 'rejected', 'observed'])
                self.assertIn('non_monotonic_numeric_owner_sample',
                              report['indexed_reload_observations'][1]['issues'])

    def test_indexed_owner_changes_discard_history_including_return_to_old_numeric_owner(self):
        for change in (dict(player_id=99), dict(weapon_id=99), dict(armed_hand=1),
                       dict(player_generation=8), dict(native_context=6),
                       dict(weapon_class='WeaponRifleRemingtonSawOff')):
            with self.subTest(change=change):
                report = self.evidence([indexed_sample(), indexed_sample(**change),
                                       indexed_sample()])
                self.assertEqual(report['summary']['indexed_reload_samples'], 3)
                self.assertEqual(report['summary']['indexed_reload_rejected_samples'], 0)
        # An invalid/unknown owner also breaks continuity, even if numeric IDs return.
        report = self.evidence([indexed_sample(), indexed_sample(weapon_id=0), indexed_sample()])
        self.assertEqual([r['status'] for r in report['indexed_reload_observations']],
                         ['observed', 'rejected', 'observed'])

    def test_indexed_samples_require_finished_inventoried_run_and_matching_boundaries(self):
        report = self.evidence([indexed_sample()], ended=False)
        self.assertFalse(report['provenance']['runtime_complete'])
        self.assertEqual(report['summary']['indexed_reload_samples'], 0)
        self.assertIn('runtime_not_finished', report['indexed_reload_observations'][0]['issues'])
        self.evidence([indexed_sample()])
        log = (self.root / 'runtime/cojvr.log').read_text()
        self.rewrite('runtime/cojvr.log', indexed_sample()+'\n'+log+indexed_sample()+'\n')
        report = analysis.analyze_evidence(self.root)
        self.assertEqual(report['summary']['indexed_reload_samples'], 1)
        self.assertEqual(len(report['indexed_reload_observations']), 1)
        self.rewrite('runtime/cojvr.log', log.replace(f'run_end: run_id={RUN}', 'run_end: run_id=foreign'))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)
        self.evidence([indexed_sample()])
        (self.root / 'runtime/cojvr.log').write_text(log+'tampered')
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)
        self.evidence([indexed_sample()])
        manifest = json.loads((self.root / 'evidence-manifest.json').read_text())
        manifest['files'] = [f for f in manifest['files'] if f['path'] != 'runtime/cojvr.log']
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_indexed_full_synthetic_finished_evidence_cli_report(self):
        expected = self.evidence([indexed_sample(),
            indexed_sample(frame_sequence=12, sample_ms=100350, loaded='1,1', reserve_shotgun=13),
            indexed_sample(frame_sequence=13, sample_ms=100700, manual_admission='true')], manual=False)
        output = self.root.parent / 'indexed-report.json'
        process = subprocess.run([sys.executable, '-B', str(TOOL), str(self.root), '--output', str(output)],
                                 capture_output=True, text=True)
        self.assertEqual(process.returncode, 0, process.stderr)
        report = json.loads(output.read_text())
        self.assertEqual(report, json.loads(json.dumps(expected)))
        self.assertEqual(report['summary']['indexed_reload_samples'], 2)
        self.assertEqual(report['summary']['indexed_reload_rejected_samples'], 1)
        self.assertEqual(len(report['indexed_reload_observations']), 3)
        self.assertEqual(report['summary']['unit_readbacks'], 0)
        self.assertEqual(report['summary']['accepted_insertions'], 0)
        self.assertFalse(report['manual_candidate'])
        self.assertFalse(report['headset_validated'])

    def test_finger_reference_quantifies_displayed_joint_change_only_with_owner_correlation(self):
        report = self.evidence([
            trace(2),
            event('manual_reload_cartridge', 'visible', frame_sequence=2, hand=1,
                  anchor_valid=1, physical_claim=1),
            finger_reference(index_displayed_up='(1,0,0)'),
        ])
        row = report['finger_joint_observations'][0]
        self.assertEqual(row['trace_correlation'], 'same_frame_owner')
        self.assertTrue(row['cartridge_correlated'])
        self.assertAlmostEqual(row['native_joint_gap_cm'], 3)
        self.assertAlmostEqual(row['displayed_joint_gap_cm'], 1)
        self.assertAlmostEqual(row['joint_gap_change_cm'], -2)
        self.assertAlmostEqual(row['index_rotation_from_native_deg'], 90)
        self.assertAlmostEqual(row['thumb_rotation_from_native_deg'], 0)
        self.assertAlmostEqual(row['displayed_skin_pad_gap_cm'], 1.14)
        self.assertAlmostEqual(row['displayed_case_transverse_span_cm'], 1.200042)
        self.assertAlmostEqual(row['pad_minus_case_span_cm'], -.060042)
        self.assertFalse(row['skin_pad_contact_measured'])
        self.assertEqual(report['summary']['finger_reference_samples'], 1)
        self.assertEqual(report['summary']['finger_reference_correlated_samples'], 1)
        self.assertFalse(report['headset_validated'])

    def test_legacy_finger_reference_without_skin_gap_remains_readable(self):
        legacy = finger_reference().replace(';skin_pad_gap_cm=1.14', '').replace(';case_span_cm=1.200042', '')
        report = self.evidence([trace(2), legacy])
        row = report['finger_joint_observations'][0]
        self.assertEqual(row['status'], 'observed')
        self.assertEqual(row['trace_correlation'], 'same_frame_owner')
        self.assertAlmostEqual(row['displayed_joint_gap_cm'], 1)
        self.assertNotIn('displayed_skin_pad_gap_cm', row)
        self.assertNotIn('pad_minus_case_span_cm', row)
        self.assertFalse(report['headset_validated'])

    def test_skin_gap_without_new_case_span_remains_readable(self):
        legacy = finger_reference().replace(';case_span_cm=1.200042', '')
        report = self.evidence([trace(2), legacy])
        row = report['finger_joint_observations'][0]
        self.assertAlmostEqual(row['displayed_skin_pad_gap_cm'], 1.14)
        self.assertNotIn('pad_minus_case_span_cm', row)

    def test_surface_proximity_reports_both_points_without_claiming_contact(self):
        sample = finger_reference(thumb_mesh_surface_distance_cm=.08,
                                  index_mesh_surface_distance_cm=.17,
                                  thumb_station_from_base_cm=1.3,
                                  index_station_from_base_cm=1.8)
        report = self.evidence([trace(2), sample])
        row = report['finger_joint_observations'][0]
        self.assertEqual(row['status'], 'observed')
        self.assertAlmostEqual(row['thumb_mesh_surface_distance_cm'], .08)
        self.assertAlmostEqual(row['index_mesh_surface_distance_cm'], .17)
        self.assertAlmostEqual(row['mesh_surface_distance_asymmetry_cm'], .09)
        self.assertAlmostEqual(row['thumb_station_from_base_cm'], 1.3)
        self.assertAlmostEqual(row['index_station_from_base_cm'], 1.8)
        self.assertAlmostEqual(row['skin_pad_axial_separation_cm'], .5)
        self.assertFalse(row['skin_pad_contact_measured'])
        self.assertFalse(report['headset_validated'])

    def test_incomplete_or_nonfinite_surface_proximity_rejected(self):
        for change in ({'thumb_mesh_surface_distance_cm': .08},
                       {'index_mesh_surface_distance_cm': .17},
                       {'thumb_mesh_surface_distance_cm': 'nan',
                        'index_mesh_surface_distance_cm': .17},
                       {'thumb_mesh_surface_distance_cm': -1,
                        'index_mesh_surface_distance_cm': .17},
                       {'thumb_mesh_surface_distance_cm': 8,
                        'index_mesh_surface_distance_cm': .17}):
            with self.subTest(change=change):
                report = self.evidence([finger_reference(**change)])
                self.assertEqual(report['summary']['finger_reference_samples'], 0)
                self.assertEqual(report['issues'][0]['kind'], 'invalid_finger_reference')

    def test_axial_stations_require_paired_same_snapshot_surface_distances(self):
        valid = dict(thumb_mesh_surface_distance_cm=.1,
                     index_mesh_surface_distance_cm=.2)
        for change in ({'thumb_station_from_base_cm': 1.2},
                       {'index_station_from_base_cm': 1.6},
                       {'thumb_station_from_base_cm': 'nan',
                        'index_station_from_base_cm': 1.6},
                       {'thumb_station_from_base_cm': -30,
                        'index_station_from_base_cm': 1.6}):
            with self.subTest(change=change):
                report = self.evidence([finger_reference(**valid, **change)])
                self.assertEqual(report['summary']['finger_reference_samples'], 0)
                self.assertEqual(report['issues'][0]['kind'], 'invalid_finger_reference')
        # Older proximity-only logs remain readable.
        report = self.evidence([finger_reference(**valid)])
        row = report['finger_joint_observations'][0]
        self.assertEqual(row['status'], 'observed')
        self.assertNotIn('skin_pad_axial_separation_cm', row)

    def test_case_span_without_same_snapshot_gap_is_unqualified(self):
        incomplete = finger_reference().replace(';skin_pad_gap_cm=1.14', '')
        report = self.evidence([trace(2), incomplete])
        self.assertEqual(report['summary']['finger_reference_samples'], 0)
        self.assertEqual(report['issues'][0]['kind'], 'invalid_finger_reference')

    def test_finger_reference_owner_loss_and_invalid_geometry_cannot_qualify_contact(self):
        unrelated = self.evidence([
            trace(3), event('manual_reload_cartridge', 'visible', frame_sequence=2,
                            hand=0, anchor_valid=1, physical_claim=1),
            finger_reference(),
            finger_reference(frame=4, result='unavailable'),
        ])
        self.assertEqual(unrelated['finger_joint_observations'][0]['trace_correlation'],
                         'missing_same_frame_trace')
        self.assertFalse(unrelated['finger_joint_observations'][0]['cartridge_correlated'])
        self.assertEqual(unrelated['summary']['finger_reference_correlated_samples'], 0)
        self.assertEqual(len(unrelated['finger_joint_observations']), 2)
        self.assertNotIn('displayed_joint_gap_cm', unrelated['finger_joint_observations'][1])
        for change in ({'index_displayed_up': '(0,2,0)'},
                       {'thumb_native_position': '(nan,0,0)'},
                       {'index_native_forward': '(0,1,0)'},
                       {'hand': 2}, {'finger_pad_contact': 'true'},
                       {'skin_pad_gap_cm': 'nan'}, {'skin_pad_gap_cm': 9},
                       {'case_span_cm': 'nan'}, {'case_span_cm': 9}):
            with self.subTest(change=change):
                report = self.evidence([finger_reference(**change)])
                self.assertEqual(report['issues'][0]['kind'], 'invalid_finger_reference')
                self.assertEqual(report['summary']['finger_reference_samples'], 0)

    def test_bow_requests_counters_and_cancellations_are_not_arrow_spawns(self):
        report = self.evidence([
            event('physical_bow_draw', 'drawing', frame_sequence=2, weapon_id=42,
                  reason='none', gesture_cancelled=0, dispatch_cancelled=0,
                  native_attack_entries=9, counter_valid=1, arrow_spawn_confirmed='false'),
            event('physical_bow_draw', 'shot_requested', frame_sequence=3, weapon_id=42,
                  reason='none', native_attack_entries=9, counter_valid=1),
            event('physical_bow_draw', 'idle', frame_sequence=4, weapon_id=42,
                  reason='pose_stale', gesture_cancelled=1, dispatch_cancelled=0,
                  native_attack_entries=10, counter_valid=1),
            event('physical_bow_reset', 'cancelled', frame_sequence=5,
                  owner_token=1, reason='gameplay_input_lost'),
            event('physical_bow_draw', 'unavailable', frame_sequence=6, weapon_id=0,
                  reason='owner_changed', dispatch_cancelled=1, counter_valid=0,
                  native_attack_entries=999),
            # A later counter baseline must not become a count of arrow spawns.
            event('physical_bow_draw', 'idle', frame_sequence=7, weapon_id=43,
                  reason='none', counter_valid=1, native_attack_entries=2),
        ])
        bow = report['bow_draw_observations']
        self.assertTrue(bow['observed'])
        self.assertEqual(bow['draw_samples'], 5)
        self.assertEqual(bow['shot_requests'], 1)
        self.assertEqual(bow['native_attack_counter_max'], 10)
        self.assertEqual(bow['reset_reasons'], {'gameplay_input_lost': 1})
        self.assertEqual(bow['gesture_cancel_reasons'], {'pose_stale': 1})
        self.assertEqual(bow['dispatch_cancel_reasons'], {'owner_changed': 1})
        self.assertIsNone(bow['arrow_spawns_confirmed'])
        self.assertFalse(bow['headset_validated'])
        self.assertFalse(report['headset_validated'])
        self.assertEqual(report['summary']['bow_shot_requests'], 1)
        self.assertEqual(report['summary']['bow_resets'], 1)

    def test_absent_bow_or_counter_is_unobserved_and_legacy_remains_readable(self):
        bow = self.evidence([])['bow_draw_observations']
        self.assertFalse(bow['observed'])
        self.assertEqual(bow['shot_requests'], 0)
        self.assertIsNone(bow['native_attack_counter_max'])
        self.assertIsNone(bow['arrow_spawns_confirmed'])
        legacy = self.evidence([event('physical_bow_draw', 'drawing',
                                     frame_sequence=2, reason='none')])
        self.assertTrue(legacy['bow_draw_observations']['observed'])
        self.assertIsNone(legacy['bow_draw_observations']['native_attack_counter_max'])

    def test_bow_rejects_contradictory_or_malformed_observations(self):
        for change in ({'arrow_spawn_confirmed': 'true'},
                       {'counter_valid': 1},
                       {'counter_valid': 1, 'native_attack_entries': -1},
                       {'gesture_cancelled': 'perhaps'},
                       {'dispatch_cancelled': '2'},
                       {'frame_sequence': 0}, {'frame_sequence': 'nan'}):
            fields = dict(frame_sequence=2, reason='none')
            fields.update(change)
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.evidence([event('physical_bow_draw', 'idle', **fields)])
        with self.assertRaises(ValueError):
            self.evidence([event('physical_bow_reset', 'cancelled', frame_sequence=2)])

    def test_bow_ignores_unrelated_detail_and_outside_run_records(self):
        report = self.evidence([event('unrelated_error', detail=
            'event=physical_bow_draw result=shot_requested detail=frame_sequence=2')])
        self.assertFalse(report['bow_draw_observations']['observed'])
        # read_events must not allow event-like error text or prior runs to add counts.
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'cojvr.log'
            bow = event('physical_bow_draw', 'shot_requested', frame_sequence=2, reason='none')
            path.write_text('\n'.join([bow, f'run_start: run_id={RUN} build_manifest_id={BUILD}',
                                       f'run_end: run_id={RUN}', bow]), encoding='utf-8')
            events = analysis.read_events(path, dict(runId=RUN, buildManifestId=BUILD,
                runtimeStarted=True, runtimeEnded=True, incomplete=False))
        self.assertEqual(analysis.bow_draw_observations(events)['shot_requests'], 0)

    def test_rifle_reference_reports_sparse_motion_without_attachment_claim(self):
        def sample(t, p, phase='ordinary_idle_tuple', **extra):
            fields=dict(schema=1,player_generation=7,native_context=5,player_id=11,
                weapon_id=42,weapon_class='WeaponRifleWinchester',sample_us=t,
                sample_gap_us=0 if t==100000 else 50000,sample_index=1 if t==100000 else 2,
                frame_sequence=t//1000,source='natural_pre_body',units='cm',read_only='true',
                contact_admission='false',attachment_admission='false',cycle_qualified='false',
                states_right='1,1,1,1' if phase=='ordinary_idle_tuple' else '30,30,30,30',
                states_left='0,0,0,0',two_handed_right='true,true,true',
                two_handed_left='false,false,false',phase=phase)
            for name in ('root','holder','support','support_in_weapon'):
                fields.update({name:p if name=='support_in_weapon' else '(0,0,0)',
                               name+'_up':'(0,1,0)',name+'_forward':'(0,0,1)'})
            fields.update(extra)
            return event('rifle_support_reference',**fields)
        report=self.evidence([sample(100000,'(1,2,3)'),
                              sample(150000,'(4,6,3)','ordinary_fire_tuple')])
        rows=report['rifle_support_observations']
        self.assertEqual(len(rows),2)
        self.assertEqual(report['summary']['rifle_support_samples'],2)
        self.assertEqual(rows[1]['support_displacement_from_first_cm'],5)
        self.assertEqual(rows[1]['observed_gap_us'],50000)
        self.assertFalse(rows[1]['attachment_admitted'])
        self.assertFalse(rows[1]['cycle_qualified'])
        for change in ({'attachment_admission':'true'}, {'cycle_qualified':'true'},
                       {'support_in_weapon':'(nan,0,0)'}, {'states_right':'129,1,1,1'},
                       {'support_up':'(0,2,0)'}, {'two_handed_left':'true,false,false'},
                       {'weapon_class':'WeaponRifleWinchesterScopeUnknown'},
                       {'sample_gap_us':1}, {'sample_us':100000}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.evidence([sample(100000,'(1,2,3)'),
                               sample(150000,'(4,6,3)','ordinary_fire_tuple',**change)])
        report=self.evidence([sample(100000,'(1,2,3)'),
                              sample(150000,'(4,6,3)',weapon_id=43,sample_index=1,sample_gap_us=0)])
        self.assertIsNone(report['rifle_support_observations'][1]['support_displacement_from_first_cm'])
        with self.assertRaises(ValueError):
            self.evidence([sample(150000,'(4,6,3)')])
        for states, phase in [('1,1,1,1','ordinary_idle_tuple'),
                              ('129,129,129,129','ordinary_idle_tuple'),
                              ('159,1,1,1','ordinary_fire_tuple'),
                              ('160,129,129,129','ordinary_fire_tuple')]:
            report=self.evidence([sample(100000,'(1,2,3)',phase,
                weapon_class='WeaponRifleWinchesterScope',states_right=states)])
            self.assertEqual(report['summary']['rifle_support_samples'],1)
            self.assertFalse(report['rifle_support_observations'][0]['cycle_qualified'])
        for weapon in ('WeaponRifleWinchester','WeaponRifleRemington','WeaponRifleRemingtonSawOff'):
            with self.subTest(weapon=weapon),self.assertRaises(ValueError):
                self.evidence([sample(100000,'(1,2,3)','ordinary_fire_tuple',
                    weapon_class=weapon,states_right='159,1,1,1')])

    def test_winchester_native_samples_preserve_both_hands_and_raw_readback_only(self):
        rows = [winchester_sample(), winchester_sample(2, states_right='21,21,21,21',
                 states_left='22,22,22,22', weapons_left='1,0,0',
                 native_reloading=1, anim_time_right=.55, rifle_reserve=13,
                 reserve_delta=-1)]
        report = self.evidence(rows)
        result = report['winchester_reload_observations']
        self.assertEqual(report['summary']['winchester_reload_samples'], 2)
        self.assertEqual(result[1]['states_left'], (22,22,22,22))
        self.assertEqual(result[1]['weapon_slots'][1], (1,0,0))
        self.assertEqual(result[1]['observed_gap_us'], 50000)
        self.assertEqual(result[1]['reserve_delta'], -1)
        self.assertEqual(result[1]['ammo_readback_delta'], 0)
        self.assertFalse(result[1]['ammo_clip_qualified'])
        self.assertFalse(result[1]['native_phase_qualified'])
        self.assertFalse(result[1]['manual_admitted'])
        self.assertFalse(report['headset_validated'])

    def test_winchester_scope_observations_keep_separate_class_and_deltas(self):
        scoped = 'WeaponRifleWinchesterScope'
        report = self.evidence([
            winchester_sample(weapon_class=scoped),
            winchester_sample(2, weapon_class=scoped, ammo_readback=4,
                              ammo_readback_delta=1, rifle_reserve=13, reserve_delta=-1),
            winchester_end(2, weapon_class=scoped),
            winchester_sample(weapon_class='WeaponRifleWinchester',
                              frame_sequence=15, sample_us=200000),
        ])
        rows = report['winchester_reload_observations']
        self.assertEqual(rows[1]['weapon_class'], scoped)
        self.assertEqual(rows[1]['ammo_readback_delta'], 1)
        self.assertEqual(rows[2]['weapon_class'], scoped)
        self.assertEqual(rows[3]['weapon_class'], 'WeaponRifleWinchester')
        self.assertEqual(rows[3]['sample_index'], 1)
        self.assertFalse(report['headset_validated'])
        for events in (
            [winchester_sample(), winchester_sample(2, weapon_class=scoped)],
            [winchester_sample(weapon_class=scoped), winchester_end()],
            [winchester_sample(weapon_class=scoped), winchester_end(weapon_class='WeaponRifleWinchester')],
            [winchester_sample(weapon_class='WeaponRifleWinchesterChild')],
        ):
            with self.subTest(events=events), self.assertRaises(ValueError):
                self.evidence(events)

    def test_winchester_window_end_delimits_history_and_restarts_at_one(self):
        for reason in ('expired', 'exhausted', 'idle_limit', 'retriggered',
                       'owner_changed', 'native_reload_started', 'context_changed',
                       'clock_reset', 'disabled'):
            index = 220 if reason == 'exhausted' else 4 if reason == 'idle_limit' else 2
            with self.subTest(reason=reason):
                report = self.evidence([
                    *(winchester_sample(i) for i in range(1, index+1)),
                    winchester_end(index, reason),
                    winchester_sample(frame_sequence=index+11, sample_us=12000000),
                ])
                rows = report['winchester_reload_observations']
                self.assertEqual(rows[-2]['status'], 'window_end')
                self.assertEqual(rows[-2]['reason'], reason)
                self.assertFalse(rows[-2]['native_phase_qualified'])
                self.assertEqual(rows[-1]['sample_index'], 1)
                self.assertIsNone(rows[-1]['observed_gap_us'])
                self.assertEqual(report['summary']['winchester_reload_window_ends'], 1)

    def test_winchester_window_end_rejects_stale_foreign_or_incomplete_history(self):
        for change in (dict(weapon_id=43), dict(player_generation=8),
                       dict(native_context=6), dict(last_sample_us=1),
                       dict(sample_index=2), dict(sample_us=99999),
                       dict(frame_sequence=10), dict(reason='complete'),
                       dict(reason='exhausted'), dict(reason='idle_limit')):
            with self.subTest(change=change), self.assertRaises(ValueError):
                self.evidence([winchester_sample(), winchester_end(**change)])
        for rows in ([winchester_end()],
                     [winchester_sample(), winchester_end(), winchester_end()],
                     [winchester_sample(), winchester_end(), winchester_sample(2)]):
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                self.evidence(rows)

    def test_winchester_clock_resets_on_new_square_or_unavailable(self):
        unavailable = event('winchester_native_reload', 'unavailable', frame_sequence=13,
                            player_generation=7, native_context=5,
                            owner_or_phase_unavailable='true', manual_admission='false')
        reset = winchester_sample(frame_sequence=14, sample_us=200000)
        report = self.evidence([winchester_sample(), winchester_sample(2),
                                unavailable, reset])
        self.assertEqual(report['summary']['winchester_reload_unavailable'], 1)
        self.assertEqual(report['winchester_reload_observations'][-1]['sample_index'], 1)
        self.assertIsNone(report['winchester_reload_observations'][-1]['observed_gap_us'])
        report = self.evidence([winchester_sample(), winchester_sample(
            frame_sequence=12, sample_us=200000)])
        self.assertEqual(report['summary']['winchester_reload_samples'], 2)

    def test_winchester_optional_pose_tracks_local_displacement_without_port_claim(self):
        def pose(index, at):
            frames = {'pose_valid':1, 'holder_element':3, 'support_element':4}
            for name in ('root', 'holder', 'support', 'support_in_weapon'):
                frames[name] = at if name == 'support_in_weapon' else '(0,0,0)'
                frames[name+'_up'] = '(0,1,0)'
                frames[name+'_forward'] = '(0,0,1)'
            return winchester_sample(index, **frames)
        report = self.evidence([pose(1,'(1,2,3)'),pose(2,'(4,6,3)')])
        self.assertEqual(report['winchester_reload_observations'][1]
                         ['support_displacement_from_first_cm'], 5)
        self.assertFalse(report['winchester_reload_observations'][1]['native_phase_qualified'])
        for altered in (pose(2,'(4,6,3)').replace('pose_valid=1', 'pose_valid=0'),
                        pose(2,'(4,6,3)').replace('root=(0,0,0)', 'root=(nan,0,0)'),
                        pose(2,'(4,6,3)').replace('root_up=(0,1,0)', 'root_up=(0,2,0)')):
            with self.subTest(altered=altered), self.assertRaises(ValueError):
                self.evidence([pose(1,'(1,2,3)'), altered])

    def test_winchester_rejects_inconsistent_native_ownership_clocks_and_claims(self):
        invalid = (dict(weapon_class='WeaponRifleWinchesterChild'),
                   dict(manual_admission='true'), dict(source='post_overlay'),
                   dict(player_id=0xffffffff), dict(weapon_id=0),
                   dict(weapons_right='0,0,0'), dict(two_handed_left='2,0,0'),
                   dict(states_left='-1,1,1,1'), dict(anim_time_right='nan'),
                   dict(sample_gap_us=1), dict(sample_index=3),
                   dict(ammo_readback_delta=1), dict(reserve_delta=-1),
                   dict(sample_us=100000), dict(frame_sequence=11),
                   dict(root_up='(0,1,0)'))
        for altered in invalid:
            with self.subTest(altered=altered), self.assertRaises(ValueError):
                self.evidence([winchester_sample(), winchester_sample(2, **altered)])
        with self.assertRaises(ValueError):
            self.evidence([winchester_sample(2)])

    def test_native_drum_phase_is_optional_bracketed_evidence_only(self):
        self.assertIsNone(analysis.native_drum_phase({}))
        self.assertEqual(analysis.native_drum_phase({'native_drum_phase_deg':'300.5',
                         'native_phase_stable':'1'}),300.5)
        for fields in ({'native_drum_phase_deg':'60'}, {'native_phase_stable':'1'},
                       {'native_drum_phase_deg':'nan','native_phase_stable':'1'},
                       {'native_drum_phase_deg':'60','native_phase_stable':'0'}):
            with self.assertRaises(ValueError): analysis.native_drum_phase(fields)

    def test_depth_pair_requires_ordered_same_frame_device_and_generation(self):
        report = self.evidence([depth_sample(), depth_sample(eye='right')])
        pair = report['depth_eye_pairs'][0]
        self.assertEqual(pair['status'], 'metadata_correlated')
        self.assertTrue(pair['layout_both'])
        self.assertEqual(report['summary']['depth_correlated_pairs'], 1)
        self.assertEqual(report['summary']['depth_incomplete_pairs'], 0)
        self.assertEqual(report['summary']['depth_rejected_pairs'], 0)
        self.assertFalse(pair['occlusion_admitted'])
        self.assertFalse(report['headset_validated'])

    def test_depth_pair_incomplete_and_invalid_samples_fail_closed(self):
        variants = (
            ([depth_sample()], 'incomplete'),
            ([depth_sample(eye='right'), depth_sample()], 'rejected'),
            ([depth_sample(), depth_sample(eye='left'), depth_sample(eye='right')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', generation=4)], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', device='0x9999')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', phase='wrong')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', projection='nan')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', depth_content='verified')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', occlusion_admission='true')], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', depth_valid=0)], 'rejected'),
            ([depth_sample(), depth_sample(eye='right', layout_matches=0)], 'rejected'),
        )
        for lines, status in variants:
            with self.subTest(status=status, lines=lines):
                report = self.evidence(lines)
                self.assertEqual(report['depth_eye_pairs'][0]['status'], status)
                self.assertEqual(report['summary']['depth_correlated_pairs'], 0)
                self.assertEqual(report['summary']['depth_incomplete_pairs'], int(status == 'incomplete'))
                self.assertEqual(report['summary']['depth_rejected_pairs'], int(status == 'rejected'))
                self.assertFalse(report['depth_eye_pairs'][0]['occlusion_admitted'])

    def test_depth_pair_cannot_join_samples_from_different_frames(self):
        report = self.evidence([depth_sample(frame=2), depth_sample(frame=3, eye='right')])
        self.assertEqual(report['summary']['depth_correlated_pairs'], 0)
        self.assertEqual(report['summary']['depth_incomplete_pairs'], 2)
        self.assertEqual([p['status'] for p in report['depth_eye_pairs']],
                         ['incomplete', 'incomplete'])

    def test_batched_grip_zone_haptics_and_depth_are_observations_not_acceptance(self):
        report=self.evidence([
            event('manual_reload_zone','entered',frame_sequence=2,hand=1,release_qualified=1),
            event('manual_reload_cartridge','visible',frame_sequence=2,hand=1,axis='projected_distal_mean'),
            'openvr_reload_haptic: event=zone_entered;status=submitted;frame_sequence=2;hand=left',
            'openvr_reload_haptic: event=insert_accepted;status=submitted;frame_sequence=3;hand=left',
            'manual_reload_depth: frame_sequence=2;eye=left;layout_matches=1;depth_valid=1;'
            'phase=full_eye_complete;read_only=true;depth_content=unverified;occlusion_admission=false',
        ])
        self.assertEqual(report['summary']['zone_entries'],1)
        self.assertEqual(report['summary']['cartridge_visible_events'],1)
        self.assertEqual(report['summary']['zone_haptics_submitted'],1)
        self.assertEqual(report['summary']['insertion_haptics_submitted'],1)
        self.assertEqual(report['summary']['depth_layout_samples'],1)
        self.assertFalse(report['renderer_depth_observations'][0]['occlusion_admitted'])
        self.assertFalse(report['headset_validated'])
        self.assertEqual(report['summary']['accepted_insertions'],0)

    def test_diagnostic_text_in_unrelated_event_is_not_haptic_evidence(self):
        report=self.evidence([event('unrelated_error',detail=
            'openvr_reload_haptic: event=zone_entered;status=submitted;frame_sequence=2')])
        self.assertEqual(report['summary']['zone_haptics_submitted'],0)
        self.assertEqual(report['timeline'],[])

    def test_pre_native_gate_mechanics_require_root_frame_and_provenance(self):
        def observed(frame, source, root='0,0,0', gate='0,2,0',
                     gate_up='0,1,0', drum_up='0,1,0'):
            return event('manual_reload_geometry', frame_sequence=frame, hand=0,
                         manual_session=1, model='peacemaker', source=source,
                         root=root, root_up='0,1,0', root_forward='0,0,1',
                         barrel='0,0,1', barrel_up='0,1,0', barrel_forward='0,0,1',
                         drum='0,0,0', drum_up=drum_up, inward='0,0,1',
                         gate=gate, gate_up=gate_up, gate_forward='0,0,1',
                         native_drum_phase_deg=(frame-2)*60,native_phase_stable=1)
        report=self.evidence([trace(2),observed(2,'pre_native'),
                              trace(3),observed(3,'pre_native',gate_up='1,0,0'),
                              trace(4),observed(4,'post_overlay',gate_up='0,1,0')])
        baseline,hinge,overlay=report['mechanical_observations']
        self.assertEqual([r['native_drum_phase_deg'] for r in (baseline,hinge,overlay)],[0,60,120])
        self.assertFalse(any(r['chamber_occupancy_observed'] for r in (baseline,hinge,overlay)))
        self.assertTrue(baseline['native_motion_evidence_eligible'])
        self.assertAlmostEqual(hinge['gate_root_up_cosine_change_from_first'],-1)
        self.assertFalse(overlay['native_motion_evidence_eligible'])
        self.assertNotIn('gate_root_up_cosine_change_from_first',overlay)
        self.assertFalse(any(row['gate_open_confirmed'] for row in (baseline,hinge,overlay)))

    def test_post_overlay_and_legacy_geometry_cannot_establish_native_baseline(self):
        legacy=dict(manual_session=1,frame_sequence=2,hand=0,model='peacemaker',
                    drum='0,0,0',gate='0,2,0',drum_up='0,1,0',inward='0,0,1',
                    gate_up='0,1,0',gate_forward='0,0,1')
        report=self.evidence([trace(2),event('manual_reload_geometry',**legacy),
                              trace(3),event('manual_reload_geometry',source='post_overlay',
                                             **dict(legacy,frame_sequence=3))])
        self.assertFalse(any(r['native_motion_evidence_eligible'] for r in report['mechanical_observations']))

    def test_post_overlay_gate_pivot_rank_is_diagnostic_only(self):
        fields=dict(manual_session=1,frame_sequence=2,hand=0,model='peacemaker',
                    source='post_overlay',root='0,0,0',root_up='0,1,0',root_forward='0,0,1',
                    barrel='0,0,1',barrel_up='0,1,0',barrel_forward='0,0,1',
                    drum='0,0,0',drum_up='0,1,0',inward='0,0,1',
                    gate='1,0,0',gate_up='0,1,0',gate_forward='0,0,1',
                    port_reference='gate_element_origin_unverified',port_owner_qualified=1,
                    port_rank='pivot_only',port_nearest_mouth=3,port_nearest_cm=1,
                    port_runner_up_cm=2,port_separation_cm=1,port_axial_cm=0.5,
                    port_radial_cm='0.866025',gate_open_confirmed='false',socket_admission='false')
        report=self.evidence([trace(2),event('manual_reload_geometry',**fields)])
        row=report['mechanical_observations'][0]
        self.assertEqual(row['port_probe']['status'],'pivot_only')
        self.assertEqual(row['port_probe']['nearest_mouth'],3)
        self.assertEqual(row['port_probe']['reference'],'gate_element_origin_unverified')
        self.assertTrue(row['port_probe']['owner_qualified'])
        self.assertFalse(row['port_probe']['gate_open_confirmed'])
        self.assertFalse(row['port_probe']['socket_admission'])
        self.assertFalse(row['gate_open_confirmed'])
        self.assertFalse(row['native_motion_evidence_eligible'])
        self.assertEqual(report['summary']['port_pivot_rank_samples'],1)
        self.assertFalse(report['headset_validated'])
        self.assertEqual(report['summary']['issue_count'],0)

    def test_malformed_port_ranking_is_rejected_without_clearance_claim(self):
        fields=dict(manual_session=1,frame_sequence=2,hand=0,model='frontier',
                    source='post_overlay',root='0,0,0',root_up='0,1,0',root_forward='0,0,1',
                    barrel='0,0,1',barrel_up='0,1,0',barrel_forward='0,0,1',
                    drum='0,0,0',drum_up='0,1,0',inward='0,0,1',
                    gate='1,0,0',gate_up='0,1,0',gate_forward='0,0,1',
                    port_reference='gate_element_origin_unverified',port_owner_qualified=1,
                    port_rank='pivot_only',port_nearest_mouth=3,port_nearest_cm=1,
                    port_runner_up_cm=2,port_separation_cm=1,port_axial_cm=0.5,
                    port_radial_cm='0.866025',gate_open_confirmed='false',socket_admission='false')
        alterations=(dict(port_nearest_cm='nan'),dict(port_nearest_mouth=6),
                     dict(port_separation_cm=0),dict(port_owner_qualified=0),
                     dict(gate_open_confirmed='true'),dict(socket_admission='true'),
                     dict(port_reference='claimed_port_center'),dict(source='pre_native'),
                     dict(manual_session=0),dict(port_radial_cm=-1),
                     dict(port_runner_up_cm=.5),dict(port_rank='ready_to_insert'))
        for changes in alterations:
            with self.subTest(changes=changes):
                report=self.evidence([trace(2),event('manual_reload_geometry',**dict(fields,**changes))])
                self.assertEqual(report['summary']['port_pivot_rank_samples'],0)
                self.assertTrue(any(i['kind']=='invalid_mechanical_geometry' for i in report['issues']))
                self.assertNotIn('port_probe',report['mechanical_observations'][0])
                self.assertFalse(report['headset_validated'])

    def test_ambiguous_or_unowned_port_never_ranks_accessible_mouth(self):
        base=dict(manual_session=1,frame_sequence=2,hand=0,model='peacemaker',
                  source='post_overlay',root='0,0,0',root_up='0,1,0',root_forward='0,0,1',
                  barrel='0,0,1',barrel_up='0,1,0',barrel_forward='0,0,1',
                  drum='0,0,0',drum_up='0,1,0',inward='0,0,1',
                  gate='1,0,0',gate_up='0,1,0',gate_forward='0,0,1',
                  port_reference='gate_element_origin_unverified',port_owner_qualified=1,
                  port_rank='ambiguous',port_nearest_mouth=-1,port_nearest_cm=1,
                  port_runner_up_cm='1.004',port_separation_cm='0.004',
                  port_axial_cm=0,port_radial_cm=1,
                  gate_open_confirmed='false',socket_admission='false')
        report=self.evidence([trace(2),event('manual_reload_geometry',**base),
                              event('manual_reload_geometry',**dict(base,frame_sequence=3,
                                  port_rank='invalid',port_owner_qualified=0,
                                  port_nearest_cm=0,port_runner_up_cm=0,
                                  port_separation_cm=0,port_axial_cm=0,port_radial_cm=0))])
        self.assertEqual([r['port_probe']['status'] for r in report['mechanical_observations']],
                         ['ambiguous','invalid'])
        self.assertEqual(report['summary']['port_pivot_rank_samples'],0)
        self.assertFalse(any(r['gate_open_confirmed'] for r in report['mechanical_observations']))

    def test_source_qualified_geometry_rejects_scaled_or_parallel_element_axes(self):
        original=dict(manual_session=1,frame_sequence=2,hand=0,model='peacemaker',
                      root='0,0,0',root_up='0,1,0',root_forward='0,0,1',
                      barrel='0,0,1',barrel_up='0,1,0',barrel_forward='0,0,1',
                      drum='0,0,0',drum_up='0,1,0',inward='0,0,1',
                      gate='0,2,0',gate_up='0,1,0',gate_forward='0,0,1')
        for source in ('pre_native','post_overlay'):
            for key,value in (('gate_up','0,2,0'),('gate_forward','0,1,0'),
                              ('drum_up','0,2,0'),('inward','0,1,0')):
                with self.subTest(source=source,key=key):
                    fields=dict(original,source=source)
                    fields[key]=value
                    report=self.evidence([trace(2),event('manual_reload_geometry',**fields)])
                    self.assertTrue(any(i['kind']=='invalid_mechanical_geometry'
                                        for i in report['issues']))
                    self.assertFalse(report['mechanical_observations'][0]['native_motion_evidence_eligible'])

    def setUp(self):
        self.assertIsNotNone(analysis, 'offline manual reload analyzer is not implemented')
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / 'evidence'
        self.root.mkdir()

    def evidence(self, lines, manual=True, ended=True):
        build_data = json.dumps(dict(manifestId=BUILD)).encode()
        (self.root / 'build-manifest.json').write_bytes(build_data)
        files = {'run-manifest.json': json.dumps(dict(runId=RUN, buildManifestId=BUILD,
                  buildManifestSha256=hashlib.sha256(build_data).hexdigest(),
                  deployment=[dict(destination='d3d9.dll', sha256='b'*64)],
                  validation=dict(manualReloadInstalled=manual))).encode(),
                 'runtime/cojvr.log': ('\n'.join([
                     f'run_start: run_id={RUN} build_manifest_id={BUILD} pid=1', *lines,
                     *([f'run_end: run_id={RUN}'] if ended else [])]) + '\n').encode()}
        inventory = []
        for name, data in files.items():
            target = self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            inventory.append(dict(path=name, size=len(data), sha256=hashlib.sha256(data).hexdigest()))
        manifest = dict(schemaVersion=1, manifestType='cojvr-run-evidence', runId=RUN,
                        buildManifestId=BUILD, runtimeStarted=True, runtimeEnded=ended,
                        incomplete=not ended, deploymentChecks=[dict(destination='d3d9.dll',
                        expectedSha256='b'*64, actualSha256='b'*64, matches=True)], files=inventory)
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest), encoding='utf-8')
        return analysis.analyze_evidence(self.root)

    def rewrite(self, name, data):
        encoded = data.encode('utf-8')
        (self.root / name).write_bytes(encoded)
        manifest = json.loads((self.root / 'evidence-manifest.json').read_text())
        for item in manifest['files']:
            if item['path'] == name:
                item.update(size=len(encoded), sha256=hashlib.sha256(encoded).hexdigest())
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest))

    def test_unit_readback_with_same_owner_does_not_accept_headset(self):
        report = self.evidence([trace(2), insertion(), trace(3, ammo_readback_after=3,
                                    pistol_reserve_after=9)])
        self.assertTrue(report['provenance']['verified'])
        self.assertEqual(report['insertions'][0]['assessment'], 'unit_readback_observed')
        self.assertFalse(report['headset_validated'])

    def test_double_transfer_is_reported(self):
        report = self.evidence([trace(2), insertion(ammo_after=4, reserve_after=8),
                               trace(3, ammo_readback_after=4, pistol_reserve_after=8)])
        self.assertEqual(report['insertions'][0]['assessment'], 'non_unit_readback')

    def test_explicit_clip_is_not_misreported_as_duplicate_unit_loading(self):
        fields=dict(reload_mode='clip',weapon_class='WeaponPistolSchofield',selected_index=-1,
            loaded_before='2,0',loaded_after='6,0',reserves_before='10,0,0',reserves_after='6,0,0',
            capacities='6,0',reserve_indices='0,0',probe_status_after=3,feedback_qualified=1,reserve_kind='pistol')
        report=self.evidence([trace(2),insertion(ammo_after=6,reserve_after=6,**fields),
            trace(3,status=3,ammo_readback_after=6,pistol_reserve_after=6)])
        self.assertEqual(report['insertions'][0]['assessment'],'clip_readback_reported')
        self.assertFalse(report['headset_validated'])
        bad=dict(fields,loaded_after='5,0')
        report=self.evidence([trace(2),insertion(ammo_after=6,reserve_after=6,**bad),
            trace(3,status=3,ammo_readback_after=6,pistol_reserve_after=6)])
        self.assertEqual(report['insertions'][0]['assessment'],'invalid_family_readback')

    def test_schofield_chest_readback_distinguishes_held_open_route(self):
        fields=dict(reload_mode='clip',insertion_input='chest',schofield_hold_open=1,
            weapon_class='WeaponPistolSchofield',selected_index=-1,loaded_before='2,0',
            loaded_after='6,0',reserves_before='10,0,0',reserves_after='6,0,0',
            capacities='6,0',reserve_indices='0,0',probe_status_after=2,
            feedback_qualified=1,reserve_kind='pistol')
        def report_for(result='accepted',**change):
            values=dict(fields,**change)
            return self.evidence([trace(2),insertion(result=result,ammo_after=6,reserve_after=6,**values),
                trace(3,status=values['probe_status_after'],ammo_readback_after=6,pistol_reserve_after=6)])
        report=report_for()
        self.assertEqual(report['summary']['chest_clip_readbacks_reported'],1)
        self.assertEqual(report['issues'],[])
        for change in (dict(probe_status_after=3),dict(schofield_hold_open=0),dict(reload_mode='unit')):
            report=report_for(**change)
            self.assertEqual(report['summary']['chest_clip_readbacks_reported'],0)
            self.assertEqual(report['insertions'][0]['assessment'],'invalid_chest_route')
        rejected=report_for(result='rejected')
        self.assertEqual(rejected['insertions'][0]['assessment'],'readback_changed_after_rejection')
        self.assertIn('readback_changed_after_rejection',[issue['kind'] for issue in rejected['issues']])
        self.assertFalse(report['headset_validated'])

    def test_indexed_shell_readback_retains_other_slot_and_shared_reserve(self):
        fields=dict(reload_mode='indexed',weapon_class='WeaponRifleRemington',selected_index=1,
            loaded_before='0,0',loaded_after='0,1',reserves_before='0,0,3',reserves_after='0,0,2',
            capacities='1,1',reserve_indices='2,2',probe_status_after=2,feedback_qualified=1,
            reserve_kind='shotgun')
        report=self.evidence([trace(2),insertion(ammo_before=0,ammo_after=1,reserve_before=3,reserve_after=2,**fields),trace(3)])
        self.assertEqual(report['insertions'][0]['assessment'],'indexed_unit_readback_reported')
        for change in (dict(loaded_after='1,1'),dict(reserves_after='0,0,1'),dict(selected_index=0)):
            report=self.evidence([trace(2),insertion(ammo_before=0,ammo_after=1,reserve_before=3,reserve_after=2,
                **dict(fields,**change)),trace(3)])
            self.assertEqual(report['insertions'][0]['assessment'],'invalid_family_readback')

    def test_indexed_body_cycle_status_one_reports_all_exact_classes_and_indices(self):
        for weapon_class in INDEXED_CLASSES:
            for index in (0, 1):
                with self.subTest(weapon_class=weapon_class, index=index):
                    fields = indexed_insertion_fields(weapon_class, index)
                    report = self.evidence([trace(2), insertion(**fields),
                        trace(3, status=1, native_body_cycle_after=1)])
                    self.assertEqual(report['insertions'][0]['assessment'],
                                     'indexed_unit_readback_reported')
                    self.assertEqual(report['summary']['indexed_unit_readbacks_reported'], 1)
                    self.assertEqual(report['summary']['unit_readbacks'], 0)
                    self.assertEqual(report['issues'], [])
                    self.assertFalse(report['headset_validated'])
                    self.assertEqual(report['indexed_reload_observations'], [])
                    self.assertIn('interruption_recovery', report['physical_gates_pending'])

    def test_indexed_body_cycle_status_one_requires_explicit_numeric_true_flag(self):
        for weapon_class in INDEXED_CLASSES:
            for index in (0, 1):
                for flag in (None, 0, '', 'false', 'true', 'yes', 2, -1, '01'):
                    with self.subTest(weapon_class=weapon_class, index=index, flag=flag):
                        fields = indexed_insertion_fields(weapon_class, index, native_body_cycle=flag)
                        if flag is None:
                            del fields['native_body_cycle']
                        report = self.evidence([trace(2), insertion(**fields), trace(3, status=1)])
                        self.assertEqual(report['insertions'][0]['assessment'], 'invalid_family_readback')
                        self.assertEqual(report['summary']['indexed_unit_readbacks_reported'], 0)

    def test_indexed_legacy_wait_and_close_remain_readable_with_optional_numeric_flag(self):
        for weapon_class in INDEXED_CLASSES:
            for index in (0, 1):
                for status in (2, 3):
                    for flag in (None, 0, 1):
                        with self.subTest(weapon_class=weapon_class, index=index, status=status, flag=flag):
                            fields = indexed_insertion_fields(weapon_class, index,
                                probe_status_after=status, native_body_cycle=flag)
                            if flag is None:
                                del fields['native_body_cycle']
                            report = self.evidence([trace(2), insertion(**fields), trace(3, status=status)])
                            self.assertEqual(report['insertions'][0]['assessment'],
                                             'indexed_unit_readback_reported')

    def test_indexed_legacy_status_rejects_malformed_present_cycle_flag(self):
        for status in (2, 3):
            for flag in ('true', 'false', 'yes', '', 2, -1, '01'):
                with self.subTest(status=status, flag=flag):
                    fields = indexed_insertion_fields('WeaponPistolDerringer', 0,
                        native_body_cycle=flag, probe_status_after=status)
                    report = self.evidence([trace(2), insertion(**fields), trace(3, status=status)])
                    self.assertEqual(report['insertions'][0]['assessment'], 'invalid_family_readback')

    def test_indexed_body_cycle_rejects_wrong_class_mode_vectors_and_status(self):
        changes = [dict(weapon_class='WeaponRifleRemington_A'),
                   dict(weapon_class='WeaponRifleWinchester'),
                   dict(weapon_class='WeaponPistolSchofield'), dict(reload_mode='clip'),
                   dict(selected_index=-1), dict(selected_index=2),
                   dict(loaded_before='0'), dict(loaded_after='1,1'),
                   dict(loaded_after='2,0'), dict(loaded_before='-1,0'),
                   dict(capacities='1,9'), dict(reserve_indices='2,1'),
                   dict(reserves_before='12,20'), dict(reserves_after='11,19,29'),
                   dict(reserves_after='12,20,30'), dict(reserves_after='-1,20,29'),
                   dict(ammo_before=1), dict(ammo_after=2),
                   dict(reserve_before=99), dict(reserve_after=99),
                   dict(reserve_kind='unknown'), dict(after_valid=0),
                   dict(native_call_completed=0), dict(feedback_qualified=0),
                   *[dict(probe_status_after=status) for status in (0, 4, -1, '', 'true')]]
        for weapon_class in INDEXED_CLASSES:
            for index in (0, 1):
                for change in changes:
                    with self.subTest(weapon_class=weapon_class, index=index, change=change):
                        fields = indexed_insertion_fields(weapon_class, index, **change)
                        report = self.evidence([trace(2), insertion(**fields), trace(3, status=1)])
                        self.assertEqual(report['insertions'][0]['assessment'], 'invalid_family_readback')
                        self.assertEqual(report['summary']['indexed_unit_readbacks_reported'], 0)

    def test_lemant_body_cycle_preserves_other_pool_and_exactly_one_round(self):
        fields = indexed_insertion_fields('WeaponPistolLemant', 1,
            loaded_before='1,3', loaded_after='1,4', ammo_before=3, ammo_after=4)
        report = self.evidence([trace(2), insertion(**fields), trace(3, status=1)])
        self.assertEqual(report['insertions'][0]['assessment'], 'indexed_unit_readback_reported')
        for change in (dict(reserves_after='11,19,30'), dict(reserve_kind='rifle'),
                       dict(loaded_after='1,5', ammo_after=5, reserves_after='10,20,30', reserve_after=10),
                       dict(loaded_before='1,8', loaded_after='1,9', ammo_before=8, ammo_after=9)):
            with self.subTest(change=change):
                report = self.evidence([trace(2), insertion(**dict(fields, **change)), trace(3, status=1)])
                self.assertEqual(report['insertions'][0]['assessment'], 'invalid_family_readback')

    def test_indexed_body_cycle_requires_complete_typed_and_scalar_readback(self):
        for weapon_class in INDEXED_CLASSES:
            for index in (0, 1):
                for missing in ('weapon_class', 'selected_index', 'loaded_before', 'loaded_after',
                                'reserves_before', 'reserves_after', 'capacities', 'reserve_indices',
                                'ammo_before', 'ammo_after', 'reserve_before', 'reserve_after',
                                'reserve_kind', 'probe_status_after', 'feedback_qualified',
                                'after_valid', 'native_call_completed'):
                    with self.subTest(weapon_class=weapon_class, index=index, missing=missing):
                        line = insertion(**indexed_insertion_fields(weapon_class, index))
                        line = ';'.join(part for part in line.split(';')
                                        if not part.startswith(missing+'='))
                        report = self.evidence([trace(2), line, trace(3, status=1)])
                        self.assertEqual(report['insertions'][0]['assessment'], 'invalid_family_readback')

    def test_clip_readback_requires_close_and_never_claims_body_cycle(self):
        for weapon_class in ('WeaponPistolSchofield', 'WeaponPistolSchofield_A', 'WeaponPistolSchofield_B'):
            for status in (1, 2, 3):
                for flag in (None, 0, 1, 'true', 'false', 'yes', 2):
                    with self.subTest(weapon_class=weapon_class, status=status, flag=flag):
                        fields = dict(reload_mode='clip', weapon_class=weapon_class, selected_index=-1,
                            loaded_before='2,0', loaded_after='6,0', reserves_before='10,0,0',
                            reserves_after='6,0,0', capacities='6,0', reserve_indices='0,0',
                            probe_status_after=status, feedback_qualified=1, reserve_kind='pistol',
                            ammo_after=6, reserve_after=6, native_body_cycle=flag)
                        if flag is None:
                            del fields['native_body_cycle']
                        report = self.evidence([trace(2), insertion(**fields), trace(3, status=status)])
                        expected = ('clip_readback_reported' if status == 3 and flag in (None, 0)
                                    else 'invalid_family_readback')
                        self.assertEqual(report['insertions'][0]['assessment'], expected)
                        self.assertFalse(report['headset_validated'])

    def test_indexed_cycle_readback_requires_existing_owner_and_frame_correlation(self):
        fields = indexed_insertion_fields('WeaponPistolLemant', 0)
        for lines, manual in (([insertion(**fields)], True),
                              ([trace(2), insertion(**fields), trace(3, player_generation=8)], True),
                              ([trace(2), insertion(**fields), trace(4)], True),
                              ([trace(2), insertion(**fields), trace(3)], False)):
            with self.subTest(lines=lines, manual=manual):
                report = self.evidence(lines, manual=manual)
                self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')
                self.assertEqual(report['summary']['indexed_unit_readbacks_reported'], 0)

    def test_existing_unit_native_body_cycle_trace_correlation_is_preserved(self):
        report = self.evidence([trace(2), insertion(native_body_cycle=1),
            trace(3, status=1, native_body_cycle_after=1, ammo_readback_after=3,
                  pistol_reserve_after=9)])
        self.assertEqual(report['insertions'][0]['assessment'], 'unit_readback_observed')
        self.assertFalse(report['headset_validated'])

    def test_invalid_after_snapshot_cannot_confirm_any_transfer(self):
        report = self.evidence([trace(2), insertion(after_valid=0), trace(3)])
        self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')

    def test_typed_rifle_reserve_is_correlated_and_unknown_or_mixed_pools_reject(self):
        before=dict(reserve_kind_before='rifle',reserve_kind_after='rifle',reserve_count_before=10,reserve_count_after=10,
                    pistol_reserve_before='n/a',pistol_reserve_after='n/a')
        after=dict(before,ammo_readback_after=3,reserve_count_after=9)
        report=self.evidence([trace(2,**before),insertion(reserve_kind='rifle'),trace(3,**after)])
        self.assertEqual(report['insertions'][0]['assessment'],'unit_readback_observed')
        for change in (dict(reserve_kind_after='pistol'),dict(reserve_kind_after='unknown'),dict(reserve_count_after='n/a')):
            report=self.evidence([trace(2,**before),insertion(reserve_kind='rifle'),trace(3,**dict(after,**change))])
            self.assertEqual(report['insertions'][0]['assessment'],'inconclusive')
        report=self.evidence([trace(2,**before),insertion(reserve_kind='unknown'),trace(3,**after)])
        self.assertEqual(report['insertions'][0]['assessment'],'inconclusive')
        report=self.evidence([trace(2,**before),trace(3,**after)])
        self.assertIn('reload_readback_change_without_insertion',[issue['kind'] for issue in report['issues']])

    def test_after_trace_must_still_observe_the_manual_wait_or_close(self):
        for changed in (dict(manual_session_enabled=0), dict(wait_probe_observed=0),
                        dict(status=0), dict(status=1), dict(status=4)):
            with self.subTest(changed=changed):
                report = self.evidence([trace(2), insertion(), trace(3,
                    ammo_readback_after=3, pistol_reserve_after=9, **changed)])
                self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')
                self.assertFalse(report['insertions'][0]['owner_correlated'])
                self.assertEqual(report['summary']['unit_readbacks'], 0)

    def test_last_round_can_be_confirmed_when_native_helper_closes(self):
        report = self.evidence([trace(2), insertion(), trace(3, status=3,
            ammo_readback_after=3, pistol_reserve_after=9)])
        self.assertEqual(report['insertions'][0]['assessment'], 'unit_readback_observed')
        self.assertEqual(report['summary']['issue_count'], 0)
        self.assertFalse(report['headset_validated'])

    def test_owner_change_is_not_correlated_as_a_unit(self):
        report = self.evidence([trace(2), insertion(), trace(3, player_generation=8)])
        self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')

    def test_trace_counters_must_agree_with_insertion_readbacks(self):
        report = self.evidence([trace(2), insertion(), trace(3, ammo_readback_after=5,
                                                               pistol_reserve_after=7)])
        self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')

    def test_regressing_trace_frame_cannot_correlate_an_insertion(self):
        report = self.evidence([trace(99), insertion(), trace(3, ammo_readback_after=3,
                                                                 pistol_reserve_after=9)])
        self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')

    def test_duplicate_insertion_frame_never_claims_two_proven_units(self):
        report = self.evidence([trace(2), insertion(), insertion(), trace(3, ammo_readback_after=3,
                                                                                pistol_reserve_after=9)])
        self.assertEqual(report['summary']['unit_readbacks'], 0)
        self.assertTrue(any(i['kind'] == 'missing_or_repeated_insertion_frame' for i in report['issues']))

    def test_waiting_transfer_without_insertion_is_reported(self):
        report = self.evidence([trace(2), trace(3, ammo_readback_after=3, pistol_reserve_after=9)])
        self.assertTrue(any(i['kind'] == 'reload_readback_change_without_insertion' for i in report['issues']))

    def test_uncorrelated_accepted_event_cannot_hide_waiting_transfer(self):
        report = self.evidence([trace(2), insertion(weapon_id=99), trace(3, ammo_readback_after=3,
                                                                                  pistol_reserve_after=9)])
        self.assertEqual(report['insertions'][0]['assessment'], 'inconclusive')
        self.assertTrue(any(i['kind'] == 'reload_readback_change_without_insertion' for i in report['issues']))

    def test_transfer_during_native_closing_is_reported(self):
        for preceding_status in (2, 3):
            with self.subTest(preceding_status=preceding_status):
                report = self.evidence([trace(2, status=preceding_status), trace(3, status=3,
                    wait_probe_status_before=preceding_status, ammo_readback_after=3,
                    pistol_reserve_after=9)])
                self.assertTrue(any(i['kind'] == 'reload_readback_change_without_insertion' for i in report['issues']))

    def test_cleared_readback_does_not_claim_a_reload_transfer(self):
        report = self.evidence([trace(2), trace(3, status=4, wait_probe_status_before=2,
                                             ammo_readback_after=3, pistol_reserve_after=9)])
        self.assertEqual(report['summary']['issue_count'], 0)
        self.assertEqual(report['summary']['unit_readbacks'], 0)

    def test_end_before_start_is_rejected(self):
        self.evidence([])
        log = (self.root / 'runtime/cojvr.log').read_text()
        start, end = log.splitlines()
        self.rewrite('runtime/cojvr.log', end + '\n' + start + '\n')
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_deployment_check_must_cover_the_run_artifacts(self):
        self.evidence([])
        manifest = json.loads((self.root / 'evidence-manifest.json').read_text())
        manifest['deploymentChecks'][0]['destination'] = 'unrelated.bin'
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_build_manifest_hash_and_id_must_match_run(self):
        self.evidence([])
        (self.root / 'build-manifest.json').write_text(json.dumps(dict(manifestId='c'*64)))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_build_identity_cannot_pass_with_a_consistent_wrong_hash(self):
        self.evidence([])
        data = json.dumps(dict(manifestId='c'*64)).encode()
        (self.root / 'build-manifest.json').write_bytes(data)
        run = json.loads((self.root / 'run-manifest.json').read_text())
        run['buildManifestSha256'] = hashlib.sha256(data).hexdigest()
        self.rewrite('run-manifest.json', json.dumps(run))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_duplicate_missing_or_hashless_deployment_checks_are_rejected(self):
        for change in ('duplicate', 'missing', 'hashless', 'wrong_hash'):
            with self.subTest(change=change):
                self.evidence([])
                manifest = json.loads((self.root / 'evidence-manifest.json').read_text())
                if change == 'duplicate':
                    manifest['deploymentChecks'] *= 2
                elif change == 'missing':
                    manifest['deploymentChecks'] = []
                elif change == 'hashless':
                    del manifest['deploymentChecks'][0]['actualSha256']
                else:
                    manifest['deploymentChecks'][0]['actualSha256'] = 'c'*64
                (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest))
                with self.assertRaises(ValueError):
                    analysis.analyze_evidence(self.root)

    def test_incomplete_runtime_remains_incomplete(self):
        report = self.evidence([trace(2)], ended=False)
        self.assertFalse(report['provenance']['runtime_complete'])
        self.assertFalse(report['headset_validated'])

    def test_cli_is_read_only_and_refuses_overwrite_or_evidence_output(self):
        self.evidence([])
        original = {p.relative_to(self.root): p.read_bytes() for p in self.root.rglob('*') if p.is_file()}
        output = Path(self.temp.name) / 'analysis.json'
        command = [sys.executable, str(TOOL), str(self.root), '--output']
        first = subprocess.run([*command, str(output)], capture_output=True, text=True)
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertFalse(json.loads(output.read_text())['headset_validated'])
        written = output.read_bytes()
        for destination in (output, self.root / 'forbidden.json'):
            result = subprocess.run([*command, str(destination)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 2, result.stderr)
        self.assertEqual(output.read_bytes(), written)
        self.assertEqual(original, {p.relative_to(self.root): p.read_bytes() for p in self.root.rglob('*') if p.is_file()})

    def test_gate_metrics_do_not_confuse_world_motion_with_opening(self):
        base = dict(manual_session=1, frame_sequence=3, hand=0, model='peacemaker',
                    drum='0,0,0', gate='0,2,0', drum_up='0,1,0', inward='0,0,1',
                    gate_up='0,1,0', gate_forward='0,0,1')
        moved = dict(base, frame_sequence=4, drum='10,20,30', gate='8,20,30',
                     drum_up='-1,0,0', gate_up='-1,0,0')
        report = self.evidence([trace(2), event('manual_reload_geometry', **base),
                               event('manual_reload_geometry', **moved)])
        rows = report['mechanical_observations']
        for key in ('gate_drum_distance_cm', 'gate_drum_up_cosine', 'gate_drum_forward_cosine'):
            self.assertAlmostEqual(rows[0][key], rows[1][key])
        self.assertFalse(any(r['gate_open_confirmed'] for r in rows))

    def test_geometry_needs_the_same_trace_frame_and_armed_hand(self):
        geometry = dict(manual_session=1, model='peacemaker', drum='0,0,0',
                        gate='0,2,0', drum_up='0,1,0', gate_up='0,1,0',
                        inward='0,0,1', gate_forward='0,0,1')
        report = self.evidence([
            trace(2, armed_hand=0),
            event('manual_reload_geometry', frame_sequence=2, hand=1, **geometry),
            event('manual_reload_geometry', frame_sequence=3, hand=0, **geometry),
            trace(4, armed_hand=0),
            event('manual_reload_geometry', frame_sequence=4, hand=0, **geometry),
        ])
        wrong, stale, matched = report['mechanical_observations']
        self.assertEqual(wrong['trace_correlation'], 'other_hand')
        self.assertIsNone(wrong['latest_probe_status'])
        self.assertEqual(stale['trace_correlation'], 'missing_same_frame_trace')
        self.assertIsNone(stale['latest_probe_status'])
        self.assertEqual(matched['trace_correlation'], 'same_frame_armed_hand')
        self.assertEqual(matched['latest_probe_status'], 2)
        self.assertEqual(report['summary']['correlated_mechanical_samples'], 1)

    def test_native_parenthesized_vectors_produce_mechanical_metrics(self):
        report = self.evidence([trace(2), event('manual_reload_geometry',
            manual_session=1, frame_sequence=2, hand=0, model='peacemaker',
            drum='(10.000000,20.000000,30.000000)',
            gate='(10.000000,22.000000,30.000000)',
            drum_up='(0.000000,1.000000,0.000000)',
            gate_up='(0.000000,1.000000,0.000000)',
            inward='(0.000000,0.000000,1.000000)',
            gate_forward='(0.000000,0.000000,1.000000)')])
        row = report['mechanical_observations'][0]
        self.assertEqual(report['summary']['issue_count'], 0)
        self.assertAlmostEqual(row['gate_drum_distance_cm'], 2)
        self.assertAlmostEqual(row['gate_drum_up_cosine'], 1)
        self.assertAlmostEqual(row['gate_drum_forward_cosine'], 1)
        self.assertFalse(row['gate_open_confirmed'])

    def test_schofield_empty_mask_is_aggregate_presentation(self):
        fields = dict(manual_session=1, frame_sequence=2, hand=0, model='schofield',
                      source='post_overlay', drum='0,0,0', gate='0,2,0', drum_up='0,1,0',
                      gate_up='0,1,0', inward='0,0,1', gate_forward='0,0,1',
                      root='0,0,0', root_up='0,1,0', root_forward='0,0,1',
                      barrel='0,0,0', barrel_up='0,1,0', barrel_forward='0,0,1',
                      schofield_loaded=4, schofield_display_empty_mask=3)
        for i in range(6):
            fields[f'mouth{i}'] = f'{i},2,-1.88'
        report = self.evidence([trace(2), event('manual_reload_geometry', **fields)])
        row = report['mechanical_observations'][0]
        self.assertEqual(row['schofield_presentation']['empty_mouths'], [0, 1])
        self.assertFalse(row['chamber_occupancy_observed'])
        for bad in (dict(schofield_display_empty_mask=5), dict(source='pre_native'),
                    dict(model='frontier'), dict(mouth2='0,0,nan')):
            report = self.evidence([trace(2), event('manual_reload_geometry', **(fields | bad))])
            self.assertTrue(any(i['kind'] == 'invalid_mechanical_geometry' for i in report['issues']))

    def test_malformed_native_vector_delimiters_remain_invalid(self):
        for gate in ('(0,2,0', '0,2,0)', '((0,2,0))', '(0,2)', '(0,nan,0)'):
            with self.subTest(gate=gate):
                report = self.evidence([trace(2), event('manual_reload_geometry',
                    manual_session=1, frame_sequence=2, hand=0, model='peacemaker',
                    drum='(0,0,0)', gate=gate, drum_up='(0,1,0)',
                    gate_up='(0,1,0)', inward='(0,0,1)', gate_forward='(0,0,1)')])
                self.assertTrue(any(i['kind'] == 'invalid_mechanical_geometry'
                                    for i in report['issues']))

    def test_mechanical_baseline_tracks_same_owner_only(self):
        def geometry(frame, gate, up='0,1,0'):
            return event('manual_reload_geometry', frame_sequence=frame, hand=0,
                         manual_session=1, model='peacemaker', drum='0,0,0',
                         gate=f'0,{gate},0', drum_up='0,1,0', gate_up=up,
                         inward='0,0,1', gate_forward='0,0,1')
        report = self.evidence([
            trace(2), geometry(2, 2),
            trace(3), geometry(3, 3, '1,0,0'),
            trace(4, player_generation=8), geometry(4, 10),
        ])
        start, shifted, replaced = report['mechanical_observations']
        self.assertAlmostEqual(start['gate_drum_distance_change_from_first_cm'], 0)
        self.assertAlmostEqual(shifted['gate_drum_distance_change_from_first_cm'], 1)
        self.assertAlmostEqual(shifted['gate_drum_up_cosine_change_from_first'], -1)
        self.assertAlmostEqual(replaced['gate_drum_distance_change_from_first_cm'], 0)
        self.assertEqual(report['summary']['correlated_mechanical_samples'], 3)
        self.assertFalse(any(row['gate_open_confirmed'] for row in report['mechanical_observations']))

    def test_ready_reference_compares_native_wait_without_claiming_clearance(self):
        def geometry(frame, gate_up, **extra):
            fields = dict(frame_sequence=frame, hand=0, manual_session=1,
                          model='peacemaker', source='pre_native', root='0,0,0',
                          root_up='0,1,0', root_forward='0,0,1', barrel='0,0,1',
                          barrel_up='0,1,0', barrel_forward='0,0,1', drum='0,0,0',
                          drum_up='0,1,0', inward='0,0,1', gate='0,2,0',
                          gate_up=gate_up, gate_forward='0,0,1')
            fields.update(extra)
            return event('manual_reload_geometry', **fields)

        ready = geometry(1, '0,1,0', manual_session=0, reference_pose=1,
                         phase='ready', native_status=0, native_observation_valid=1,
                         native_probe_valid=1, native_reloading=0, context_allowed=1,
                         player_generation=7, native_context=5, weapon_id=42, armed_hand=0)
        waiting = geometry(2, '1,0,0')
        overlay = geometry(2, '1,0,0', source='post_overlay')
        report = self.evidence([ready, trace(2), waiting, overlay])
        ref, movement, after_overlay = report['mechanical_observations']
        self.assertTrue(ref['ready_reference_eligible'])
        self.assertFalse(ref['native_motion_evidence_eligible'])
        self.assertTrue(movement['ready_reference_available'])
        self.assertAlmostEqual(movement['gate_root_up_cosine_change_from_ready'], -1)
        self.assertFalse(after_overlay['ready_reference_available'])
        self.assertFalse(any(row['gate_open_confirmed'] for row in report['mechanical_observations']))

    def test_relative_orientation_ignores_global_weapon_motion(self):
        def geometry(frame, **extra):
            fields = dict(frame_sequence=frame, hand=0, model='peacemaker',
                          source='pre_native', manual_session=1, root='0,0,0',
                          root_up='0,1,0', root_forward='0,0,1',
                          barrel='0,0,1', barrel_up='0,1,0', barrel_forward='0,0,1',
                          drum='0,0,0', drum_up='0,1,0', inward='0,0,1',
                          gate='0,2,0', gate_up='0,1,0', gate_forward='0,0,1')
            fields.update(extra)
            return event('manual_reload_geometry', **fields)

        ready = geometry(1, manual_session=0, reference_pose=1, phase='ready',
                         native_status=0, native_observation_valid=1,
                         native_probe_valid=1, native_reloading=0, context_allowed=1,
                         player_generation=7, native_context=5, weapon_id=42, armed_hand=0)
        # Translate the entire gun and rotate it by +90 degrees around world Y.
        moved = geometry(2, root='10,20,30', root_forward='1,0,0',
                         barrel='11,20,30', barrel_forward='1,0,0',
                         gate='10,22,30', gate_forward='1,0,0',
                         drum='10,20,30', inward='1,0,0')
        report = self.evidence([ready, trace(2), moved])
        row = report['mechanical_observations'][1]
        self.assertTrue(row['ready_reference_available'])
        for part in ('gate', 'drum'):
            for anchor in ('root', 'barrel'):
                self.assertAlmostEqual(row[f'{part}_{anchor}_rotation_from_ready_deg'], 0, places=4)
                self.assertAlmostEqual(row[f'{part}_{anchor}_translation_from_ready_cm'], 0, places=4)
        self.assertFalse(row['gate_open_confirmed'])

    def test_ready_rotation_measure_is_component_specific(self):
        fields = dict(frame_sequence=1, hand=0, model='peacemaker', source='pre_native',
                      manual_session=0, reference_pose=1, phase='ready', native_status=0,
                      native_observation_valid=1, native_probe_valid=1, native_reloading=0,
                      context_allowed=1, player_generation=7, native_context=5,
                      weapon_id=42, armed_hand=0, root='0,0,0', root_up='0,1,0',
                      root_forward='0,0,1', barrel='0,0,1', barrel_up='0,1,0',
                      barrel_forward='0,0,1', gate='0,2,0', gate_up='0,1,0',
                      gate_forward='0,0,1', drum='0,0,0', drum_up='0,1,0',
                      inward='0,0,1')
        gate_turn = dict(fields, frame_sequence=2, manual_session=1, reference_pose=0,
                         gate_up='0,0,1', gate_forward='0,-1,0')
        drum_turn = dict(fields, frame_sequence=3, manual_session=1, reference_pose=0,
                         drum_up='1,0,0')
        report = self.evidence([event('manual_reload_geometry', **fields),
                                trace(2), event('manual_reload_geometry', **gate_turn),
                                trace(3), event('manual_reload_geometry', **drum_turn)])
        gate_row, drum_row = report['mechanical_observations'][1:]
        for anchor in ('root', 'barrel'):
            self.assertAlmostEqual(gate_row[f'gate_{anchor}_rotation_from_ready_deg'], 90, places=4)
            self.assertAlmostEqual(gate_row[f'drum_{anchor}_rotation_from_ready_deg'], 0, places=4)
            self.assertAlmostEqual(drum_row[f'gate_{anchor}_rotation_from_ready_deg'], 0, places=4)
            self.assertAlmostEqual(drum_row[f'drum_{anchor}_rotation_from_ready_deg'], 90, places=4)
        self.assertFalse(any(row['gate_open_confirmed'] for row in report['mechanical_observations']))

    def test_ready_reference_requires_exact_owner_phase_and_native_readback(self):
        source = dict(frame_sequence=1, hand=0, manual_session=0,
                      reference_pose=1, phase='ready', native_status=4,
                      native_observation_valid=1, native_probe_valid=1, native_reloading=0,
                      context_allowed=1, player_generation=7,
                      native_context=5, weapon_id=42, model='peacemaker',
                      source='pre_native', root='0,0,0', root_up='0,1,0',
                      root_forward='0,0,1', barrel='0,0,1', barrel_up='0,1,0',
                      barrel_forward='0,0,1', drum='0,0,0', drum_up='0,1,0',
                      inward='0,0,1', gate='0,2,0', gate_up='0,1,0',
                      gate_forward='0,0,1')
        for changes in (dict(native_status=2), dict(native_reloading=1), dict(source='post_overlay'),
                        dict(native_probe_valid=0), dict(phase='manual_load'),
                        dict(weapon_id=0), dict(reference_pose=0),
                        dict(armed_hand=1)):
            with self.subTest(changes=changes):
                fields=dict(source, armed_hand=0, **changes) if 'armed_hand' not in changes else dict(source, **changes)
                report=self.evidence([event('manual_reload_geometry', **fields),
                                      trace(2), event('manual_reload_geometry',
                                          **dict(source, frame_sequence=2, manual_session=1,
                                                 reference_pose=0, phase='manual_load'))])
                self.assertFalse(any(r['ready_reference_eligible'] for r in report['mechanical_observations']))
                self.assertFalse(any(r['ready_reference_available'] for r in report['mechanical_observations']))

    def test_ready_reference_does_not_cross_weapon_owner_or_model(self):
        common = dict(hand=0, model='peacemaker', source='pre_native', root='0,0,0',
                      root_up='0,1,0', root_forward='0,0,1', barrel='0,0,1',
                      barrel_up='0,1,0', barrel_forward='0,0,1', drum='0,0,0',
                      drum_up='0,1,0', inward='0,0,1', gate='0,2,0',
                      gate_up='0,1,0', gate_forward='0,0,1')
        ready = dict(common, frame_sequence=1, manual_session=0, reference_pose=1,
                     phase='ready', native_status=0, native_observation_valid=1,
                     native_probe_valid=1, native_reloading=0, context_allowed=1,
                     player_generation=7, native_context=5, weapon_id=42, armed_hand=0)
        waiting = dict(common, frame_sequence=2, manual_session=1)
        report = self.evidence([event('manual_reload_geometry', **ready),
            trace(2, weapon_id=43), event('manual_reload_geometry', **waiting),
            trace(3, weapon_id=42, armed_hand=1),
            event('manual_reload_geometry', **dict(waiting, frame_sequence=3, hand=1)),
            trace(4), event('manual_reload_geometry', **dict(waiting, frame_sequence=4, model='frontier'))])
        self.assertEqual(report['summary']['ready_reference_samples'], 1)
        self.assertEqual(report['summary']['ready_comparisons'], 0)

    def test_nonfinite_computed_geometry_is_rejected(self):
        report = self.evidence([event('manual_reload_geometry', manual_session=1,
                                     drum='1e308,0,0', gate='-1e308,0,0', drum_up='0,1,0',
                                     inward='0,0,1', gate_up='0,1,0', gate_forward='0,0,1')])
        self.assertTrue(any(i['kind'] == 'invalid_mechanical_geometry' for i in report['issues']))
        json.dumps(report, allow_nan=False)

    def test_unchanged_rejection_is_distinct_from_acceptance(self):
        report = self.evidence([trace(2), insertion(result='rejected', ammo_after=2, reserve_after=10), trace(3)])
        self.assertEqual(report['insertions'][0]['assessment'], 'no_transfer_readback_observed')

    def test_tampered_log_is_rejected(self):
        self.evidence([])
        (self.root / 'runtime/cojvr.log').write_text('tampered', encoding='utf-8')
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_manifest_path_escape_is_rejected(self):
        self.evidence([])
        manifest = json.loads((self.root / 'evidence-manifest.json').read_text())
        manifest['files'][0]['path'] = '../outside.json'
        (self.root / 'evidence-manifest.json').write_text(json.dumps(manifest))
        with self.assertRaises(ValueError):
            analysis.analyze_evidence(self.root)

    def test_legacy_probe_is_not_a_persistent_session(self):
        report = self.evidence([trace(2, manual_session_enabled=0)], manual=False)
        self.assertFalse(report['manual_candidate'])
        self.assertEqual(report['summary']['accepted_insertions'], 0)


if __name__ == '__main__':
    unittest.main()
