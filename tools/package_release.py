"""Package prebuilt ROM-free files; never run an installer or include live user data."""
from pathlib import Path
import argparse,hashlib,json,shutil,zipfile
p=argparse.ArgumentParser();p.add_argument('--windows-dir',type=Path,required=True);p.add_argument('--android-apk',type=Path);p.add_argument('--windows-only',action='store_true');p.add_argument('--output',type=Path,required=True);p.add_argument('--version',required=True);a=p.parse_args();repo=Path(__file__).resolve().parents[1];a.output.mkdir(parents=True,exist_ok=True)
if a.windows_only==bool(a.android_apk):p.error('provide --android-apk or --windows-only')
required=['Goal-Original-Spiel.exe','capsimg.dll','modern/edition.patch','defaults/Datenpaket.csv','modern/rosters.json','modern/referees.json','Goal-App-Icon.ico','third-party/capsimg-source.zip','third-party/CAPSImg-LICENCE.txt']
if (a.windows_dir/'third-party/RecompAchievements-LICENSE.txt').exists():required+=['third-party/RecompAchievements-LICENSE.txt','third-party/RecompAchievements-source.zip','third-party/rcheevos-LICENSE.txt','third-party/cJSON-LICENSE.txt']
for name in required:assert(a.windows_dir/name).is_file(),name
profile=json.loads((repo/'recomplauncher.json').read_text(encoding='utf-8'));assert profile['start']['program']==['Goal-Original-Spiel.exe']and profile['prepare']['program']==['Goal-Original-Spiel.exe'];assert profile['start'].get('opens')=='game';assert profile['repo']=='edremix/GOAL-Amiga-PC-Port-by-edremix'
windows=a.output/f'GOAL-v{a.version}-windows-x64.zip'
with zipfile.ZipFile(windows,'w',zipfile.ZIP_DEFLATED,compresslevel=6)as z:
 for name in required:z.write(a.windows_dir/name,name)
 z.write(repo/'recomplauncher.json','recomplauncher.json');z.write(repo/'README.md','README.md');z.write(repo/'CHANGELOG.md','CHANGELOG.md')
 for f in(repo/'Documentation').rglob('*'):
  if f.is_file()and f.suffix in ['.md','.html']:z.write(f,'Documentation/'+str(f.relative_to(repo/'Documentation')).replace('\\','/'))
 for name in ['goal-events.draft.json','README.md']:
  if(repo/'achievements'/name).is_file():z.write(repo/'achievements'/name,'achievements/'+name)
with zipfile.ZipFile(windows)as z:
 assert z.testzip()is None
 assert not any(n.startswith(('original/','start/','game-data/','recompdata/'))or n.lower().endswith(('.ipf','.adf','.goal','.bak','.keystore'))for n in z.namelist())
 assert z.read('recomplauncher.json')==(repo/'recomplauncher.json').read_bytes()
files=[windows]
if a.android_apk:
 with zipfile.ZipFile(a.android_apk)as z:
  assert z.testzip()is None
  assert not any(n.startswith(('assets/original/','assets/start/'))or(n.startswith('assets/')and n.lower().endswith(('.ipf','.adf','.goal')))for n in z.namelist())
  assert not any(n in z.namelist()for n in ['assets/modern/master.dex','assets/modern/disk1.adf','assets/modern/Anstoss.goal'])
 android=a.output/f'GOAL-v{a.version}-android-arm64.apk';shutil.copy2(a.android_apk,android);files.append(android)
hashes={f.name:hashlib.sha256(f.read_bytes()).hexdigest()for f in files};(a.output/'SHA256SUMS.txt').write_text(''.join(h+'  '+n+'\n'for n,h in hashes.items()),encoding='ascii');print(json.dumps(hashes,indent=2))
