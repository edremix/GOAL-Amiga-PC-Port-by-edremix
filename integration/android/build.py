"""Manual, dependency-free APK build; tool paths can be supplied explicitly."""
from pathlib import Path
import argparse, subprocess, zipfile, shutil, json, hashlib, os
import xml.etree.ElementTree as ET

here=Path(__file__).resolve().parent
root=here.parents[2]
parser=argparse.ArgumentParser()
parser.add_argument('--jdk',type=Path,default=root/'work/tools/jdk/jdk-17.0.21+9')
parser.add_argument('--build-tools',type=Path,default=root/'work/tools/android-sdk/build-tools/35.0.0')
parser.add_argument('--platform',type=Path,default=root/'work/recomp/tools/android-35')
parser.add_argument('--ndk',type=Path,default=root/'work/recomp/tools/android-ndk-r30')
parser.add_argument('--abi',choices=['arm64-v8a','x86_64'],default='arm64-v8a')
parser.add_argument('--without-rom',action='store_true')
parser.add_argument('--output',type=Path)
parser.add_argument('--documentation-dir',type=Path,default=root/'outputs/Goal-1.0/Documentation')
parser.add_argument('--achievements-sdk',type=Path,default=root/'work/recomp-achievements/sdk-repo')
args=parser.parse_args()
build=root/'work/recomp/android-build'/args.abi
asset_root=(build/'assets').resolve();assert asset_root.is_relative_to((root/'work/recomp/android-build').resolve())
if asset_root.exists():shutil.rmtree(asset_root)
for sub in ['objects' ,'classes','dex','assets/original/disk1','assets/original/sector-images']:
    (build/sub).mkdir(parents=True,exist_ok=True)
def run(command):
    print('RUN',str(command[0]),' '.join(map(str,command[1:4])),flush=True)
    subprocess.run([str(c) for c in command],check=True)
toolchain=args.ndk/'toolchains/llvm/prebuilt/windows-x86_64'
compiler=toolchain/'bin/clang++.exe'
core=here.parent/'startup'
sdk=args.achievements_sdk/'sdk'
if not (sdk/'include/rl_achievements.h').is_file():parser.error('Provide the pinned RecompAchievements source checkout with --achievements-sdk')
target={'arm64-v8a':'aarch64-linux-android24','x86_64':'x86_64-linux-android24'}[args.abi]
common=[compiler,'--target='+target,'--sysroot='+str(toolchain/'sysroot'),'-std=c++17','-O2','-fPIC','-fvisibility=hidden','-fexceptions','-frtti','-I'+str(core),'-I'+str(here/'native')]
objects=[]
headers=[core/name for name in ['runtime.hpp','video.hpp','audio.hpp']]
for source in [core/'full.cpp',core/'video.cpp',core/'audio.cpp',here/'native/jni_bridge.cpp']:
    obj=build/'objects'/(source.stem+'.o')
    stamp=obj.with_suffix('.sha256')
    dependencies=headers+([core/'native_state.hpp',core/'save_game.hpp',core/'data_overrides.hpp',core/'data_schema.hpp',core/'localization_fix.hpp',core/'ipf_import.hpp',core/'sha256.hpp',core/'import_expected.hpp',core/'modern_video.hpp',core/'diagnostic.hpp',core/'goal_achievements.hpp',core/'achievement_session.hpp',sdk/'include/rl_achievements.h',here/'native/game_session.hpp',here/'native/human_name_input.hpp'] if source.name=='jni_bridge.cpp' else [])
    source_flags=common+(['-I'+str(sdk/'include')]if source.name=='jni_bridge.cpp'else [])
    digest=hashlib.sha256(b''.join(p.read_bytes() for p in [source]+dependencies)+json.dumps([str(c) for c in source_flags]).encode()).hexdigest()
    if not obj.exists() or not stamp.exists() or stamp.read_text()!=digest:
        run(source_flags+['-c',source,'-o',obj]);stamp.write_text(digest)
    objects.append(obj)
rc=sdk/'third_party/rcheevos'
cflags=[toolchain/'bin/clang.exe','--target='+target,'--sysroot='+str(toolchain/'sysroot'),'-O2','-fPIC','-fvisibility=hidden','-DRC_DISABLE_LUA','-I'+str(sdk/'include'),'-I'+str(rc/'include'),'-I'+str(rc/'src'),'-I'+str(sdk/'third_party/cjson')]
sdk_headers=b''.join(p.read_bytes()for p in sorted(sdk.rglob('*.h')))
for source in [sdk/'src/rl_achievements.c',sdk/'src/rl_ra.c',sdk/'src/rl_ra_http.c',sdk/'third_party/cjson/cJSON.c']+sorted((rc/'src/runtime').glob('*.c'))+sorted((rc/'src/util').glob('*.c')):
    obj=build/'objects'/('ach_'+source.stem+'.o');stamp=obj.with_suffix('.sha256')
    digest=hashlib.sha256(source.read_bytes()+sdk_headers+json.dumps([str(c)for c in cflags]).encode()).hexdigest()
    if not obj.exists()or not stamp.exists()or stamp.read_text()!=digest:
        run(cflags+['-c',source,'-o',obj]);stamp.write_text(digest)
    objects.append(obj)
library=build/'libgoal.so'
run(common+['-shared','-static-libstdc++']+objects+['-o',library,'-Wl,--no-undefined','-Wl,-z,max-page-size=16384','-Wl,-z,common-page-size=16384','-landroid','-llog','-ldl','-lm'])
run([toolchain/'bin/llvm-strip.exe','--strip-unneeded',library])
java=args.jdk/'bin/java.exe'
android_jar=args.platform/'android.jar'
run([args.jdk/'bin/javac.exe','-encoding','UTF-8','--release','8','-classpath',android_jar,'-d',build/'classes']+list((here/'src').rglob('*.java')))
run([java,'-cp',args.build_tools/'lib/d8.jar','com.android.tools.r8.D8','--lib',android_jar,'--min-api','24','--output',build/'dex']+list((build/'classes').rglob('*.class')))
if not args.without_rom:
    for name in ['disk1/master.dex','sector-images/disk1.adf','sector-images/disk2.partial.bin','sector-images/disk1.valid','sector-images/disk2.valid']:
        shutil.copy2(here.parent/'original'/name,build/'assets/original'/name)
    (build/'assets/start').mkdir(exist_ok=True)
    shutil.copy2(here.parent/'start/Anstoss.goal',build/'assets/start/Anstoss.goal')
(build/'assets/modern').mkdir(exist_ok=True)
for name in (['master.dex','disk1.adf','Anstoss.goal'] if not args.without_rom else [])+['Datenpaket.csv','edition.patch']:
    shutil.copy2(here.parent/'modern'/name,build/'assets/modern'/name)
(build/'assets/third-party').mkdir(exist_ok=True)
shutil.copy2(root/'work/recomp/downloads/capsimg-source.zip',build/'assets/third-party/capsimg-source.zip')
license_file=next((root/'work/recomp/tools/capsimg-source').glob('*/LICENCE.txt'))
shutil.copy2(license_file,build/'assets/third-party/CAPSImg-LICENCE.txt')
for source,name in [(args.achievements_sdk/'LICENSE','RecompAchievements-LICENSE.txt'),(rc/'LICENSE','rcheevos-LICENSE.txt'),(sdk/'third_party/cjson/LICENSE','cJSON-LICENSE.txt')]:shutil.copy2(source,build/'assets/third-party'/name)
with zipfile.ZipFile(build/'assets/third-party/RecompAchievements-source.zip','w',zipfile.ZIP_DEFLATED)as z:
    for source in args.achievements_sdk.rglob('*'):
        if source.is_file()and '.git'not in source.relative_to(args.achievements_sdk).parts:z.write(source,source.relative_to(args.achievements_sdk))
(build/'assets/documentation').mkdir(exist_ok=True)
for doc in args.documentation_dir.iterdir():
    if doc.suffix in ['.md','.html','.txt']:shutil.copy2(doc,build/'assets/documentation'/doc.name)
achievement_list=args.documentation_dir.parent/'achievements/goal-events.draft.json'
if achievement_list.is_file():
    (build/'assets/achievements').mkdir(exist_ok=True);shutil.copy2(achievement_list,build/'assets/achievements/goal-events.draft.json')
resources=build/'icon-resources.zip'
run([args.build_tools/'aapt2.exe','compile','--dir',here/'res','-o',resources])
unsigned=build/'unsigned.apk'
run([args.build_tools/'aapt2.exe','link','-I',android_jar,'--manifest',here/'AndroidManifest.xml','-A',build/'assets',resources,'-o',unsigned])
normalized=build/'normalized.apk'
with zipfile.ZipFile(unsigned) as original, zipfile.ZipFile(normalized,'w') as z:
    for entry in original.infolist():
        z.writestr(entry.filename,original.read(entry.filename),compress_type=entry.compress_type)
    z.write(build/'dex/classes.dex','classes.dex',compress_type=zipfile.ZIP_DEFLATED)
    z.write(library,'lib/'+args.abi+'/libgoal.so',compress_type=zipfile.ZIP_STORED)
    assert args.abi=='arm64-v8a','Release IPF decoder is built for ARM64'
    z.write(root/'work/recomp/release10/caps-arm64/libcapsimage.so','lib/'+args.abi+'/libcapsimage.so',compress_type=zipfile.ZIP_STORED)
aligned=build/'aligned.apk'
run([args.build_tools/'zipalign.exe','-P','16','-f','4',normalized,aligned])
# Signing identity belongs to the builder and is never shipped with the sources.
key=Path(os.environ['GOAL_KEYSTORE'])
key_alias=os.environ.get('GOAL_KEYSTORE_ALIAS','release')
if not key.is_file():raise RuntimeError('GOAL_KEYSTORE must name your existing signing key')
for name in ['GOAL_KEYSTORE_PASSWORD','GOAL_KEY_PASSWORD']:
    if not os.environ.get(name):raise RuntimeError('Set '+name+' for signing')
apk=root/'outputs'/('Goal-Original-Android.apk' if args.abi=='arm64-v8a' else 'Goal-Original-Android-x86_64.apk')
if args.output:apk=args.output
apk.parent.mkdir(parents=True,exist_ok=True)
run([java,'-jar',args.build_tools/'lib/apksigner.jar','sign','--ks',key,'--ks-key-alias',key_alias,'--ks-pass','env:GOAL_KEYSTORE_PASSWORD','--key-pass','env:GOAL_KEY_PASSWORD','--out',apk,aligned])
run([java,'-jar',args.build_tools/'lib/apksigner.jar','verify','--verbose',apk])
run([args.build_tools/'zipalign.exe','-c','-P','16','4',apk])
with zipfile.ZipFile(apk) as z:assert z.testzip() is None
report={'apk':apk.name,'sha256':hashlib.sha256(apk.read_bytes()).hexdigest(),'bytes':apk.stat().st_size,'abi':args.abi,'minimum_android_api':24,'target_android_api':35,'native_page_alignment':16384,'signing':'local development certificate','device_tested':False,'version':ET.parse(here/'AndroidManifest.xml').getroot().get('{http://schemas.android.com/apk/res/android}versionName'),'bundled_game_data':not args.without_rom}
(build/'build-report.json').write_text(json.dumps(report,indent=2)+'\n')
shutil.copy2(build/'build-report.json',here/('build-report-'+args.abi+'.json'))
print(json.dumps(report,indent=2))
