"""Freeze exact committed menu evidence; never read mutable sibling files."""
from pathlib import Path
import collections
import hashlib
import json
import subprocess
from oracle_checkout import oracle_root
from import_oracle_vectors import encode, unique_object

ROOT = Path(__file__).resolve().parents[1]
COMMIT = 'b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b'
FILES = ('docs/formats/battle_menu.md', 'docs/development/contract_battle_menu.md',
         'ffd/battle/menu.py', 'ffd/battle/menu_vectors.py', 'ffd/battle/auto.py',
         'tools/btlmenu_oracle.py', 'tests/test_battle_menu.py',
         'ffd/menus/equip.py', 'ffd/menus/use.py',
         'tests/fixtures/battle_menu_vectors.json')


def sha(raw):
    return hashlib.sha256(raw).hexdigest()


def blob(pin, name):
    return subprocess.check_output(['git', '-C', str(oracle_root()), 'show', pin + ':' + name])


def main():
    rows = []
    folder = ROOT / 'build/battle-menu-0.22.1'
    for name in FILES:
        raw = blob(COMMIT, name)
        path = folder / name
        if path.exists() and path.read_bytes() != raw:
            raise ValueError('Frozen input changed: ' + name)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
        rows.append(dict(path=name, sha256=sha(raw), bytes=len(raw)))
    raw = (folder / FILES[-1]).read_bytes()
    doc = json.loads(raw, object_pairs_hook=unique_object)
    assert doc['schema'] == 'fforacle.battle.menu/1' and len(doc['cases']) == 918
    unchanged = []
    for name, pin in [
        ('ffd/battle/commands.py', '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'),
        ('ffd/battle/presentation.py', 'c0cc6681b255aace4c8695688b418df374d21897'),
        ('tests/fixtures/command_oracle_vectors.json', '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'),
        ('tests/fixtures/battle_presentation_vectors.json', 'c0cc6681b255aace4c8695688b418df374d21897'),
    ]:
        old, new = blob(pin, name), blob(COMMIT, name)
        assert old == new, name
        unchanged.append(dict(path=name, sha256=sha(new), baseline=pin))
    transport = b'FOV1' + encode(dict(source=FILES[-1], sha256=sha(raw), document=doc))
    out = ROOT / 'build/battle-menu-oracle'
    out.mkdir(parents=True, exist_ok=True)
    (out / 'battle_menu_vectors.fov').write_bytes(transport)
    manifest = dict(oracle_checkpoint=COMMIT, source_snapshot="build/battle-menu-0.22.1",
                    gameplay_checkpoint='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',
                    presentation_checkpoint='c0cc6681b255aace4c8695688b418df374d21897',
                    scope='Item list/selection subset; other families and auto.py correction not adopted',
                    inputs=rows, unchanged_authority=unchanged, fixture_sha256=sha(raw),
                    transport_sha256=sha(transport),
                    counts=dict(collections.Counter(v['case'] for v in doc['cases'])),
                    expected_outputs_changed=False, promoted_whole_vector_families=[])
    data = json.dumps(manifest, indent=2) + '\n'
    report = ROOT / 'reports/battle-item-menu-intake.json'
    if report.exists() and report.read_text(encoding='utf-8') != data:
        raise ValueError('Pinned manifest changed')
    report.write_text(data, encoding='utf-8')
    (out / 'manifest.json').write_text(data, encoding='utf-8')
    print('Pinned918 unchanged original menu vectors; scoped Item replay only')


if __name__ == '__main__':
    main()
