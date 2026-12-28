from pathlib import Path
import argparse,csv
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description='Apply the published referee display names to a private original master.dex copy.')
p.add_argument('--master',type=Path,required=True,help='private original 161654-byte master.dex from the user-owned IPF import')
p.add_argument('--referees',type=Path,default=ROOT/'data/european-2026/referees.csv')
p.add_argument('--out',type=Path,required=True,help='private output modern/master.dex')
a=p.parse_args();original=a.master.read_bytes()
if len(original)!=161654:raise SystemExit('master.dex must be exactly 161654 bytes')
modern=bytearray(original)
with a.referees.open(encoding='utf-8-sig',newline='') as f:
 rows=list(csv.DictReader(f,delimiter=';'))
if len(rows)!=16:raise SystemExit('Exactly 16 referee name slots are required')
for i,row in enumerate(rows):
 if int(row['ID'])!=i:raise SystemExit('Referee IDs must be contiguous and ordered from zero')
 old=row['OriginalSlot'].encode('ascii');label=row['Label'].encode('ascii')
 if not old or len(label)>len(old):raise SystemExit(f'Referee label is too long for slot {i}')
 token=old+b'\0';count=original.count(token)
 if count!=1:raise SystemExit(f'Original referee slot {i} must occur exactly once; found {count}')
 at=original.index(token);modern[at:at+len(old)+1]=label.ljust(len(old),b' ')+b'\0'
a.out.parent.mkdir(parents=True,exist_ok=True);a.out.write_bytes(modern)
print('Wrote private modern/master.dex: 16 referee fields changed, code bytes untouched.')
