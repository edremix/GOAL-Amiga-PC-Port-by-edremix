#define GOAL_ACHIEVEMENTS
#include "game_session.hpp"
#include "native_state.hpp"
#include "data_overrides.hpp"
#include "ipf_import.hpp"
#include <jni.h>
#include <android/asset_manager_jni.h>
#include <android/log.h>
#include <memory>

static std::filesystem::path installed_root;
static std::vector<uint8_t> asset(AAssetManager* manager,const char* path){
 std::unique_ptr<AAsset,decltype(&AAsset_close)> file(AAssetManager_open(manager,path,AASSET_MODE_BUFFER),AAsset_close);
 if(!file){if(!installed_root.empty()&&std::filesystem::exists(installed_root/path))return GoalImport::read(installed_root/path,20*1024*1024);throw std::runtime_error(std::string("Missing game data: ")+path);}
 auto length=AAsset_getLength64(file.get());
 if(length<0||length>20*1024*1024)throw std::runtime_error("invalid asset length");
 std::vector<uint8_t> result(size_t(length),0);size_t at=0;
 while(at<result.size()){
  int n=AAsset_read(file.get(),result.data()+at,result.size()-at);
  if(n<=0)throw std::runtime_error("incomplete original asset");at+=size_t(n);
 }
 return result;
}
extern "C" JNIEXPORT jlong JNICALL Java_de_edremix_goal_MainActivity_create(JNIEnv* env,jclass,jobject assets,jint start_mode,jboolean modern,jstring data_path,jstring session){
 try{
  auto manager=AAssetManager_fromJava(env,assets);if(!manager)throw std::runtime_error("asset manager unavailable");
  const char* data_chars=env->GetStringUTFChars(data_path,nullptr);if(!data_chars)return 0;std::filesystem::path data_file(data_chars);env->ReleaseStringUTFChars(data_path,data_chars);installed_root=data_file.parent_path()/"game-data";
  bool snapshot=false;{auto name=modern?"modern/Anstoss.goal":"start/Anstoss.goal";AAsset* candidate=AAssetManager_open(manager,name,AASSET_MODE_UNKNOWN);snapshot=candidate!=nullptr;if(candidate)AAsset_close(candidate);}
  if(start_mode==3&&!snapshot)start_mode=1;
  auto master=asset(manager,modern?"modern/master.dex":"original/disk1/master.dex"),disk=asset(manager,modern?"modern/disk1.adf":"original/sector-images/disk1.adf");
  bool changed=false;
  if(modern&&std::filesystem::exists(data_file))changed=GoalData::apply(read_saved_game(data_file),master,disk);
  if(changed&&start_mode==3)start_mode=1;
  auto game=std::make_unique<GameSession>(std::move(master),std::move(disk),asset(manager,"original/sector-images/disk2.partial.bin"),
   asset(manager,"original/sector-images/disk1.valid"),asset(manager,"original/sector-images/disk2.valid"),start_mode==3?0:unsigned(start_mode));
  if(start_mode==3)restore_original_state(game->cpu,game->devices,game->host,game->video,game->memory,game->pixels,asset(manager,modern?"modern/Anstoss.goal":"start/Anstoss.goal"));
  GoalLocale::state(game->memory);
  std::string channel;
  if(session&&env->GetStringUTFLength(session)<160){const char* chars=env->GetStringUTFChars(session,nullptr);if(!chars)return 0;channel=chars;env->ReleaseStringUTFChars(session,chars);}
  game->enable_achievements(channel.c_str(),changed,start_mode==3);
  return reinterpret_cast<jlong>(game.release());
 }catch(const std::exception& e){
  __android_log_print(ANDROID_LOG_ERROR,"GoalOriginal","Initialization: %s",e.what());
  env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());return 0;
 }
}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_rebindAchievements(JNIEnv* env,jclass,jlong handle,jstring session){
 auto game=reinterpret_cast<GameSession*>(handle);if(!game||!session)return;
 if(env->GetStringUTFLength(session)>=160)return;
 const char* chars=env->GetStringUTFChars(session,nullptr);if(!chars)return;std::string channel(chars);env->ReleaseStringUTFChars(session,chars);
 try{game->enable_achievements(channel.c_str(),game->achievement_custom_data,true);}catch(const std::exception& e){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());}
}
extern "C" JNIEXPORT jint JNICALL Java_de_edremix_goal_MainActivity_frame(JNIEnv* env,jclass,jlong handle,jintArray image,jshortArray pcm,jint joy,jboolean fire,jboolean first_fire){
 auto game=reinterpret_cast<GameSession*>(handle);
 if(!game||env->GetArrayLength(image)!=320*256||env->GetArrayLength(pcm)<1764)return -1;
 try{
  int status=game->advance(uint32_t(joy)&0x303,fire,first_fire);
  if(status){__android_log_print(ANDROID_LOG_ERROR,"GoalOriginal","Stop %d at PC %x: %s",status,game->cpu.pc,game->error.c_str());return -1;}
  // No HD work on the audio/game thread. Presentation consumes an owned copy.
  const auto& argb=game->presentation.rgb(game->pixels.data(),false);
  env->SetIntArrayRegion(image,0,jsize(argb.size()),reinterpret_cast<const jint*>(argb.data()));
  if(game->audio.pcm.size()>size_t(env->GetArrayLength(pcm)))return -1;
  env->SetShortArrayRegion(pcm,0,jsize(game->audio.pcm.size()),game->audio.pcm.data());
  return jint(game->audio.pcm.size());
 }catch(const std::exception& e){game->status=-2;game->error=e.what();__android_log_print(ANDROID_LOG_ERROR,"GoalOriginal","Frame: %s",e.what());return -1;}
}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_destroy(JNIEnv*,jclass,jlong handle){delete reinterpret_cast<GameSession*>(handle);}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_importState(JNIEnv* env,jclass,jstring source,jstring destination){
 const char* from=env->GetStringUTFChars(source,nullptr);if(!from)return;
 const char* to=env->GetStringUTFChars(destination,nullptr);if(!to){env->ReleaseStringUTFChars(source,from);return;}
 std::string error;try{import_saved_game(from,to);}catch(const std::exception& e){error=e.what();}
 env->ReleaseStringUTFChars(source,from);env->ReleaseStringUTFChars(destination,to);
 if(!error.empty())env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),error.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_savedState(JNIEnv* env,jclass,jlong handle,jstring filename,jboolean load){
 auto game=reinterpret_cast<GameSession*>(handle);if(!game){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),"Spielzustand nicht verfuegbar.");return;}
 const char* path=env->GetStringUTFChars(filename,nullptr);if(!path)return;
 std::string error;
 try{if(load)game->resume(path);else game->save(path);}catch(const std::exception& e){error=e.what();}
 env->ReleaseStringUTFChars(filename,path);
 if(!error.empty())env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),error.c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_de_edremix_goal_MainActivity_failure(JNIEnv* env,jclass,jlong handle,jstring directory){
 auto game=reinterpret_cast<GameSession*>(handle);if(!game)return env->NewStringUTF("Spielzustand nicht verfuegbar");
 const char* path=env->GetStringUTFChars(directory,nullptr);if(!path)return nullptr;
 bool saved=write_failure_report(path,game->cpu,game->devices,game->host,game->video,game->memory,game->pixels,game->input_history,game->status,"1.0.8");
 env->ReleaseStringUTFChars(directory,path);auto text=halt_description(game->status,game->cpu.pc)+(saved?"\nFehlerbericht gespeichert.":"\nFehlerbericht konnte nicht gespeichert werden.");
 return env->NewStringUTF(text.c_str());
}

extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_installData(JNIEnv* env,jclass,jobject assets,jstring source,jstring destination){
 const char* from=env->GetStringUTFChars(source,nullptr);if(!from)return;
 const char* to=env->GetStringUTFChars(destination,nullptr);if(!to){env->ReleaseStringUTFChars(source,from);return;}
 std::string error;try{auto manager=AAssetManager_fromJava(env,assets);if(!manager)throw std::runtime_error("Asset manager");installed_root=std::filesystem::path(to).parent_path()/"game-data";auto master=asset(manager,"modern/master.dex"),disk=asset(manager,"modern/disk1.adf"),bytes=read_saved_game(from);GoalData::apply(bytes,master,disk);write_saved_game(to,bytes);}catch(const std::exception& e){error=e.what();}
 env->ReleaseStringUTFChars(source,from);env->ReleaseStringUTFChars(destination,to);
 if(!error.empty())env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),error.c_str());
}

extern "C" JNIEXPORT jboolean JNICALL Java_de_edremix_goal_MainActivity_gameDataReady(JNIEnv* env,jclass,jobject assets,jstring directory){
 auto manager=AAssetManager_fromJava(env,assets);if(!manager)return false;AAsset* built=AAssetManager_open(manager,"original/disk1/master.dex",AASSET_MODE_UNKNOWN);if(built){AAsset_close(built);return true;}
 const char* chars=env->GetStringUTFChars(directory,nullptr);if(!chars)return false;std::filesystem::path root(chars);env->ReleaseStringUTFChars(directory,chars);
 try{for(auto entry:{std::pair<const char*,uintmax_t>{"original/disk1/master.dex",161654},{"original/sector-images/disk1.adf",901120},{"original/sector-images/disk2.partial.bin",901120},{"original/sector-images/disk1.valid",1760},{"original/sector-images/disk2.valid",1760},{"modern/master.dex",161654},{"modern/disk1.adf",901120}})if(!std::filesystem::is_regular_file(root/entry.first)||std::filesystem::file_size(root/entry.first)!=entry.second)return false;return true;}catch(...){return false;}
}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_importImages(JNIEnv* env,jclass,jobject assets,jstring first,jstring second,jstring destination,jstring decoder){
 std::array<jstring,4> args{first,second,destination,decoder};std::array<std::string,4> values;
 for(unsigned i=0;i<4;i++){const char* chars=env->GetStringUTFChars(args[i],nullptr);if(!chars)return;values[i]=chars;env->ReleaseStringUTFChars(args[i],chars);}
 try{auto manager=AAssetManager_fromJava(env,assets);if(!manager)throw std::runtime_error("Asset manager unavailable.");auto files=GoalImport::prepare(GoalImport::read(values[0]),GoalImport::read(values[1]),asset(manager,"modern/edition.patch"),values[3]);GoalImport::install(files,values[2]);}catch(const std::exception& e){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());}
}

extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_present(JNIEnv* env,jclass,jintArray original,jintArray output){
 if(env->GetArrayLength(original)!=320*256||env->GetArrayLength(output)!=1280*1024){env->ThrowNew(env->FindClass("java/lang/IllegalArgumentException"),"Presentation size");return;}
 try{
 static thread_local ModernVideo renderer;
 static thread_local std::vector<uint32_t> source(320*256);
 env->GetIntArrayRegion(original,0,320*256,reinterpret_cast<jint*>(source.data()));if(env->ExceptionCheck())return;
 const auto& pixels=renderer.argb(source.data(),true);env->SetIntArrayRegion(output,0,jsize(pixels.size()),reinterpret_cast<const jint*>(pixels.data()));
 }catch(const std::exception& e){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());}
}

extern "C" JNIEXPORT jint JNICALL Java_de_edremix_goal_MainActivity_nameEntryToken(JNIEnv*,jclass,jlong handle){
 auto game=reinterpret_cast<GameSession*>(handle);return game&&!game->status?jint(HumanNames::active(game->cpu,game->memory)):0;
}
extern "C" JNIEXPORT jstring JNICALL Java_de_edremix_goal_MainActivity_nameEntryValue(JNIEnv* env,jclass,jlong handle,jint token){
 auto game=reinterpret_cast<GameSession*>(handle);try{if(!game||HumanNames::active(game->cpu,game->memory)!=uint32_t(token))throw std::runtime_error("Name field is no longer active.");return env->NewStringUTF(HumanNames::text(game->memory,uint32_t(token)).c_str());}catch(const std::exception& e){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());return nullptr;}
}
extern "C" JNIEXPORT void JNICALL Java_de_edremix_goal_MainActivity_commitName(JNIEnv* env,jclass,jlong handle,jint token,jstring value,jboolean cancel){
 auto game=reinterpret_cast<GameSession*>(handle);const char* chars=env->GetStringUTFChars(value,nullptr);if(!chars)return;std::string text(chars);env->ReleaseStringUTFChars(value,chars);
 try{if(!game)throw std::runtime_error("Game is not available.");game->keyboard.replace(game->cpu,game->memory,uint32_t(token),text,cancel);}catch(const std::exception& e){env->ThrowNew(env->FindClass("java/lang/IllegalStateException"),e.what());}
}
