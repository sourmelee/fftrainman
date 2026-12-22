from pathlib import Path
import subprocess,json,hashlib
from oracle_checkout import oracle_root
from import_oracle_vectors import encode,unique_object
ROOT=Path(__file__).resolve().parents[1]
COMMIT="35d1207868f7ef3b072d0d529b5b08a56b4bdb96"
files=["ffd/battle/death.py","ffd/battle/status.py","docs/formats/battle_resolution.md","tools/battle_oracle.py","tests/fixtures/battle_oracle_vectors.json"]
out=ROOT/"build/battle-death-0.13.0"
rows=[]
for name in files:
 data=subprocess.check_output(["git","-C",str(oracle_root()),"show",COMMIT+":"+name])
 p=out/name
 if p.exists() and p.read_bytes()!=data:raise ValueError("Frozen input changed: "+name)
 p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 rows.append(dict(path=p.relative_to(ROOT).as_posix(),source=name,sha256=hashlib.sha256(data).hexdigest()))
raw=(out/files[-1]).read_bytes();digest=hashlib.sha256(raw).hexdigest()
assert digest=="110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae"
doc=json.loads(raw,object_pairs_hook=unique_object)
transport=b'FOV1'+encode(dict(source='battle_oracle_vectors.json',sha256=digest,document=doc))
target=ROOT/'build/battle-death-oracle/battle_oracle_vectors.fov';target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(transport)
(ROOT/"reports/battle-death-source-manifest.json").write_bytes((json.dumps(dict(commit=COMMIT,scope="Exact committed death/status sources; no sibling working-tree imports;58 scoped original projections;2 non-Float status cases retained",files=rows,transport=dict(path=target.relative_to(ROOT).as_posix(),sha256=hashlib.sha256(transport).hexdigest())),indent=2)+"\n").encode())
print("Frozen",len(rows),"exact gameplay source files")
