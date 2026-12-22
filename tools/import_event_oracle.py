"""Lossless, separately inventoried field fixtures from the pinned FFOracle commit."""
import argparse, hashlib, json, subprocess
from pathlib import Path
from import_oracle_vectors import encode, unique_object

FAMILIES = ('sched','frame','calls','evref','reload','mapinfo','select','scene','screen','hits','vmop','op','flow','dialog','message','subref','handover')
def canonical(value):
    if isinstance(value,dict): return {k:canonical(value[k]) for k in sorted(value)}
    if isinstance(value,list): return list(map(canonical,value))
    return value
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path,required=True)
    parser.add_argument('--source-manifest',type=Path,required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--family',choices=FAMILIES+('party',),action='append',
                        help='Import selected families separately without changing earlier frozen transports')
    args=parser.parse_args();pin=json.loads(args.source_manifest.read_text())
    sources={r['source']:r for r in pin['files']};rows=[]
    args.output.mkdir(parents=True,exist_ok=True)
    for family in args.family or FAMILIES:
        name='field_'+family+'_vectors.json';source='tests/fixtures/'+name
        local=args.source/name
        if not local.exists():
            # Reconstruct a missing ignored snapshot only from the recorded commit.
            from oracle_checkout import oracle_root
            upstream=oracle_root()
            data=subprocess.check_output(['git','show',pin['commit']+':'+source],cwd=upstream)
        else: data=local.read_bytes()
        digest=hashlib.sha256(data).hexdigest()
        if digest!=sources[source]['sha256']: raise ValueError('Pinned fixture hash mismatch: '+name)
        doc=json.loads(data,object_pairs_hook=unique_object)
        schema='fforacle.field.vm/1' if family in ('vmop','op','flow','dialog','subref','party') else 'fforacle.field.sched/1'
        if family=='handover': schema='fforacle.field.handover/1'
        expected={'getref','encount','pause'} if family=='handover' else {family}
        if doc['schema']!=schema or any(r['family'] not in expected for r in doc['vectors']):
            raise ValueError('Unexpected event fixture schema/family')
        package={'source':name,'sha256':digest,'document':doc}
        payload=b'FOV1'+encode(canonical(package))
        (args.output/(Path(name).stem+'.fov')).write_bytes(payload)
        rows.append(dict(source=name,sha256=digest,family=family,records=len(doc['vectors'])))
    (args.output/'manifest.json').write_text(json.dumps(dict(format='FOV1',commit=pin['commit'],fixtures=rows),indent=2)+'\n')
    print('Imported',sum(r['records'] for r in rows),'unchanged field records; native status is determined by conformance tests.')
if __name__=='__main__': main()
