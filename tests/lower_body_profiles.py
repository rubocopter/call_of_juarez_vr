"""Synthetic profile tests plus opt-in read-only original archive checks."""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import io
import math
import struct
import sys
import tempfile
import unittest
import zipfile

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
sys.path.insert(0, str(ROOT/'tests'))

ORIGINAL = None
NAMES = ('Bip01', 'Bip01 Pelvis', 'Bip01 L Thigh', 'Bip01 L Calf', 'Bip01 L Foot',
         'Bip01 L Toe0', 'Bip01 R Thigh', 'Bip01 R Calf', 'Bip01 R Foot', 'Bip01 R Toe0')
INDICES = {'Ray': (0, 2, 3, 4, 5, 6, 9, 10, 11, 12), 'Billy': (3, 5, 6, 7, 8, 9, 11, 12, 13, 14)}
PARENTS = (None, 0, 1, 2, 3, 4, 1, 6, 7, 8)


def mesh_fixture(model='Ray'):
    indices = INDICES[model]
    data = bytearray(24)
    for index in range(max(indices)+1):
        record = bytearray(256)
        struct.pack_into('<4I', record, 0, 1, 0, 256, 240)
        struct.pack_into('<I', record, 16, 8)
        role = indices.index(index) if index in indices else None
        name = NAMES[role] if role is not None else f'Unused{index}'
        record[20:52] = name.encode().ljust(32, b'\0')
        parent = PARENTS[role] if role is not None else None
        struct.pack_into('<H', record, 84, indices[parent] if parent is not None else 65535)
        matrix = (1., 0., 0., 0., 0., 1., 0., 0., 0., 0., 1., 0., 0., float(index), 0., 1.)
        struct.pack_into('<16f', record, 92, *matrix)
        data.extend(record)
    struct.pack_into('<6I', data, 0, 0x48534d, 0, len(data), 8, max(indices)+1, 0)
    return bytes(data)


class ProfileTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if importlib.util.find_spec('coj_lower_body_profiles'):
            import coj_lower_body_profiles
            cls.api = coj_lower_body_profiles

    def setUp(self):
        self.assertTrue(hasattr(self, 'api'), 'original lower-body profiles are missing')

    def test_exact_model_chains_have_distinct_indices_and_bind_identity(self):
        chains = [self.api.parse_bind_chain(mesh_fixture(model), model) for model in ('Ray', 'Billy')]
        for chain in chains:
            self.assertEqual(tuple(n.name for n in chain.nodes), NAMES)
            self.assertEqual(tuple(n.mesh_index for n in chain.nodes), INDICES[chain.model])
            self.assertEqual(chain.sha256, hashlib.sha256(mesh_fixture(chain.model)).hexdigest())
        self.assertNotEqual(chains[0].sha256, chains[1].sha256)

    def test_bind_recomposition_and_explicit_pelvis_anchor(self):
        from coj_animation_channels import Pose
        chain = self.api.parse_bind_chain(mesh_fixture(), 'Ray')
        # Sampled local leg matrices supplied explicitly; no implicit bind pose
        # substitution is allowed for a missing authored leg channel.
        locals_ = {name: Pose((1., 0., 0.), (0., 0., 0., 1.)).matrix() for name in NAMES[2:]}
        anchor = Pose((10., 20., 30.), (0., 0., math.sqrt(.5), math.sqrt(.5))).matrix()
        rows = self.api.recompose_legs(chain, locals_, anchor)
        self.assertEqual(len(rows), 8)
        self.assertAlmostEqual(rows[0]['world_matrix'][13], 19.)
        self.assertAlmostEqual(rows[3]['world_matrix'][13], 16.)
        self.assertAlmostEqual(rows[4]['world_matrix'][13], 19.)
        self.assertEqual(rows[0]['mesh_index'], 3)
        self.assertEqual(rows[0]['parent_index'], 2)
        self.assertEqual(rows[0]['local_matrix'], locals_[NAMES[2]])
        with self.assertRaises(ValueError):
            self.api.recompose_legs(chain, {NAMES[2]: locals_[NAMES[2]]}, anchor)
        with self.assertRaises(ValueError):
            self.api.recompose_legs(chain, dict(locals_, Head=anchor), anchor)

    def test_mesh_malformed_parent_cycle_basis_and_class_reject(self):
        data = mesh_fixture()
        mutations = [(0, '<I', 0), (16, '<I', 1000), (24+16, '<I', 9),
                     (24+2*256+84, '<H', 2), (24+3*256+84, '<H', 9),
                     (24+3*256+92, '<f', float('nan')),
                     (24+3*256+92, '<f', -1.)]
        for offset, fmt, value in mutations:
            bad = bytearray(data)
            struct.pack_into(fmt, bad, offset, value)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                self.api.parse_bind_chain(bytes(bad), 'Ray')
        for bad in (data[:10], data[:-1], data+b'x'):
            with self.assertRaises(ValueError):
                self.api.parse_bind_chain(bad, 'Ray')
        with self.assertRaises(ValueError):
            self.api.parse_bind_chain(data, 'Unknown')
        with self.assertRaises(ValueError):
            self.api.parse_bind_chain(b'x'*(self.api.MAX_MEMBER_BYTES+1), 'Ray')

    def test_original_archive_is_not_caller_hash_overrideable(self):
        with tempfile.TemporaryDirectory() as directory:
            archive = Path(directory)/'Data0.pak'
            archive.write_bytes(b'not an original archive')
            with self.assertRaisesRegex(ValueError, 'SHA-256'):
                self.api.sample_original(archive, 'Ray', 'Unarmed_WalkForward', 9.25)
            for model, track, frame in (('Unknown', 'Unarmed_Stand', 0),
                                        ('Ray', '../foreign', 0),
                                        ('Ray', 'Unarmed_RotateLeft', 0),
                                        ('Ray', 'Unarmed_WalkForward', 38),
                                        ('Ray', 'Unarmed_Stand', float('nan'))):
                with self.assertRaises(ValueError):
                    self.api.sample_original(archive, model, track, frame)

    def test_bounded_member_reads_reject_unknown_payload_and_oversize(self):
        payload = b'tiny synthetic resource'
        digest = hashlib.sha256(payload).hexdigest()
        stream = io.BytesIO()
        with zipfile.ZipFile(stream, 'w', compression=zipfile.ZIP_DEFLATED) as archive:
            archive.writestr('fixture', payload)
        stream.seek(0)
        with zipfile.ZipFile(stream) as archive:
            data, source = self.api._read(archive, 'fixture', digest)
            self.assertEqual(data, payload)
            self.assertEqual(source['size'], len(payload))
            with self.assertRaises(ValueError):
                self.api._read(archive, 'fixture', '0'*64)
            with self.assertRaises(ValueError):
                self.api._read(archive, 'fixture', digest, limit=4)

    def test_track_domains_keep_backward_step_end_and_exclude_commented_turns(self):
        self.assertEqual(self.api.TRACKS['Unarmed_StepLEnd'].frames, (25, 7))
        self.assertEqual(self.api.TRACKS['Unarmed_StepRLoop'].frames, (25, 26))
        self.assertEqual(self.api.TRACKS['Unarmed_WalkForward'].parameter_semantics,
                         'movement_distance_cm_per_cycle')
        self.assertNotIn('Unarmed_RotateLeft', self.api.TRACKS)
        text = self.api._script(b'// SeqTrack("bad")\r\r\n/* SeqTrack("bad2") */\r\r\nSeqTrack("good")')
        self.assertNotIn('bad', text)
        self.assertEqual(text.count('\n'), 2)

    def test_walk_distance_uses_authored_length_and_wraps_in_the_selected_direction(self):
        for direction in ('Forward', 'Backward', 'Left', 'Right'):
            track = 'Unarmed_Walk' + direction
            spec = self.api.TRACKS[track]
            for cycles, phase in ((0., 0.), (.25, .25), (1., 0.), (2.75, .75)):
                with self.subTest(track=track, cycles=cycles):
                    actual_phase, frame = self.api.walk_cycle_frame(track, spec.parameter*cycles)
                    self.assertAlmostEqual(actual_phase, phase)
                    self.assertAlmostEqual(frame, spec.frames[0] + phase*(spec.frames[1]-spec.frames[0]))

    def test_walk_distance_rejects_non_cycles_and_invalid_measurements(self):
        for track in ('Unarmed_Stand', 'Unarmed_StepLEnd', 'Unarmed_RotateLeft', 'unknown'):
            with self.subTest(track=track), self.assertRaisesRegex(ValueError, 'distance-normalized'):
                self.api.walk_cycle_frame(track, 0.)
        for distance in (True, -0.01, float('nan'), float('inf'), '10'):
            with self.subTest(distance=distance), self.assertRaisesRegex(ValueError, 'distance'):
                self.api.walk_cycle_frame('Unarmed_WalkForward', distance)

    def test_walk_distance_rounding_at_wrap_preserves_neighbouring_phases(self):
        track = 'Unarmed_WalkLeft'
        period = self.api.TRACKS[track].parameter
        wrap = 3*period
        for distance in (wrap, 1353.075):
            self.assertEqual(self.api.walk_cycle_frame(track, distance), (0., 0.))
        margin = 4*math.ulp(wrap)
        self.assertGreater(self.api.walk_cycle_frame(track, wrap-margin)[0], .99)
        self.assertLess(self.api.walk_cycle_frame(track, wrap+margin)[0], .01)
        large = 2.**60
        self.assertAlmostEqual(self.api.walk_cycle_frame(track, large)[0], math.fmod(large, period)/period)

    def test_original_profiles(self):
        if not ORIGINAL:
            self.skipTest('explicit --data0-pak original required')
        for model in ('Ray', 'Billy'):
            for track, spec in self.api.TRACKS.items():
                with self.subTest(model=model, track=track):
                    report = self.api.sample_original(ORIGINAL, model, track, sum(spec.frames)/2)
                    self.assertEqual(report['model'], model)
                    self.assertEqual(report['mode'], 'offline_event_free_sample')
                    self.assertFalse(report['runtime_writer_implemented'])
                    self.assertEqual(len(report['legs']), 8)
                    self.assertEqual(report['clip']['source']['sha256'], spec.sha256)
                    self.assertEqual(report['binding']['mesh']['sha256'], self.api.MESH_HASHES[model])
                    self.assertEqual(report['anchor']['kind'], 'original_bind_pelvis_world')
                    self.assertEqual(len(report['pose_sha256']), 64)
                    self.assertTrue(all(len(row['local_matrix_sha256']) == 64 for row in report['legs']))

    def test_batch_sampling_rejects_empty_oversize_and_invalid_frames_before_io(self):
        for frames in ([], [0.] * 65, [0., float('nan')], [0., 38.]):
            with self.subTest(frames=frames), self.assertRaises(ValueError):
                self.api.sample_original_frames('missing.pak', 'Billy', 'Unarmed_WalkForward', frames)
        for batches in ([], [[0.]] * 18, [[0.], []], [[0.], [38.]]):
            with self.subTest(batches=batches), self.assertRaises(ValueError):
                self.api.sample_original_frame_batches('missing.pak', 'Billy', 'Unarmed_WalkForward', batches)

    def test_direction_transition_measures_same_phase_and_best_sample(self):
        from coj_animation_channels import Pose
        def pose(x, quaternion=(0., 0., 0., 1.)):
            matrix = Pose((x, 0., 0.), quaternion).matrix()
            return {'legs': [{'name': name, 'world_matrix': matrix} for name in NAMES[2:]]}
        from coj_walk_transitions import compare_cycles
        source = [pose(0.), pose(10.), pose(20.), pose(30.)]
        target = [pose(20.), pose(30.), pose(0.), pose(10.)]
        rows = compare_cycles(source, target)
        self.assertEqual(len(rows), 4)
        self.assertEqual([row['best_position_phase'] for row in rows], [.5, .75, 0., .25])
        self.assertEqual(rows[0]['same_phase']['position_rms_cm'], 20.)
        self.assertEqual(rows[0]['best_position']['position_rms_cm'], 0.)
        self.assertEqual(rows[0]['best_position']['rotation_rms_deg'], 0.)
        with self.assertRaises(ValueError):
            compare_cycles(source, target[:-1])
        with self.assertRaises(ValueError):
            compare_cycles(source, [dict(legs=[])] * 4)

    def test_original_batch_preserves_single_sample_identity(self):
        if not ORIGINAL:
            self.skipTest('explicit --data0-pak original required')
        for model in ('Ray', 'Billy'):
            frames = [0., 9.25, 37.]
            batch = self.api.sample_original_frames(ORIGINAL, model, 'Unarmed_WalkForward', frames)
            self.assertEqual(batch, [self.api.sample_original(ORIGINAL, model, 'Unarmed_WalkForward', frame)
                                     for frame in frames])

    def test_distance_transition_samples_each_track_in_its_own_distance_domain(self):
        from coj_walk_transitions import distance_frame_batches
        count, steps = 16, 4
        for direction in ('Forward', 'Left'):
            track = 'Unarmed_Walk' + direction
            spec = self.api.TRACKS[track]
            stride = spec.parameter / count
            batches = distance_frame_batches(track, count, steps, stride)
            self.assertEqual(len(batches), steps + 1)
            for step, batch in enumerate(batches):
                self.assertEqual(len(batch), count)
                for i, frame in enumerate(batch):
                    self.assertAlmostEqual(frame, spec.frames[1] * ((i + step) % count) / count)

        forward = distance_frame_batches('Unarmed_WalkForward', count, steps, 10.)
        lateral = distance_frame_batches('Unarmed_WalkLeft', count, steps, 10.)
        self.assertAlmostEqual(forward[1][0] / 37, 10. / 234.475)
        self.assertAlmostEqual(lateral[1][0] / 50, 10. / 451.025)
        self.assertGreater(forward[1][0] / 37, lateral[1][0] / 50)
        for bad_step in (0., -1., float('inf'), float('nan'), True, 80.):
            with self.assertRaises(ValueError):
                distance_frame_batches('Unarmed_WalkForward', count, steps, bad_step)
        with self.assertRaises(ValueError):
            distance_frame_batches('Unarmed_WalkForward', 32, 17, 1.)

    def test_transition_reports_distal_discontinuity_separately(self):
        from coj_animation_channels import Pose
        from coj_walk_transitions import compare_cycles

        def pose(distal_offset):
            return {'legs': [{'name': name, 'world_matrix': Pose(
                (distal_offset if name == 'Bip01 L Toe0' else 0., 0., 0.),
                (0., 0., 0., 1.)).matrix()} for name in NAMES[2:]]}

        rows = compare_cycles([pose(0.)]*4, [pose(16.)]*4)
        self.assertAlmostEqual(rows[0]['same_phase']['position_rms_cm'], 16./math.sqrt(8.))
        self.assertEqual(rows[0]['same_phase']['distal_position_max_cm'], 16.)
        self.assertEqual(rows[0]['same_phase']['distal_rotation_max_deg'], 0.)
        self.assertEqual(rows[0]['same_phase']['left_distal_position_max_cm'], 16.)
        self.assertEqual(rows[0]['same_phase']['right_distal_position_max_cm'], 0.)
        rotated = pose(0.)
        rotated['legs'][0]['world_matrix'] = Pose(
            (0., 0., 0.), (0., 0., 1., 0.)).matrix()
        rotated['legs'][3]['world_matrix'] = Pose(
            (0., 0., 0.), (0., 0., math.sqrt(.5), math.sqrt(.5))).matrix()
        rotation = compare_cycles([pose(0.)]*4, [rotated]*4)[0]['same_phase']
        self.assertAlmostEqual(rotation['rotation_max_deg'], 180.)
        self.assertAlmostEqual(rotation['distal_rotation_max_deg'], 90.)
        self.assertAlmostEqual(rotation['left_distal_rotation_max_deg'], 90.)
        self.assertEqual(rotation['right_distal_rotation_max_deg'], 0.)
        invalid = pose(0.)
        invalid['legs'][2], invalid['legs'][3] = invalid['legs'][3], invalid['legs'][2]
        with self.assertRaises(ValueError):
            compare_cycles([invalid]*4, [invalid]*4)

    def test_direction_cycle_reports_each_foot_phase_step_including_wrap(self):
        from coj_animation_channels import Pose
        from coj_walk_transitions import distal_phase_steps

        def pose(left, right):
            return {'legs': [{'name': name, 'world_matrix': Pose(
                (left if ' L ' in name else right, 0., 0.),
                (0., 0., 0., 1.)).matrix()} for name in NAMES[2:]]}

        cycle = [pose(0., 2.), pose(0., 3.), pose(5., 3.), pose(5., 3.)]
        rows = distal_phase_steps(cycle)
        self.assertEqual([row['phase'] for row in rows], [0., .25, .5, .75])
        self.assertEqual([row['next_phase'] for row in rows], [.25, .5, .75, 0.])
        self.assertEqual([row['left_distal_position_max_cm'] for row in rows], [0., 5., 0., 5.])
        self.assertEqual([row['right_distal_position_max_cm'] for row in rows], [1., 0., 0., 1.])
        self.assertTrue(all('contact' not in row for row in rows))

    def test_original_distance_transition_report_uses_both_advancing_tracks(self):
        if not ORIGINAL:
            self.skipTest('explicit --data0-pak original required')
        from coj_walk_transitions import analyze, blend_leg_frames
        count, steps, stride = 4, 2, 10.
        report = analyze(ORIGINAL, 'Ray', count, steps, distance_step_cm=stride,
                         reversal_phase_search=True)
        self.assertEqual(len(report['transitions']), 12)
        for transition in report['transitions']:
            reversal = {transition['source'], transition['target']} == {'Forward', 'Backward'}
            self.assertEqual('reversal_phase_search' in transition, reversal)
            if reversal:
                for path in ('blended', 'abrupt'):
                    optimized = transition['reversal_phase_search']['worst_step'][path]
                    self.assertLessEqual(optimized['distal_position_max_cm'],
                                         transition['worst_step'][path]['distal_position_max_cm'])
        source = report['tracks']['Forward']
        target = report['tracks']['Left']
        self.assertEqual(source['distance_cm_per_cycle'], 234.475)
        self.assertEqual(target['distance_cm_per_cycle'], 451.025)
        row = next(row for row in report['transitions']
                   if (row['source'], row['target']) == ('Forward', 'Left'))['blend_samples'][0]

        def sample(direction, phase, distance):
            track = 'Unarmed_Walk' + direction
            return self.api.sample_original_distance(ORIGINAL, 'Ray', track,
                                                     phase * self.api.TRACKS[track].parameter + distance)

        def worlds(pose):
            return tuple(leg['world_matrix'] for leg in pose['legs'])

        def rms(a, b):
            return math.sqrt(sum(math.dist(x[12:15], y[12:15])**2 for x, y in zip(a, b)) / len(a))

        start = worlds(sample('Forward', 0., 0.))
        end = worlds(sample('Left', row['target_phase'], 2 * stride))
        target_first = sample('Left', row['target_phase'], stride)
        first_blended = blend_leg_frames(sample('Forward', 0., stride), target_first, .5)
        first_abrupt = worlds(target_first)
        self.assertAlmostEqual(row['blended_max_step']['position_rms_cm'],
                               max(rms(start, first_blended), rms(first_blended, end)))
        self.assertAlmostEqual(row['abrupt_max_step']['position_rms_cm'],
                               max(rms(start, first_abrupt), rms(first_abrupt, end)))
        self.assertEqual(source['samples'][0]['pose_sha256'], sample('Forward', 0., 0.)['pose_sha256'])
        transition = next(row for row in report['transitions']
                          if (row['source'], row['target']) == ('Forward', 'Left'))
        for path in ('blended', 'abrupt'):
            for metric in ('distal_position_max_cm', 'distal_rotation_max_deg', 'rotation_rms_deg'):
                self.assertEqual(transition['worst_step'][path][metric],
                                 max(item[f'{path}_max_step'][metric] for item in transition['blend_samples']))
        distal = (2, 3, 6, 7)
        def distal_max(a, b):
            return max(math.dist(a[i][12:15], b[i][12:15]) for i in distal)
        self.assertAlmostEqual(row['blended_max_step']['distal_position_max_cm'],
                               max(distal_max(start, first_blended), distal_max(first_blended, end)))

    def test_transition_blends_local_frames_under_one_pelvis(self):
        from coj_animation_channels import Pose
        from coj_walk_transitions import blend_leg_frames, compare_cycles, measure_blend
        chain = self.api.parse_bind_chain(mesh_fixture(), 'Ray')
        anchor = Pose((100., 0., 0.), (0., 0., 0., 1.)).matrix()

        def report(angle, sign=1.):
            rotation = (0., 0., sign*math.sin(angle/2), sign*math.cos(angle/2))
            poses = {name: Pose((10., 0., 0.), rotation if name == NAMES[2]
                                else (0., 0., 0., 1.)) for name in NAMES[2:]}
            rows = self.api.recompose_legs(chain, {n: p.matrix() for n, p in poses.items()}, anchor)
            for row in rows:
                p = poses[row['name']]
                row.update(translation_cm=p.translation, quaternion_xyzw=p.quaternion)
            return {'model': 'Ray', 'binding': {'chain_local_sha256': chain.sha256},
                    'anchor': {'mesh_index': chain.nodes[1].mesh_index, 'world_matrix': anchor}, 'legs': rows}

        source, target = report(0.), report(math.pi/2, -1.)
        for weight, endpoint in ((0., source), (1., target)):
            self.assertEqual(blend_leg_frames(source, target, weight),
                             tuple(row['world_matrix'] for row in endpoint['legs']))
        middle = blend_leg_frames(source, target, .5)
        self.assertAlmostEqual(math.dist(middle[0][12:15], middle[1][12:15]), 10.)
        self.assertAlmostEqual(middle[1][12], 110.+math.sqrt(50.))
        self.assertAlmostEqual(middle[1][13], -math.sqrt(50.))
        self.assertEqual(middle, blend_leg_frames(source, report(math.pi/2), .5))
        for weight in (-.1, 1.1, float('nan'), True):
            with self.assertRaises(ValueError):
                blend_leg_frames(source, target, weight)
        with self.assertRaises(ValueError):
            blend_leg_frames(source, dict(target, model='Billy'), .5)
        with self.assertRaises(ValueError):
            blend_leg_frames(source, dict(target, anchor=dict(target['anchor'], mesh_index=99)), .5)
        invalid_legs = [dict(row) for row in target['legs']]
        invalid_legs[1]['parent_index'] = 99
        with self.assertRaises(ValueError):
            blend_leg_frames(source, dict(target, legs=invalid_legs), .5)

        source_cycle, target_cycle = [source]*4, [target]*4
        rows = compare_cycles(source_cycle, target_cycle)
        result = measure_blend(source_cycle, target_cycle, rows, 4)
        self.assertEqual(len(result), 4)
        for row in result:
            self.assertLess(row['blended_max_step']['position_rms_cm'],
                            row['abrupt_max_step']['position_rms_cm'])
            self.assertLess(row['blended_max_step']['rotation_max_deg'],
                            row['abrupt_max_step']['rotation_max_deg'])
        for steps in (0, 5, True, 2.5):
            with self.assertRaises(ValueError):
                measure_blend(source_cycle, target_cycle, rows, steps)

    def test_reversal_search_selects_each_advanced_path_independently(self):
        from coj_animation_channels import Pose
        from coj_walk_transitions import compare_cycles, search_reversal_paths
        chain = self.api.parse_bind_chain(mesh_fixture(), 'Ray')
        anchor = Pose((0., 0., 0.), (0., 0., 0., 1.)).matrix()

        def pose(offset):
            locals_ = {name: Pose((offset if name == 'Bip01 L Toe0' else 0., 0., 0.),
                                 (0., 0., 0., 1.)) for name in NAMES[2:]}
            rows = self.api.recompose_legs(chain, {n: p.matrix() for n, p in locals_.items()}, anchor)
            for row in rows:
                p = locals_[row['name']]
                row.update(translation_cm=p.translation, quaternion_xyzw=p.quaternion)
            return {'model': 'Ray', 'binding': {'chain_local_sha256': chain.sha256},
                    'anchor': {'mesh_index': chain.nodes[1].mesh_index, 'world_matrix': anchor}, 'legs': rows}

        source = [[pose(0.)]*4, [pose(8.)]*4, [pose(0.)]*4]
        target = [[pose(x) for x in (0., 4., 8., 20.)],
                  [pose(x) for x in (20., -4., 0., 20.)],
                  [pose(x) for x in (20., 4., 0., 20.)]]
        rows = compare_cycles(source[0], target[0])
        self.assertEqual(rows[0]['best_position_phase'], 0.)
        result = search_reversal_paths(source, target)
        self.assertEqual(len(result), 4)
        for row in result:
            self.assertEqual(row['blended']['target_phase'], .25)
            self.assertEqual(row['abrupt']['target_phase'], .5)
            self.assertAlmostEqual(row['blended']['max_step']['distal_position_max_cm'], 2.)
            self.assertEqual(row['abrupt']['max_step']['distal_position_max_cm'], 0.)
        for invalid in ([], target[:-1], [target[0], target[1], target[2][:-1]]):
            with self.assertRaises(ValueError):
                search_reversal_paths(source, invalid)

    def test_original_pose_identity_tracks_ticks_and_anchor_without_root_application(self):
        if not ORIGINAL:
            self.skipTest('explicit --data0-pak original required')
        from coj_animation_channels import Pose
        a = self.api.sample_original(ORIGINAL, 'Billy', 'Unarmed_WalkForward', 9.25)
        b = self.api.sample_original(ORIGINAL, 'Billy', 'Unarmed_WalkForward', 9.25001)
        self.assertEqual(a['pose_sha256'], b['pose_sha256'])
        anchor = Pose((123., 42., 9.), (0., 0., 0., 1.)).matrix()
        c = self.api.sample_original(ORIGINAL, 'Billy', 'Unarmed_WalkForward', 9.25, pelvis_world=anchor)
        self.assertNotEqual(a['pose_sha256'], c['pose_sha256'])
        self.assertEqual(c['anchor']['world_matrix'], anchor)
        self.assertEqual(c['anchor']['kind'], 'caller_supplied_pelvis_world')
        self.assertEqual(a['unapplied_authored_root_and_pelvis'], c['unapplied_authored_root_and_pelvis'])
        for old, new in zip(a['legs'], c['legs']):
            self.assertEqual(old['local_matrix_sha256'], new['local_matrix_sha256'])
            self.assertNotEqual(old['world_matrix'], new['world_matrix'])

    def test_original_walk_distance_matches_frame_sampling_and_has_a_small_wrap_seam(self):
        if not ORIGINAL:
            self.skipTest('explicit --data0-pak original required')
        for model in ('Ray', 'Billy'):
            for direction in ('Forward', 'Backward', 'Left', 'Right'):
                track = 'Unarmed_Walk' + direction
                spec = self.api.TRACKS[track]
                with self.subTest(model=model, track=track):
                    distance = spec.parameter * 1.25
                    phase_sample = self.api.sample_original_distance(ORIGINAL, model, track, distance)
                    absolute = self.api.sample_original(ORIGINAL, model, track, spec.frames[1]/4)
                    self.assertEqual(phase_sample['pose_sha256'], absolute['pose_sha256'])
                    self.assertEqual(phase_sample['clip']['native_truncated_ticks'],
                                     absolute['clip']['native_truncated_ticks'])
                    self.assertAlmostEqual(phase_sample['clip']['authored_frame'],
                                           absolute['clip']['authored_frame'])
                    self.assertEqual(phase_sample['walk_cycle']['distance_cm'], distance)
                    self.assertEqual(phase_sample['walk_cycle']['authored_distance_cm_per_cycle'], spec.parameter)
                    self.assertAlmostEqual(phase_sample['walk_cycle']['phase'], .25)
                    self.assertFalse(phase_sample['runtime_writer_implemented'])

                    restarted = self.api.sample_original_distance(ORIGINAL, model, track, 2*spec.parameter)
                    endpoint = self.api.sample_original(ORIGINAL, model, track, spec.frames[1])
                    self.assertEqual(restarted['clip']['native_truncated_ticks'], 0)
                    self.assertEqual(restarted['walk_cycle']['phase'], 0.)
                    for first, last in zip(restarted['legs'], endpoint['legs']):
                        a, b = first['world_matrix'], last['world_matrix']
                        self.assertLess(math.dist(a[12:15], b[12:15]), .1)
                        rotation_dot = sum(a[i]*b[i] for i in (0, 1, 2, 4, 5, 6, 8, 9, 10))
                        angle = math.degrees(math.acos(max(-1., min(1., (rotation_dot-1.)/2.))))
                        self.assertLess(angle, .1)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(add_help=False)
    parser.add_argument('--data0-pak', type=Path)
    args, rest = parser.parse_known_args()
    ORIGINAL = args.data0_pak
    unittest.main(argv=[sys.argv[0], *rest])
