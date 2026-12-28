from pathlib import Path
import argparse,csv,json,struct
ROOT=Path(__file__).resolve().parents[2]
p=argparse.ArgumentParser(description='Write the editable team, player and referee data pack from the generated private edition files.')
p.add_argument('--edition-dir',type=Path,required=True,help='private output from generate_european_edition.py')
p.add_argument('--referees',type=Path,default=ROOT/'data/european-2026/referees.csv')
p.add_argument('--output',type=Path,required=True)
a=p.parse_args();edition=a.edition_dir;rosters=json.loads((edition/'rosters.json').read_text(encoding='utf-8'));refs=[]
with a.referees.open(encoding='utf-8-sig',newline='') as f:
 for row in csv.DictReader(f,delimiter=';'):
  if set(row)!={'ID','Name','Label','Country','OriginalSlot'}:raise SystemExit('Referee table columns must be ID;Name;Label;Country')
  refs.append(row)
ids={club['club']:i for i,club in enumerate(rosters['clubs'])};packs=rosters['packs']
a.output.parent.mkdir(parents=True,exist_ok=True)
with a.output.open('w',encoding='utf-8-sig',newline='') as f:
 f.write('# GOAL! data pack: Edit names, kits and ratings; preserve IDs and original player keys.\r\n')
 w=csv.writer(f,delimiter=';',lineterminator='\r\n');w.writerow(['META','GOALDATA','1'])
 for club in rosters['clubs']:
  ident=ids[club['club']]
  for pack in packs:
   if club['club'] not in pack['clubs']:continue
   data=(edition/pack['file']).read_bytes();slot=pack['clubs'].index(club['club']);at=struct.unpack_from('>I',data,4+slot*32)[0];kit=list(data[at+44:at+50]);label=data[at:at+20].split(b'\0')[0].decode('ascii');break
  else:raise SystemExit(f'No TMS pack contains {club["club"]}')
  w.writerow(['TEAM',ident,label,*kit])
  for player in club['squad']:
   if 'goal_profile' in player:w.writerow(['PLAYER',ident,player['label'],player['label'],*player['goal_profile']['scale_0_99'].values()])
 for i,ref in enumerate(refs):
  if int(ref['ID'])!=i:raise SystemExit('Referee IDs must be contiguous and ordered from zero')
  w.writerow(['REF',i,ref['Label']])
print(f'Wrote {len(rosters["clubs"])} teams and {sum(1 for c in rosters["clubs"] for p in c["squad"] if "goal_profile" in p)} player records.')
