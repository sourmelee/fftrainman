"""Freeze committed FFOracle presentation evidence; never read sibling work files.

This supplements the unchanged 0.13.0 gameplay fixtures with 0.19.0's
ARM-verified presentation contract. Expected outputs are transported losslessly.
"""
from pathlib import Path
import collections
import hashlib
import json
import subprocess
from oracle_checkout import oracle_root
from import_oracle_vectors import encode, unique_object

ROOT = Path(__file__).resolve().parents[1]
COMMIT = 'c0cc6681b255aace4c8695688b418df374d21897'
BASELINE = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
FILES = (
    'docs/formats/battle_presentation.md',
    'docs/development/engine_notes_0_16.md',
    'ffd/battle/presentation.py',
    'tools/presentation_oracle.py',
    'tests/test_battle_presentation.py',
    'tests/fixtures/battle_presentation_vectors.json',
)
UNCHANGED = (
    'docs/development/contract_ffseraph_event_vm.md',
    'docs/development/contract_ffseraph_battle_core.md',
    'ffd/field/map_load.py',
    'tests/fixtures/field_reload_vectors.json',
)


def blob(commit, name):
    return subprocess.check_output(['git', '-C', str(oracle_root()),
                                    'show', commit + ':' + name])


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def main():
    # Keep the previous implementation authority intact during this scoped intake.
    prior = json.loads((ROOT / 'reports/battle-end-fixtures.json').read_bytes())
    for row in prior['frozen_fixtures'] + prior['models']:
        if sha((ROOT / row['path']).read_bytes()) != row['sha256']:
            raise ValueError('Prior frozen input changed: ' + row['path'])
    for folder, digest in prior['import_manifests'].items():
        if sha((ROOT / 'build' / folder / 'manifest.json').read_bytes()) != digest:
            raise ValueError('Prior import manifest changed: ' + folder)
    rows = []
    frozen = ROOT / 'build/battle-presentation-0.19.0'
    for name in FILES:
        raw = blob(COMMIT, name)
        path = frozen / name
        if path.exists() and path.read_bytes() != raw:
            raise ValueError('Frozen presentation input changed: ' + name)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
        rows.append(dict(path=name, sha256=sha(raw)))
    same = []
    for name in UNCHANGED:
        old, new = blob(BASELINE, name), blob(COMMIT, name)
        if old != new:
            raise ValueError('Expected unchanged baseline contract: ' + name)
        same.append(dict(path=name, sha256=sha(new)))
    raw = (frozen / FILES[-1]).read_bytes()
    doc = json.loads(raw, object_pairs_hook=unique_object)
    if doc['schema'] != 'fforacle.battle.presentation/1':
        raise ValueError('Unrecognized presentation schema')
    counts = dict(collections.Counter(v['case'] for v in doc['vectors']))
    if counts != dict(presentation_wait=200, presentation_move=200, presentation_objlayer=200):
        raise ValueError('Unexpected frozen inventory')
    package = dict(source=Path(FILES[-1]).name, sha256=sha(raw), document=doc)
    output = ROOT / 'build/battle-presentation-oracle'
    output.mkdir(parents=True, exist_ok=True)
    transport = b'FOV1' + encode(package)
    (output / 'battle_presentation_vectors.fov').write_bytes(transport)
    manifest = dict(oracle_checkpoint=COMMIT, previous_gameplay_checkpoint=BASELINE,
                    schema=doc['schema'], inputs=rows, unchanged_authority=same,
                    fixture_sha256=sha(raw), transport_sha256=sha(transport),
                    counts=counts, expected_outputs_changed=False)
    content = json.dumps(manifest, indent=2) + '\n'
    report = ROOT / 'reports/battle-presentation-intake.json'
    if report.exists() and report.read_text(encoding='utf8') != content:
        raise ValueError('Pinned presentation manifest differs')
    report.write_text(content, encoding='utf8')
    (output / 'manifest.json').write_text(content, encoding='utf8')
    print('Frozen FFOracle0.19.0 presentation: 600 unchanged vectors; field-return authority unchanged.')


if __name__ == '__main__':
    main()
