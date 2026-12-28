from pathlib import Path
import argparse,json,struct
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description='Extract only the known team data files from a locally imported disk image.')
p.add_argument('--disk1',type=Path,required=True,help='private decoded 901120-byte disk1.adf')
p.add_argument('--layout',type=Path,default=ROOT/'data/european-2026/disk-layout.json')
p.add_argument('--out',type=Path,required=True,help='private folder for extracted TMS files')
a=p.parse_args();disk=a.disk1.read_bytes()
if len(disk)!=901120:raise SystemExit('disk1.adf must be exactly 901120 bytes')
layout=json.loads(a.layout.read_text(encoding='utf-8'));a.out.mkdir(parents=True,exist_ok=True)
seen=[]
for entry in layout:
 name=entry['name']
 if not name.endswith('.tms'):continue
 start=entry['sector']*512;end=start+entry['size']
 if start<0 or end>len(disk):raise SystemExit(f'Invalid local layout entry: {name}')
 if any(start<right and left<end for left,right in seen):raise SystemExit(f'Overlapping local layout entry: {name}')
 seen.append((start,end));payload=disk[start:end]
 if len(payload)!=entry['size'] or struct.unpack_from('>I',payload)[0] > 64:raise SystemExit(f'Invalid local TMS file: {name}')
 (a.out/name).write_bytes(payload)
print(f'Extracted {len(seen)} local TMS files; no disk image copied.')
