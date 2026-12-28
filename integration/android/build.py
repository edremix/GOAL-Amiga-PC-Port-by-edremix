"""Manual, dependency-free APK build; tool paths can be supplied explicitly."""
from pathlib import Path
import argparse, subprocess, zipfile, shutil, json, hashlib, os
import xml.etree.ElementTree as ET

here=Path(__file__).resolve().parent
root=here.parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--jdk',type=Path,required=True)
parser.add_argument('--build-tools',type=Path,required=True)
parser.add_argument('--platform',type=Path,required=True)
parser.add_argument('--ndk',type=Path,required=True)
parser.add_argument('--kernel-source',type=Path,required=True,help='private full.cpp generated from the user-owned disc images')
parser.add_argument('--abi',choices=['arm64-v8a'],default='arm64-v8a')
parser.add_argument('--work-dir',type=Path,required=True,help='private scratch directory outside the repository')
parser.add_argument('--capsimg',type=Path,required=True,help='locally built ARM64 libcapsimage.so')
parser.add_argument('--capsimg-source-archive',type=Path,required=True,help='archive of the exact pinned CAPSImg checkout')
parser.add_argument('--capsimg-license',type=Path,required=True)
parser.add_argument('--modern-data-dir',type=Path,required=True,help='private/local generated modern edition files')
parser.add_argument('--output',type=Path,required=True)
parser.add_argument('--documentation-dir',type=Path,default=root/'Documentation')
parser.add_argument('--achievements-sdk',type=Path,required=True)
args=parser.parse_args()
build=args.work_dir.resolve()
asset_root=(build/'assets').resolve();assert asset_root.is_relative_to(build)
if asset_root.exists():shutil.rmtree(asset_root)
for sub in ['objects' ,'classes','dex','assets/original/disk1','assets/original/sector-images']:
    (build/sub).mkdir(parents=True,exist_ok=True)
def run(command):
    print('RUN',str(command[0]),' '.join(map(str,command[1:4])),flush=True)
    subprocess.run([str(c) for c in command],check=True)
toolchain=args.ndk/'toolchains/llvm/prebuilt/windows-x86_64'
compiler=toolchain/'bin/clang++.exe'
core=root/'integration/shared'
sdk=args.achievements_sdk/'sdk'
if not (sdk/'include/rl_achievements.h').is_file():parser.error('Provide the pinned RecompAchievements source checkout with --achievements-sdk')
revision=subprocess.run(['git','-C',str(args.achievements_sdk),'rev-parse','HEAD'],check=True,capture_output=True,text=True).stdout.strip()
if revision!='e4646fba61fe46442ccbc87c1690a74dd9b73de5':parser.error('RecompAchievements checkout must be e4646fba61fe46442ccbc87c1690a74dd9b73de5')
if not args.kernel_source.is_file()or not args.capsimg.is_file()or not args.capsimg_source_archive.is_file()or not args.capsimg_license.is_file()or not args.modern_data_dir.is_dir():parser.error('Private kernel, local decoder/source/license and modern edition inputs must exist')
target={'arm64-v8a':'aarch64-linux-android24','x86_64':'x86_64-linux-android24'}[args.abi]
common=[compiler,'--target='+target,'--sysroot='+str(toolchain/'sysroot'),'-std=c++17','-O2','-fPIC','-fvisibility=hidden','-fexceptions','-frtti','-I'+str(core),'-I'+str(here/'native'),'-I'+str(root/'integration/windows')]
objects=[]
headers=[core/name for name in ['runtime.hpp','video.hpp','audio.hpp']]
source_jobs=[('kernel',args.kernel_source),('video',core/'video.cpp'),('audio',core/'audio.cpp'),('jni_bridge',here/'native/jni_bridge.cpp')]
for object_name,source in source_jobs:
    obj=build/'objects'/(object_name+'.o')
    stamp=obj.with_suffix('.sha256')
    dependencies=headers+([root/'integration/windows'/name for name in ['native_state.hpp','save_game.hpp','data_overrides.hpp','data_schema.hpp','localization_fix.hpp','modern_video.hpp','diagnostic.hpp','goal_achievements.hpp','achievement_session.hpp']]+[core/name for name in ['ipf_import.hpp','sha256.hpp','import_expected.hpp']]+[sdk/'include/rl_achievements.h',here/'native/game_session.hpp',here/'native/human_name_input.hpp'] if object_name=='jni_bridge' else [])
    source_flags=common+(['-I'+str(sdk/'include')]if object_name=='jni_bridge'else [])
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
(build/'assets/modern').mkdir(exist_ok=True)
for name in ['Datenpaket.csv','edition.patch']:
    shutil.copy2(args.modern_data_dir/name,build/'assets/modern'/name)
(build/'assets/third-party').mkdir(exist_ok=True)
shutil.copy2(args.capsimg_source_archive,build/'assets/third-party/capsimg-source.zip')
shutil.copy2(args.capsimg_license,build/'assets/third-party/CAPSImg-LICENCE.txt')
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
    z.write(args.capsimg,'lib/'+args.abi+'/libcapsimage.so',compress_type=zipfile.ZIP_STORED)
aligned=build/'aligned.apk'
run([args.build_tools/'zipalign.exe','-P','16','-f','4',normalized,aligned])
# Signing identity belongs to the builder and is never shipped with the sources.
key=Path(os.environ['GOAL_KEYSTORE'])
key_alias=os.environ.get('GOAL_KEYSTORE_ALIAS','release')
if not key.is_file():raise RuntimeError('GOAL_KEYSTORE must name your existing signing key')
for name in ['GOAL_KEYSTORE_PASSWORD','GOAL_KEY_PASSWORD']:
    if not os.environ.get(name):raise RuntimeError('Set '+name+' for signing')
apk=args.output
apk.parent.mkdir(parents=True,exist_ok=True)
run([java,'-jar',args.build_tools/'lib/apksigner.jar','sign','--ks',key,'--ks-key-alias',key_alias,'--ks-pass','env:GOAL_KEYSTORE_PASSWORD','--key-pass','env:GOAL_KEY_PASSWORD','--out',apk,aligned])
run([java,'-jar',args.build_tools/'lib/apksigner.jar','verify','--verbose',apk])
run([args.build_tools/'zipalign.exe','-c','-P','16','4',apk])
with zipfile.ZipFile(apk) as z:assert z.testzip() is None
report={'apk':apk.name,'sha256':hashlib.sha256(apk.read_bytes()).hexdigest(),'bytes':apk.stat().st_size,'abi':args.abi,'minimum_android_api':24,'target_android_api':35,'native_page_alignment':16384,'signing':'local development certificate','device_tested':False,'version':ET.parse(here/'AndroidManifest.xml').getroot().get('{http://schemas.android.com/apk/res/android}versionName'),'bundled_game_data':False,'kernel_source_sha256':hashlib.sha256(args.kernel_source.read_bytes()).hexdigest(),'capsimg_sha256':hashlib.sha256(args.capsimg.read_bytes()).hexdigest(),'recomp_achievements_sdk_commit':revision}
(build/'build-report.json').write_text(json.dumps(report,indent=2)+'\n')
print(json.dumps(report,indent=2))
