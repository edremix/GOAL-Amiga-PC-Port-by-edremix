from pathlib import Path
import argparse,json,struct,unicodedata,hashlib,sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(Path(__file__).resolve().parent))
from modern_profiles24 import kits,attributes
profiles24=True
profiles21=True
parser=argparse.ArgumentParser(description='Rebuild local European edition files from a locally imported original disk and the published roster snapshot.')
parser.add_argument('--original-dir',type=Path,required=True,help='private imported original directory containing sector-images/disk1.adf and extracted disk1/*.tms')
parser.add_argument('--layout',type=Path,default=ROOT/'data/european-2026/disk-layout.json')
parser.add_argument('--rosters',type=Path,default=ROOT/'data/european-2026/rosters-source.json')
parser.add_argument('--out',type=Path,required=True,help='private output directory for generated edition files')
args=parser.parse_args()
original=args.original_dir.resolve();source=original.parent;out=args.out.resolve();out.mkdir(parents=True,exist_ok=True)
facts=json.loads(args.rosters.read_text(encoding='utf-8'));assert len(facts)==32 and all(len(f['players'])>=13 for f in facts)
supplements={
 'Manchester City':('52919--man-city',{'Defenders':['J. Bah','K. Braithwaite','J. Wilson-Esbrand'],'Midfielders':['F. Samba'],'Forwards':['R. McAidoo','Allan','Jeremy Monga']}),
 'Bayer Leverkusen':('50109--leverkusen',{'Defenders':['Ben Hawighorst'],'Midfielders':['K. Doğanay','Montrell Culbreath','G. Minutillo'],'Forwards':['D. Buck']}),
 'Napoli':('50136--napoli',{'Goalkeepers':['C. Pugliese','D. Spinelli'],'Defenders':['C. Lieto','C. Garofalo'],'Midfielders':['F. Baridó','A. Chiummariello','M. Melnyk'],'Forwards':['Dinis Rodrigues','M. Pereyra']}),
 'AS Roma':('50137--roma',{'Defenders':['F. Nardin','M. Mannini','E. Lulli'],'Midfielders':['A. Di Nunzio'],'Forwards':['A. Arena','L. Paratici','M. Camara']})}
for f in facts:
 if f['club'] in supplements:
  slug,roles=supplements[f['club']];f['additional_source']='https://www.uefa.com/nationalassociations/teams/'+slug+'/squad/'
  for role,names in roles.items():
   for name in names:
    if not any(p['name']==name for p in f['players']):f['players'].append({'name':name,'role':role,'matches':0,'goals':0})
def ascii_name(s):
 for a,b in {'ø':'o','Ø':'O','Ł':'L','ł':'l','ı':'i','ß':'ss','’':"'"}.items():s=s.replace(a,b)
 return unicodedata.normalize('NFKD',s).encode('ascii','ignore').decode()
def clean(s):
 words=s.split()
 if len(words)>=4 and len(words[-2])<=3 and words[-2].endswith('.') and words[-1].lower()==words[-3].lower():words=words[:-2]
 for k in range(len(words)//2,0,-1):
  if ' '.join(words[:-k]).lower().endswith(' '.join(words[-k:]).lower()):words=words[:-k];break
 if len(words)>2 and '.' in words[-1] and words[-1].split('.')[-1].lower()==words[-2].lower():words.pop()
 if len(words)>2 and words[-1].endswith('.') and len(words[-1])<=3:words.pop()
 return ' '.join(words)
favorites=['Mbappe','Vinicius','Rodrygo','Bellingham','Valverde','Courtois','Yamal','Raphinha','Pedri','Gavi','Kounde','Haaland','Foden','Cherki','Doku','Saka','Rice','Odegaard','Saliba','Gyokeres','Salah','Wirtz','Isak','Van Dijk','Palmer','Fernandez','Caicedo','Cunha','Fernandes','Sesko','Gordon','Tonali','Guimaraes','Watkins','Rogers','Solanke','Maddison','Kane','Olise','Musiala','Kimmich','Guirassy','Adeyemi','Brandt','Grimaldo','Schick','Boniface','Nusa','Diomande','Yildiz','Martinez','Thuram','Calhanoglu','Leao','Pulisic','Modric','Vlahovic','Koopmeiners','McTominay','Lukaku','De Bruyne','Dybala','Soule','Dovbyk','Lookman','De Ketelaere','Retegui','Dembele','Doue','Vitinha','Kvaratskhelia','Greenwood','Hojbjerg','Minamino','Akliouche','Pavlidis','Rafa','Samu','Varela','Hjulmand','Trincao','Suarez','Saibari','Veerman','Osimhen','Sane','Torres','Alvarez','Griezmann','Nico Williams','Oihan Sancet','Gerard Moreno','Mikautadze']
clubs=[]
preferred={
'Real Madrid':['Courtois','Militao','Rudiger','Huijsen','Alexander-Arnold','Bellingham','Valverde','Tchouameni','Camavinga','Mbappe','Vinicius','Rodrygo','Lunin'],
'FC Barcelona':['Joan Garcia','Kounde','Cubarsi','Balde','Cancelo','Pedri','de Jong','Gavi','Olmo','Yamal','Raphinha','Gabriel Jesus','Szczesny'],
'Manchester City':['Donnarumma','Dias','Guehi','Gvardiol','Lewis','Foden','Cherki','Fernandez','Doku','Haaland','Semenyo','Ndiaye'],
'Arsenal':['Raya','Saliba','Gabriel','Timber','Calafiori','Rice','Odegaard','Eze','Zubimendi','Saka','Gyokeres','Martinelli','Arrizabalaga'],
'Liverpool':['Alisson','Van Dijk','Konate','Kerkez','Frimpong','Gravenberch','Mac Allister','Szoboszlai','Wirtz','Salah','Isak','Gakpo','Mamardashvili'],
'Bayern Munich':['Neuer','Upamecano','Tah','Davies','Stanisic','Kimmich','Musiala','Pavlovic','Olise','Kane','Diaz','Jackson','Urbig'],
'Paris Saint-Germain':['Chevalier','Hakimi','Marquinhos','Pacho','Mendes','Vitinha','Neves','Ruiz','Dembele','Kvaratskhelia','Doue','Ramos'],
'Inter Milan':['Sommer','Martinez','Bastoni','Akanji','Bisseck','Dimarco','Barella','Calhanoglu','Sucic','Thuram','Bonny','Esposito'],
'Chelsea':['Sanchez','Colwill','James','Gusto','Cucurella','Palmer','Caicedo','Fernandez','Neto','Delap','Estevao','Joao Pedro'],
'Manchester United':['Lammens','De Ligt','Martinez','Yoro','Dalot','Fernandes','Mainoo','Mbeumo','Amad','Cunha','Sesko'],
'Atletico Madrid':['Oblak','Gimenez','Le Normand','Hancko','Llorente','Barrios','Baena','Koke','Alvarez','Griezmann','Sorloth'],
'AS Roma':['Svilar','Ndicka','Mancini','Celik','Angelino','Kone','Cristante','Pellegrini','Dybala','Soule','Dovbyk'],
'Atalanta':['Carnesecchi','Scalvini','Hien','Djimsiti','Bellanova','Ederson','De Roon','Pasalic','De Ketelaere','Lookman','Scamacca'],
'Napoli':['Meret','Di Lorenzo','Buongiorno','Rrahmani','Spinazzola','McTominay','De Bruyne','Lobotka','Anguissa','Lukaku','Hojlund','Neres'],
'AC Milan':['Maignan','Tomori','Pavlovic','Gabbia','Estupinan','Modric','Rabiot','Fofana','Pulisic','Leao','Gimenez'],
'Juventus':['Vicario','Bremer','Kalulu','Kelly','Cambiaso','Koopmeiners','McKennie','Douglas Luiz','Yildiz','Kolo Muani','Conceicao','Woltemade']}
preferred.update({
'Athletic Club':['Unai Simon','Daniel Vivian','Yeray Alvarez','Aitor Paredes','Laporte','Oihan Sancet','Benat Prados','Unai Gomez','Nico Williams','Inaki Williams','Alex Berenguer'],
'Villarreal':['Luiz Junior','Gulacsi','Juan Foyth','Renato Veiga','Sergi Cardona','Logan Costa','Santi Comesana','Pape Gueye','Alberto Moleiro','Gerard Moreno','Mikautadze','Nicolas Pepe'],
'Newcastle United':['Nick Pope','Ramsdale','Fabian Schar','Sven Botman','Livramento','Lewis Hall','Bruno Guimaraes','Joelinton','Nico Gonzalez','Elanga','Barnes','Wissa','Osula'],
'Aston Villa':['Suzuki','Matty Cash','Pau Torres','Wan-Bissaka','Lindelof','Kamara','Onana','McGinn','Rogers','Tielemans','Watkins','Abraham','Jackson'],
'Tottenham':['Kinsky','Dubravka','Danso','Romero','Van de Ven','Porro','Senesi','Tonali','Maddison','Fernandes','Bergvall','Simons','Solanke','Richarlison','Tel'],
'Borussia Dortmund':['Kobel','Anton','Schlotterbeck','Ryerson','Svensson','Gadou','Brandt','Jobe Bellingham','Nmecha','Chukwuemeka','Guirassy','Fabio Silva','Inacio'],
'Bayer Leverkusen':['Flekken','Tapsoba','Quansah','Medina','Guela Doue','Aleix Garcia','Tillman','Maza','Fernandez','Schick','Diaby','Moreira'],
'RB Leipzig':['Vandevoordt','Orban','Lukeba','Raum','Henrichs','Nusa','Seiwald','Ouedraogo','Baumgartner','Romulo','Gruda','Gomis'],
'Eintracht Frankfurt':['Atubolu','Zetterer','Koch','Theate','Kristensen','Brown','Chaibi','Hojlund','Aseko','Uzun','Knauff','Burkardt','Ebnoutalib'],
'Marseille':['de Lange','Aguerd','Pavard','Balerdi','Garcia','Hojbjerg','Weah','Abdelli','Greenwood','Gouiri','Paixao','Maupay'],
'AS Monaco':['Hradecky','Kohn','Vanderson','Dier','Kehrer','Sane','Salisu','Zakaria','Camara','Golovin','Minamino','Akliouche','Balogun','Abline'],
'Benfica':['Trubin','Soares','Tomas Araujo','Antonio Silva','Bah','Dahl','Lenglet','Sudakov','Barrenechea','Barreiro','Aursnes','Rafa Silva','Pavlidis','Schjelderup'],
'FC Porto':['Diogo Costa','Claudio Ramos','Bednarek','Kiwior','Alberto Costa','Varela','Rosario','Veiga','Samu','Pepe','Borja Sainz'],
'Sporting CP':['Rui Silva','Goncalo Inacio','Diomande','Quaresma','Fresneda','Debast','Hjulmand','Doumbia','Morita','Trincao','Catamo','Suarez','Rafael Nel'],
'PSV Eindhoven':['Kovar','Olij','Dest','Geertruida','Flamingo','Obispo','Sano','Schouten','Mijnans','Til','Perisic','van Bommel','Boadu','Plea'],
'Galatasaray':['Cakir','Guvenc','Sanchez','Bardakci','Jakobs','Elmali','Sallai','Sara','Torreira','Batrakov','Akgun','Sane','Osimhen','Leao']})
preferred['Atletico Madrid']=[s.replace('Llorente','Marcos Llorente').replace('Barrios','Pablo Barrios') for s in preferred['Atletico Madrid']]
for f in facts:
 pool=[]
 for p in f['players']:
  p=dict(p);p['name']=clean(p['name']);p['ascii']=ascii_name(p['name']);
  key=lambda n:(n.split()[0][0].lower(),n.split()[-1].lower())
  if not any(q['ascii']==p['ascii'] or key(q['ascii'])==key(p['ascii']) for q in pool):pool.append(p)
 def score(p):
  prefs=preferred.get(f['club'],[])
  hits=[i for i,v in enumerate(prefs) if v.lower() in p['ascii'].lower()]
  return (10000-min(hits)*40 if hits else 0)+p['matches']*10+(p['goals'] if p['role']!='Goalkeepers' else 0)
 groups={role:sorted([p for p in pool if p['role']==role],key=score,reverse=True) for role in ['Goalkeepers','Defenders','Midfielders','Forwards']}
 chosen=[]
 def take(role,n):
  available=[p for p in groups[role] if p not in chosen]
  for p in available[:n]:chosen.append(p)
 take('Goalkeepers',1);take('Defenders',4);take('Midfielders',3);take('Forwards',3)
 for p in sorted(pool,key=score,reverse=True):
  if len(chosen)>=11:break
  if p not in chosen and p['role']!='Goalkeepers':chosen.append(p)
 take('Goalkeepers',1)
 for p in sorted(pool,key=score,reverse=True):
  if len(chosen)>=13:break
  if p not in chosen:chosen.append(p)
 assert len(chosen)==13 and len({p['ascii'] for p in chosen})==13
 for p in pool:
  n=p['ascii'];words=n.split();label=n if len(n)<=15 else (words[0][0]+'. '+' '.join(words[1:]));p['label']=label[:15]
 clubs.append({'club':f['club'],'country':f['country'],'source':f['source'],'additional_source':f.get('additional_source'),'date':f['date'],'coach':f['coach'],'players':chosen,'squad':sorted(pool,key=score,reverse=True)})
disk=bytearray((source/'original/sector-images/disk1.adf').read_bytes());inventory=json.loads(args.layout.read_text(encoding='utf-8'));mapping=[]
for entry in inventory:
 if not entry['name'].endswith('.tms'):continue
 data=bytearray((source/'original/disk1'/entry['name']).read_bytes());count=struct.unpack_from('>I',data)[0]
 country={'english.tms':'ENG','spain.tms':'ESP','german.tms':'GER','italy.tms':'ITA','france.tms':'FRA'}.get(entry['name'])
 order=[c for c in clubs if c['country']==country]+[c for c in clubs if c['country']!=country] if country else clubs
 names=[]
 for i in range(count):
  club=order[i%32];start=struct.unpack_from('>I',data,4+i*32)[0];end=struct.unpack_from('>I',data,4+(i+1)*32)[0] if i+1<count else len(data);assert end-start>=414
  def put(at,size,s):data[at:at+size]=ascii_name(s).encode()[:size-1].ljust(size,b'\0')
  put(8+i*32,28,club['club']);put(start,20,club['club']);put(start+20,20,club['coach'] or 'Europe 2026')
  if profiles21:data[start+44:start+50]=bytes(kits(club['club']))
  player_count=struct.unpack_from('>H',data,start+42)[0]
  assert len(club['squad'])>=player_count,(club['club'],len(club['squad']),player_count)
  available=list(club['squad'])
  for j in sorted(range(player_count),key=lambda j:not data[start+50+j*28+18]):
   at=start+50+j*28;role=['Goalkeepers','Defenders','Midfielders','Forwards'][min(data[at+16],3)]
   p=next((p for p in available if p['role']==role),available[0]);available.remove(p);put(at,16,p['label'])
   if profiles21:data[at+19:at+27]=bytes(attributes(p,p in club['players']))
  names.append(club['club'])
 at=entry['sector']*512;assert len(data)==entry['size'];disk[at:at+len(data)]=data;mapping.append({'file':entry['name'],'clubs':names,'original_squad_sizes_preserved':True})
 (out/entry['name']).write_bytes(data)
(out/'disk1.adf').write_bytes(disk)
(out/'rosters.json').write_text(json.dumps({'edition':'Europe 2026','version':'0.24' if profiles24 else '0.21' if profiles21 else '0.20','as_of':'2026-11-10','selection':'32 curated European clubs; every original roster slot renamed from researched squads','ratings':'editorial player profiles, not official ratings' if profiles21 else 'original gameplay attributes preserved; not current official ratings','clubs':clubs,'packs':mapping},ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
assert len(disk)==901120
changed={i//512 for i,(a,b) in enumerate(zip(disk,(source/'original/sector-images/disk1.adf').read_bytes())) if a!=b}
allowed=set()
for e in inventory:
 if e['name'].endswith('.tms'):allowed.update(range(e['sector'],e['sector']+(e['size']+511)//512))
assert changed<=allowed
(out/'verification-data.json').write_text(json.dumps({'clubs':32,'featured_player_selections':sum(len(c['players']) for c in clubs),'packs_updated':len(mapping),'same_file_lengths_and_offsets':True,'only_tms_sectors_changed':True,'sha256':hashlib.sha256(disk).hexdigest()},indent=2)+'\n')
print('PASS: 32 researched clubs, 416 player selections, all team packs updated at unchanged disk offsets')
