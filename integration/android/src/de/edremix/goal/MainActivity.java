package de.edremix.goal;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Bundle;
import android.os.SystemClock;
import android.os.Build;
import android.content.Intent;
import android.content.ClipData;
import android.net.Uri;
import android.content.res.AssetManager;
import android.graphics.*;
import android.media.*;
import android.view.*;
import android.hardware.input.InputManager;
import android.widget.*;
import java.io.*;
import java.util.zip.*;
import java.util.concurrent.locks.LockSupport;

public final class MainActivity extends Activity {
    static { System.loadLibrary("goal"); }
    private static native long create(AssetManager assets, int startMode,boolean modern,String dataPath,String achievementSession);
    private static native void rebindAchievements(long game,String achievementSession);
    private String achievementSession="";
    private static String launcherSession(Intent intent){
        try{return AchievementSessionPolicy.validated(intent==null?null:intent.getStringExtra("RL_SESSION"));}
        catch(RuntimeException e){return "";}
    }
    private static native boolean gameDataReady(AssetManager assets,String directory);
    private static native void importImages(AssetManager assets,String first,String second,String destination,String decoder);
    private File gameDataDirectory(){return new File(getFilesDir(),"game-data");}
    private static native void installData(AssetManager assets,String source,String destination);
    private static native int nameEntryToken(long game);
    private static native String nameEntryValue(long game,int token);
    private static native void commitName(long game,int token,String value,boolean cancel);
    private static native void present(int[] original,int[] output);
    private static native int frame(long game, int[] image, short[] pcm, int joy, boolean fire, boolean firstFire);
    private static native void destroy(long game);
    private static native String failure(long game,String directory);
    private static native void savedState(long game,String filename,boolean load);
    private boolean modernTeams=true,hdGraphics=true,controlsVisible=true;private int displayMode=0;
    private int slot=0,volume=100,deadzone=24,touchSize=100,touchOpacity=49,touchLeft=10,touchRight=90,touchY=64;private boolean readableHUD=true;
    private File savedFile(){return new File(getFilesDir(),SaveSlots.name(modernTeams,slot));}
    private File dataFile(){return new File(getFilesDir(),"Datenpaket.csv");}
    private static native void importState(String source,String destination);
    private static final int IMPORT_SAVE=41,EXPORT_SAVE=42,IMPORT_DATA=43,EXPORT_DATA=44,IMPORT_DISK1=45,IMPORT_DISK2=46;
    private boolean transferBusy;
    private AlertDialog transferDialog;
    private GamepadPauseDialog pauseDialog;private AlertDialog nameDialog;
    private GameView view;
    private boolean resumed,showingDocumentation;
    private File zipReport(File directory) throws IOException {
        File output=new File(getCacheDir(),"goal-report.zip");
        try(ZipOutputStream zip=new ZipOutputStream(new BufferedOutputStream(new FileOutputStream(output)))){
            for(String name:new String[]{"run.json","cpu-state.json","video-registers.json","checkpoint.bin","ram.bin","pixels.rgb","input.txt","audio.json"}){
                File source=new File(directory,name);if(!source.isFile())continue;
                zip.putNextEntry(new ZipEntry(name));try(InputStream in=new BufferedInputStream(new FileInputStream(source))){byte[] buffer=new byte[32768];int n;while((n=in.read(buffer))!=-1)zip.write(buffer,0,n);}zip.closeEntry();
            }
        }
        return output;
    }
    private void shareReport(){
        Uri uri=Uri.parse("content://de.edremix.goal.report/last-report.zip");
        Intent send=new Intent(Intent.ACTION_SEND).setType("application/zip").putExtra(Intent.EXTRA_STREAM,uri);
        send.setClipData(ClipData.newRawUri("Goal Fehlerbericht",uri));send.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        startActivity(Intent.createChooser(send,"Fehlerbericht teilen"));
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        achievementSession=launcherSession(getIntent());
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        getWindow().getDecorView().setSystemUiVisibility(5894);
        modernTeams=getPreferences(0).getBoolean("modern",true);hdGraphics=getPreferences(0).getBoolean("hd",true);controlsVisible=getPreferences(0).getBoolean("controls",true);displayMode=getPreferences(0).getInt("aspect",0);
        slot=Math.floorMod(getPreferences(0).getInt("slot",0),5);volume=bounded("volume",100,0,100);deadzone=bounded("deadzone",24,15,40);touchSize=bounded("touchSize",100,80,150);touchOpacity=bounded("touchOpacity",49,20,90);touchLeft=bounded("touchLeft",10,8,35);touchRight=bounded("touchRight",90,65,92);touchY=bounded("touchY",64,40,85);readableHUD=getPreferences(0).getBoolean("hud",true);ControllerInput.deadzone=deadzone/100f;
        if(Build.VERSION.SDK_INT>=28){WindowManager.LayoutParams attributes=getWindow().getAttributes();attributes.layoutInDisplayCutoutMode=WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;getWindow().setAttributes(attributes);}
        showLauncher();
    }
    private int bounded(String key,int fallback,int min,int max){return Math.max(min,Math.min(max,getPreferences(0).getInt(key,fallback)));}
    private void chooseSlot(){
        String[] labels=new String[5];for(int i=0;i<5;i++){File f=new File(getFilesDir(),SaveSlots.name(modernTeams,i));labels[i]="Platz "+(i+1)+(f.isFile()?" · gespeichert":" · leer");}
        new AlertDialog.Builder(this).setTitle("Speicherplatz").setSingleChoiceItems(labels,slot,(d,w)->{slot=w;getPreferences(0).edit().putInt("slot",slot).apply();d.dismiss();if(view!=null)view.resumePlay();else showLauncher();}).setNegativeButton("Zurück",(d,w)->{if(view!=null)view.resumePlay();}).setOnCancelListener(d->{if(view!=null)view.resumePlay();}).show();
    }
    private void pickData(boolean importing){Intent intent=new Intent(importing?Intent.ACTION_OPEN_DOCUMENT:Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType(importing?"*/*":"text/csv");if(!importing)intent.putExtra(Intent.EXTRA_TITLE,"Datenpaket.csv");try{startActivityForResult(intent,importing?IMPORT_DATA:EXPORT_DATA);}catch(RuntimeException e){Toast.makeText(this,e.getMessage(),Toast.LENGTH_LONG).show();}}
    private void dataTransfer(int request,Uri uri){
        File pending=new File(getCacheDir(),"Datenpaket.tmp");try{
         if(request==IMPORT_DATA){try(InputStream in=getContentResolver().openInputStream(uri);OutputStream out=new FileOutputStream(pending)){copyData(in,out);}installData(getAssets(),pending.getAbsolutePath(),dataFile().getAbsolutePath());}
         else{try(InputStream in=dataFile().isFile()?new FileInputStream(dataFile()):getAssets().open("modern/Datenpaket.csv");OutputStream out=getContentResolver().openOutputStream(uri,"wt")){copyData(in,out);}}
         new AlertDialog.Builder(this).setMessage(request==IMPORT_DATA?"Datenpaket geprüft und übernommen. Es gilt für neue Partien; gespeicherte Partien behalten ihre Daten.":"Datenpaket exportiert.").setPositiveButton("OK",null).show();
        }catch(IOException|RuntimeException e){new AlertDialog.Builder(this).setMessage("Datenpaket: "+e.getMessage()).setPositiveButton("OK",null).show();}finally{pending.delete();}showLauncher();
    }
    private static void copyData(InputStream in,OutputStream out)throws IOException{if(in==null||out==null)throw new IOException("Datei nicht verfügbar");byte[] b=new byte[8192];int n,total=0;while((n=in.read(b))!=-1){total+=n;if(total>1048576)throw new IOException("Maximal 1 MiB");out.write(b,0,n);}}
    private void showLauncher() {
        showingDocumentation=false;
        if(!gameDataReady(getAssets(),gameDataDirectory().getAbsolutePath())){showImageSetup();return;}
        LinearLayout layout=new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);layout.setGravity(Gravity.CENTER);
        layout.setPadding(24,12,24,12);layout.setBackgroundColor(Color.rgb(12,28,20));
        TextView title=new TextView(this);title.setText("GOAL! Amiga PC-Port");title.setTextColor(Color.WHITE);title.setTextSize(28);
        layout.addView(title);
        TextView note=new TextView(this);note.setText("GOAL! Amiga PC-Port by edremix · 1.0.8");note.setTextColor(Color.LTGRAY);note.setTextSize(14);
        layout.addView(note);
        Button docs=new Button(this);docs.setText("English documentation");docs.setOnClickListener(v->showDocumentation());layout.addView(docs);
        Button slots=new Button(this);slots.setText("Speicherplatz "+(slot+1)+" / 5");slots.setOnClickListener(v->chooseSlot());layout.addView(slots);
        Button dataImport=new Button(this);dataImport.setText("Datenpaket importieren");dataImport.setOnClickListener(v->pickData(true));layout.addView(dataImport);
        Button dataExport=new Button(this);dataExport.setText("Datenpaket / Vorlage exportieren");dataExport.setOnClickListener(v->pickData(false));layout.addView(dataExport);
        if(dataFile().isFile()){Button resetData=new Button(this);resetData.setText("Standarddaten verwenden");resetData.setOnClickListener(v->{File backup=new File(getFilesDir(),"Datenpaket.csv.bak");try{try(InputStream in=new FileInputStream(dataFile());OutputStream out=new FileOutputStream(backup)){copyData(in,out);}if(!dataFile().delete())throw new IOException("Zurücksetzen fehlgeschlagen");showLauncher();}catch(IOException e){Toast.makeText(this,e.getMessage(),Toast.LENGTH_LONG).show();}});layout.addView(resetData);}
        if(savedFile().isFile()){Button resume=new Button(this);resume.setText("Gespeichertes Spiel fortsetzen");resume.setOnClickListener(v -> startGame(4));layout.addView(resume);}
        Button importButton=new Button(this);importButton.setText("Spielstand importieren");importButton.setOnClickListener(v -> pickSave(true));layout.addView(importButton);
        if(savedFile().isFile()){TextView importHint=new TextView(this);importHint.setText("Import ersetzt diesen Speicherplatz; der bisherige Stand bleibt als Sicherung.");importHint.setTextColor(Color.LTGRAY);importHint.setGravity(Gravity.CENTER);layout.addView(importHint);}
        if(savedFile().isFile()){Button exportButton=new Button(this);exportButton.setText("Spielstand exportieren");exportButton.setOnClickListener(v -> pickSave(false));layout.addView(exportButton);}
        Button displayButton=new Button(this);displayButton.setText("Einstellungen");displayButton.setOnClickListener(v->displaySettings());layout.addView(displayButton);
        Button direct=new Button(this);direct.setText("Direkt spielen");direct.setOnClickListener(v -> startGame(3));layout.addView(direct);
        Button manual=new Button(this);manual.setText("Originalmenüs öffnen");manual.setOnClickListener(v -> startGame(2));layout.addView(manual);
        Button play=new Button(this);play.setText("Spiel automatisch starten");play.setOnClickListener(v -> startGame(1));layout.addView(play);
        Button original=new Button(this);original.setText("Mit Originalintro starten");original.setOnClickListener(v -> startGame(0));layout.addView(original);
        TextView help=new TextView(this);help.setText("Links bewegen · rechts Feuer\nBeim Anstoß Feuer länger halten.");help.setGravity(Gravity.CENTER);help.setTextColor(Color.WHITE);layout.addView(help);
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);
        scroll.addView(layout,new ScrollView.LayoutParams(ScrollView.LayoutParams.MATCH_PARENT,ScrollView.LayoutParams.WRAP_CONTENT));
        setContentView(scroll);
    }

    private void showDocumentation(){
        showingDocumentation=true;LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);
        Button back=new Button(this);back.setText("Back to launcher");back.setOnClickListener(v->{showingDocumentation=false;showLauncher();});panel.addView(back);
        android.webkit.WebView web=new android.webkit.WebView(this);web.getSettings().setJavaScriptEnabled(false);web.setWebViewClient(new android.webkit.WebViewClient(){@Override public boolean shouldOverrideUrlLoading(android.webkit.WebView w,String url){if(url.startsWith("file:///android_asset/documentation/"))return false;if(url.startsWith("https://")||url.startsWith("http://")){try{startActivity(new Intent(Intent.ACTION_VIEW,Uri.parse(url)));}catch(RuntimeException e){Toast.makeText(MainActivity.this,"No browser available.",Toast.LENGTH_SHORT).show();}}return true;}});panel.addView(web,new LinearLayout.LayoutParams(-1,0,1));setContentView(panel);web.loadUrl("file:///android_asset/documentation/README.html");
    }
    private void pickImage(int request){
        if(transferBusy)return;Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");try{startActivityForResult(intent,request);}catch(RuntimeException e){new AlertDialog.Builder(this).setMessage("Cannot open the file picker: "+e.getMessage()).setPositiveButton("OK",null).show();}
    }
    private void showImageSetup(){
        LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);panel.setGravity(Gravity.CENTER);panel.setPadding(28,16,28,16);panel.setBackgroundColor(Color.rgb(12,28,20));
        TextView title=new TextView(this);title.setText("GOAL! Amiga PC-Port by edremix");title.setTextSize(22);title.setTextColor(Color.WHITE);panel.addView(title);
        TextView help=new TextView(this);help.setText("Release 1.0.8 — Original game data setup\nSelect both original Goal! v1.1 (1993), SPS 1817 IPF disk images. They are checked and imported into private app storage. No Kickstart ROM is required.\n\n"+(new File(getCacheDir(),"goal-disk1.ipf").isFile()?"First image selected. Select the second image.":"Select your first image to begin."));help.setTextColor(Color.WHITE);panel.addView(help);
        Button first=new Button(this);first.setText("Select Disk 1 IPF");first.setOnClickListener(v->pickImage(IMPORT_DISK1));panel.addView(first);
        Button second=new Button(this);second.setText("Select Disk 2 IPF and import");second.setEnabled(new File(getCacheDir(),"goal-disk1.ipf").isFile());second.setOnClickListener(v->pickImage(IMPORT_DISK2));panel.addView(second);
        Button docs=new Button(this);docs.setText("English installation and setup guides");docs.setOnClickListener(v->showDocumentation());panel.addView(docs);
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.addView(panel);setContentView(scroll);
    }
    private void receiveImage(int request,Uri uri){
        transferBusy=true;transferDialog=new AlertDialog.Builder(this).setMessage("Reading and verifying original game images…").setCancelable(false).create();transferDialog.show();
        new Thread(()->{String error=null;boolean imported=false;File first=new File(getCacheDir(),"goal-disk1.ipf"),second=new File(getCacheDir(),"goal-disk2.ipf"),target=request==IMPORT_DISK1?first:second;
         try{try(InputStream in=getContentResolver().openInputStream(uri);OutputStream out=new FileOutputStream(target)){if(in==null)throw new IOException("Cannot open selected image.");byte[] buffer=new byte[32768];int n,total=0;while((n=in.read(buffer))!=-1){total+=n;if(total>8*1024*1024)throw new IOException("Image exceeds 8 MiB.");out.write(buffer,0,n);}}
          if(request==IMPORT_DISK2){importImages(getAssets(),first.getAbsolutePath(),second.getAbsolutePath(),gameDataDirectory().getAbsolutePath(),getApplicationInfo().nativeLibraryDir+"/libcapsimage.so");imported=true;}
         }catch(IOException|RuntimeException e){error=e.getMessage();target.delete();}
         if(imported){first.delete();second.delete();}final String message=error;final boolean complete=imported;
         runOnUiThread(()->{transferBusy=false;if(isFinishing()||isDestroyed())return;if(transferDialog!=null){transferDialog.dismiss();transferDialog=null;}showLauncher();if(message!=null)new AlertDialog.Builder(this).setTitle("Game data import failed").setMessage(message).setPositiveButton("OK",null).show();else if(complete)Toast.makeText(this,"Original game data installed. Ready to play.",Toast.LENGTH_LONG).show();});
        },"GOAL image setup").start();
    }

    private void pickSave(boolean importing){
        if(transferBusy||view!=null)return;
        Intent intent=new Intent(importing?Intent.ACTION_OPEN_DOCUMENT:Intent.ACTION_CREATE_DOCUMENT)
            .addCategory(Intent.CATEGORY_OPENABLE).setType(importing?"*/*":"application/octet-stream");
        if(!importing)intent.putExtra(Intent.EXTRA_TITLE,savedFile().getName());
        try{startActivityForResult(intent,importing?IMPORT_SAVE:EXPORT_SAVE);}
        catch(RuntimeException e){new AlertDialog.Builder(this).setMessage("Dateiauswahl konnte nicht geoeffnet werden.").setPositiveButton("OK",null).show();}
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if((request==IMPORT_DISK1||request==IMPORT_DISK2)&&result==RESULT_OK&&data!=null&&data.getData()!=null&&!transferBusy&&view==null){receiveImage(request,data.getData());return;}
        if((request==IMPORT_DATA||request==EXPORT_DATA)&&result==RESULT_OK&&data!=null&&data.getData()!=null&&view==null&&!transferBusy){dataTransfer(request,data.getData());return;}
        if((request!=IMPORT_SAVE&&request!=EXPORT_SAVE)||result!=RESULT_OK||data==null||data.getData()==null)return;
        if(transferBusy||view!=null)return;
        final Uri uri=data.getData();final boolean importing=request==IMPORT_SAVE;transferBusy=true;
        transferDialog=new AlertDialog.Builder(this).setMessage(importing?"Spielstand wird geprueft und importiert ...":"Spielstand wird exportiert ...").setCancelable(false).create();transferDialog.show();
        new Thread(()->{
            String message;
            File pending=new File(getCacheDir(),"import-Spielstand.goal");
            try{
                if(importing){
                    try(InputStream input=getContentResolver().openInputStream(uri);OutputStream output=new FileOutputStream(pending)){SaveTransfer.copy(input,output);}
                    importState(pending.getAbsolutePath(),savedFile().getAbsolutePath());
                    message="Spielstand importiert. Mit Gespeichertes Spiel fortsetzen starten. Der bisherige Speicherplatz wurde ersetzt.";
                }else{
                    try(InputStream input=new FileInputStream(savedFile());OutputStream output=getContentResolver().openOutputStream(uri,"wt")){SaveTransfer.copy(input,output);}
                    message="Spielstand exportiert. Unter Windows als "+savedFile().getName()+" neben die EXE kopieren und "+(modernTeams?"Gespeichertes Spiel fortsetzen.cmd":"Original gespeichertes Spiel.cmd")+" oeffnen.";
                }
            }catch(IOException|RuntimeException e){message=(importing?"Import fehlgeschlagen: ":"Export fehlgeschlagen: ")+e.getMessage();}
            finally{if(importing&&pending.exists()&&!pending.delete())android.util.Log.w("GoalOriginal","Temporary import file retained");}
            final String detail=message;
            runOnUiThread(()->{
                transferBusy=false;if(isFinishing()||isDestroyed())return;
                if(transferDialog!=null){transferDialog.dismiss();transferDialog=null;}showLauncher();
                new AlertDialog.Builder(this).setMessage(detail).setPositiveButton("OK",null).show();
            });
        },"Goal save transfer").start();
    }
    private int settingsTab;
    private void displaySettings(){
        SettingsDraft d=new SettingsDraft();d.modern=modernTeams;d.hd=hdGraphics;d.controls=controlsVisible;d.hud=readableHUD;d.aspect=displayMode;d.volume=volume;d.deadzone=deadzone;d.size=touchSize;d.opacity=touchOpacity;d.left=touchLeft;d.right=touchRight;d.y=touchY;d.tab=settingsTab;
        new GameSettingsDialog(this,d,view!=null,new GameSettingsDialog.Listener(){
            public void apply(SettingsDraft s){
                boolean graphicsChanged=hdGraphics!=s.hd;settingsTab=s.tab;hdGraphics=s.hd;controlsVisible=s.controls;readableHUD=s.hud;displayMode=s.aspect;volume=s.volume;deadzone=s.deadzone;touchSize=s.size;touchOpacity=s.opacity;touchLeft=s.left;touchRight=s.right;touchY=s.y;if(view==null)modernTeams=s.modern;ControllerInput.deadzone=deadzone/100f;
                getPreferences(0).edit().putBoolean("modern",modernTeams).putBoolean("hd",hdGraphics).putBoolean("controls",controlsVisible).putBoolean("hud",readableHUD).putInt("aspect",displayMode).putInt("volume",volume).putInt("deadzone",deadzone).putInt("touchSize",touchSize).putInt("touchOpacity",touchOpacity).putInt("touchLeft",touchLeft).putInt("touchRight",touchRight).putInt("touchY",touchY).apply();
                if(view!=null){if(graphicsChanged)view.configureVideo();view.resumePlay();}else showLauncher();
            }
            public void cancel(){if(view!=null)view.resumePlay();}
        }).show();
    }
    private void startGame(int mode) {
        if(transferBusy)return;
        if(mode==3){try(InputStream snapshot=getAssets().open(modernTeams?"modern/Anstoss.goal":"start/Anstoss.goal")){}catch(IOException e){mode=1;}}
        long handle=0;
        try {if(mode==3&&modernTeams&&dataFile().isFile())mode=1;handle=create(getAssets(),mode==4?0:mode,modernTeams,dataFile().getAbsolutePath(),achievementSession);if(mode==4)savedState(handle,savedFile().getAbsolutePath(),true);
            view=new GameView(handle,mode);handle=0;setContentView(view);view.requestFocus();}
        catch(RuntimeException e){if(handle!=0)destroy(handle);new AlertDialog.Builder(this).setMessage(e.getMessage()).setPositiveButton("OK",null).show();}
    }
    @Override protected void onResume(){super.onResume();resumed=true;if(view!=null)view.startLoop();}
    @Override protected void onNewIntent(Intent intent){
        super.onNewIntent(intent);setIntent(intent);String next=launcherSession(intent);
        if(!next.equals(achievementSession)){
            if(view!=null){view.stopLoop();try{rebindAchievements(view.game,next);}catch(RuntimeException e){android.util.Log.w("GoalOriginal","Achievement session could not be changed");}}
            achievementSession=next;
        }
        if(view!=null)view.startLoop();
    }
    @Override protected void onPause(){resumed=false;if(view!=null)view.stopLoop();super.onPause();}
    @Override protected void onDestroy(){if(nameDialog!=null){nameDialog.dismiss();nameDialog=null;}if(pauseDialog!=null){pauseDialog.dismiss();pauseDialog=null;}if(transferDialog!=null){transferDialog.dismiss();transferDialog=null;}if(view!=null)view.close();super.onDestroy();}
    @Override public void onBackPressed(){
        if(transferBusy)return;
        if(showingDocumentation){showingDocumentation=false;showLauncher();return;}
        if(view==null){super.onBackPressed();return;}
        if(view.reporting)return;
        if(pauseDialog!=null&&pauseDialog.isShowing())return;
        boolean axesNeutral=view.padJoy==0;view.userPaused=true;view.stopLoop();
        pauseDialog=new GamepadPauseDialog(this,choice->{pauseDialog=null;pauseChoice(choice);},axesNeutral);pauseDialog.show();
    }

    private void showNameEntry(GameView target,int token){
        String current;try{current=nameEntryValue(target.game,token);}catch(RuntimeException e){target.nameDialogPending=false;target.resumePlay();return;}
        LinearLayout panel=new LinearLayout(this);panel.setOrientation(LinearLayout.VERTICAL);panel.setPadding(24,8,24,8);
        TextView hint=new TextView(this);hint.setText("Bis zu 19 Zeichen. Umlaute werden als ae, oe und ue übernommen.");panel.addView(hint);
        EditText name=new EditText(this);name.setSingleLine(true);name.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_VARIATION_PERSON_NAME|android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);name.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_DONE);name.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(NameEntryPolicy.MAX)});name.setText(current);name.selectAll();panel.addView(name);
        AlertDialog dialog=new AlertDialog.Builder(this).setTitle("Spielername").setView(panel).setPositiveButton("Übernehmen",null).setNegativeButton("Abbrechen",(d,w)->finishNameEntry(target,token,"",true)).setOnCancelListener(d->finishNameEntry(target,token,"",true)).create();nameDialog=dialog;
        dialog.setOnShowListener(d->{
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{String value=NameEntryPolicy.normalize(name.getText().toString());if(!NameEntryPolicy.supported(value)){name.setError("Bitte 1–19 Zeichen verwenden: Buchstaben, Zahlen, Leerzeichen, Bindestrich und Punkt.");return;}try{commitName(target.game,token,value,false);}catch(RuntimeException e){name.setError(e.getMessage());return;}((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).hideSoftInputFromWindow(name.getWindowToken(),0);dialog.dismiss();nameDialog=null;target.nameDialogPending=false;target.nameSubmitting=true;target.resumePlay();});
            name.setOnEditorActionListener((v,action,event)->{if(action==android.view.inputmethod.EditorInfo.IME_ACTION_DONE){dialog.getButton(AlertDialog.BUTTON_POSITIVE).performClick();return true;}return false;});
            name.requestFocus();dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE|WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
            name.postDelayed(()->{if(dialog.isShowing())((android.view.inputmethod.InputMethodManager)getSystemService(INPUT_METHOD_SERVICE)).showSoftInput(name,android.view.inputmethod.InputMethodManager.SHOW_IMPLICIT);},150);
        });dialog.show();
    }
    private void finishNameEntry(GameView target,int token,String text,boolean cancel){
        nameDialog=null;if(target.game==0)return;try{commitName(target.game,token,text,cancel);target.nameSubmitting=true;}catch(RuntimeException e){android.util.Log.w("GoalOriginal","Name entry",e);}target.nameDialogPending=false;target.resumePlay();
    }
    private void pauseChoice(int choice){
        if(view==null)return;
        if(choice==0){view.resumePlay();return;}
        if(choice==4){displaySettings();return;}
        if(choice==5){chooseSlot();return;}
        if(choice==6||choice==7){try{savedState(view.game,(choice==6?new File(savedFile().getPath()+".bak"):savedFile()).getAbsolutePath(),choice==6);Toast.makeText(this,choice==6?"Sicherung geladen":"Spiel gespeichert",Toast.LENGTH_SHORT).show();view.resumePlay();}catch(RuntimeException e){new AlertDialog.Builder(this).setMessage(e.getMessage()).setPositiveButton("Weiterspielen",(d,w)->view.resumePlay()).setOnCancelListener(d->view.resumePlay()).show();}return;}
        if(choice==3){view.captureManualReport();return;}
        if(choice==1){try{savedState(view.game,savedFile().getAbsolutePath(),false);}
            catch(RuntimeException e){new AlertDialog.Builder(this).setMessage(e.getMessage()).setPositiveButton("Weiterspielen",(dialog,which)->view.resumePlay()).setOnCancelListener(dialog->view.resumePlay()).show();return;}}
        view.close();view=null;showLauncher();
    }

    private final class GameView extends SurfaceView implements SurfaceHolder.Callback, Runnable, InputManager.InputDeviceListener {
        private long game;
        private final int startMode;
        private Bitmap bitmap;
        private int[] image;private final short[] pcm=new short[4096];
        private final Paint paint=new Paint();private final RectF target=new RectF();
        private volatile boolean running, surfaceReady, failed, reporting;
        private boolean userPaused;
        private volatile int touchJoy, keyJoy, padJoy;
        private final InputManager inputs=(InputManager)getSystemService(INPUT_SERVICE);
        private volatile boolean touchFire, keyFire, introFire;
        private boolean left,right,up,down;
        private boolean space,enter,buttonA,buttonX;
        private Thread loop;
        private volatile int fields,nameToken;private int lastNameToken;private volatile boolean nameDialogPending,nameSubmitting;
        private volatile long renderMaxNanos,computeMaxNanos,droppedPictures;
        private volatile int deviceBufferFrames,audioTargetFrames;
        private volatile int audioUnderruns;
        private void audioReport(File directory){try(FileWriter out=new FileWriter(new File(directory,"audio.json"))){out.write("{\"priming_policy\":\"device_threshold\",\"buffer_fields\":10,\"platform_underruns\":"+audioUnderruns+",\"device_buffer_frames\":"+deviceBufferFrames+",\"target_buffer_frames\":"+audioTargetFrames+",\"separate_renderer\":true,\"render_max_ms\":"+(renderMaxNanos/1000000.0)+",\"compute_max_ms\":"+(computeMaxNanos/1000000.0)+",\"dropped_pictures\":"+droppedPictures+"}");}catch(IOException e){android.util.Log.e("GoalOriginal","Audio report",e);}}
        GameView(long nativeGame,int mode){super(MainActivity.this);game=nativeGame;startMode=mode;configureVideo();setFocusableInTouchMode(true);getHolder().addCallback(this);paint.setFilterBitmap(false);inputs.registerInputDeviceListener(this,null);}
        void configureVideo(){stopLoop();if(bitmap!=null)bitmap.recycle();int w=hdGraphics?1280:320,h=hdGraphics?1024:256;bitmap=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);image=new int[w*h];}
        @Override public void surfaceCreated(SurfaceHolder holder){
            if(Build.VERSION.SDK_INT>=30)holder.getSurface().setFrameRate(50f,Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
            surfaceReady=true;startLoop();
        }
        @Override public void surfaceChanged(SurfaceHolder h,int format,int width,int height){}
        @Override public void surfaceDestroyed(SurfaceHolder holder){surfaceReady=false;stopLoop();}
        void resumePlay(){userPaused=false;startLoop();}
        synchronized void startLoop(){if(userPaused||loop!=null||!surfaceReady||!resumed||game==0||failed||reporting)return;running=true;loop=new Thread(this,"Goal original");loop.start();}
        void captureManualReport(){
            reporting=true;File directory=new File(getFilesDir(),"Goal-Fehlerbericht");String detail=failure(game,directory.getAbsolutePath());audioReport(directory);
            new Thread(()->{
                boolean packed=false;try{zipReport(directory);packed=true;}catch(IOException e){android.util.Log.e("GoalOriginal","Report ZIP",e);}
                final boolean ready=packed;runOnUiThread(()->{
                    reporting=false;if(isFinishing()||isDestroyed())return;
                    AlertDialog.Builder dialog=new AlertDialog.Builder(MainActivity.this).setTitle("Zustandsbericht").setMessage(detail).setNegativeButton("Weiterspielen",(d,w)->resumePlay()).setOnCancelListener(d->resumePlay());
                    if(ready)dialog.setPositiveButton("Bericht teilen",(d,w)->{userPaused=false;shareReport();});dialog.show();
                });
            },"Goal report").start();
        }
        void stopLoop(){
            Thread old; synchronized(this){running=false;old=loop;}
            if(old!=null&&old!=Thread.currentThread()){try{old.join();}catch(InterruptedException e){Thread.currentThread().interrupt();}}
            synchronized(this){if(loop==old)loop=null;}
            touchJoy=keyJoy=padJoy=0;space=enter=buttonA=buttonX=false;touchFire=keyFire=introFire=false;
            left=right=up=down=false;
        }
        void close(){stopLoop();inputs.unregisterInputDeviceListener(this);if(game!=0){destroy(game);game=0;}bitmap.recycle();}
        private void renderFrames(LatestVideoFrames mailbox){
            try{android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_DISPLAY);}catch(RuntimeException e){android.util.Log.w("GoalOriginal","Renderer priority",e);}
            try{
                while(true){int[] raw=mailbox.take();if(raw==null)break;long begin=SystemClock.elapsedRealtimeNanos();
                    try{
                        if(hdGraphics)present(raw,image);else System.arraycopy(raw,0,image,0,raw.length);
                        bitmap.setPixels(image,0,bitmap.getWidth(),0,0,bitmap.getWidth(),bitmap.getHeight());
                        Canvas canvas=null;
                        try{if(surfaceReady)canvas=getHolder().lockCanvas();if(canvas!=null)drawFrame(canvas);}
                        finally{if(canvas!=null)getHolder().unlockCanvasAndPost(canvas);}
                    }finally{mailbox.release(raw);renderMaxNanos=Math.max(renderMaxNanos,SystemClock.elapsedRealtimeNanos()-begin);}
                }
            }catch(InterruptedException e){Thread.currentThread().interrupt();}
             catch(RuntimeException e){android.util.Log.e("GoalOriginal","Display output",e);}
        }
        @Override public void run(){
            try{android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_AUDIO);}catch(RuntimeException e){android.util.Log.w("GoalOriginal","Audio priority",e);}
            AudioTrack speaker=null;AudioPacing clock=new AudioPacing();
            final LatestVideoFrames mailbox=new LatestVideoFrames(320*256);
            Thread renderer=new Thread(()->renderFrames(mailbox),"GOAL display");renderer.start();
            renderMaxNanos=computeMaxNanos=droppedPictures=0;deviceBufferFrames=audioTargetFrames=0;audioUnderruns=0;
            try{
                int minimum=AudioTrack.getMinBufferSize(44100,AudioFormat.CHANNEL_OUT_STEREO,AudioFormat.ENCODING_PCM_16BIT);
                if(minimum>0){
                    speaker=new AudioTrack.Builder().setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME).setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
                      .setAudioFormat(new AudioFormat.Builder().setSampleRate(44100).setChannelMask(AudioFormat.CHANNEL_OUT_STEREO).setEncoding(AudioFormat.ENCODING_PCM_16BIT).build())
                      .setBufferSizeInBytes(Math.max(minimum,AudioPacing.FIELD_SHORTS*2*AudioPacing.BUFFER_FIELDS)).setTransferMode(AudioTrack.MODE_STREAM).build();speaker.setVolume(volume/100f);
                    deviceBufferFrames=speaker.getBufferSizeInFrames();
                    // Old Android versions do not expose the device's startup
                    // threshold. Prime their entire buffer so pacing cannot
                    // wait for a playback head which has not started yet.
                    audioTargetFrames=deviceBufferFrames;
                    if(Build.VERSION.SDK_INT>=31)audioTargetFrames=Math.max(AudioPacing.PRIME_FIELDS*AudioPacing.FIELD_FRAMES,speaker.setStartThresholdInFrames(AudioPacing.PRIME_FIELDS*AudioPacing.FIELD_FRAMES));
                    clock.setTargetFrames(audioTargetFrames);
                }
            }catch(RuntimeException e){if(speaker!=null)speaker.release();speaker=null;}
            long next=SystemClock.elapsedRealtimeNanos();boolean audioStarted=false;
            try{
                while(running){
                    int[] raw=mailbox.beginWrite();long begin=SystemClock.elapsedRealtimeNanos();
                    int count=frame(game,raw,pcm,nameSubmitting?0:ControllerInput.encode(touchJoy|keyJoy|padJoy),!nameSubmitting&&(touchFire||keyFire),!nameSubmitting&&introFire);
                    computeMaxNanos=Math.max(computeMaxNanos,SystemClock.elapsedRealtimeNanos()-begin);
                    if(count<0){
                        running=false;failed=true;File directory=new File(getFilesDir(),"Goal-Fehlerbericht");
                        String detail=failure(game,directory.getAbsolutePath());if(speaker!=null)audioUnderruns=speaker.getUnderrunCount();droppedPictures=mailbox.dropped();audioReport(directory);boolean packed=false;
                        try{zipReport(directory);packed=true;}catch(IOException e){android.util.Log.e("GoalOriginal","Report ZIP",e);}
                        final boolean reportReady=packed;
                        runOnUiThread(()->{
                            AlertDialog.Builder dialog=new AlertDialog.Builder(MainActivity.this).setTitle("Spiel angehalten").setMessage(detail+"\nBitte den Fehlerbericht zur Untersuchung teilen.").setCancelable(false)
                              .setNegativeButton("Zum Start",(d,w)->{close();view=null;showLauncher();});
                            if(reportReady)dialog.setPositiveButton("Bericht teilen",(d,w)->shareReport());dialog.show();
                        });break;
                    }
                    fields++;nameToken=nameEntryToken(game);
                    if(nameToken==0){lastNameToken=0;nameSubmitting=false;}
                    else if(nameToken!=lastNameToken&&!nameDialogPending&&!nameSubmitting){
                        final int token=nameToken;lastNameToken=token;nameDialogPending=true;
                        runOnUiThread(()->{if(view!=this||game==0||failed||reporting){nameDialogPending=false;return;}userPaused=true;stopLoop();showNameEntry(this,token);});
                    }
                    if(speaker!=null){
                      try{
                        int at=0;
                        while(running&&at<count){
                            int written=speaker.write(pcm,at,count-at,audioStarted?AudioTrack.WRITE_BLOCKING:AudioTrack.WRITE_NON_BLOCKING);
                            if(written==0&&!audioStarted){speaker.play();audioStarted=true;continue;}
                            if(written<=0){speaker.release();speaker=null;next=SystemClock.elapsedRealtimeNanos();break;}
                            at+=written;clock.submitted(written);
                            if(!audioStarted&&clock.primed()){speaker.play();audioStarted=true;}
                        }
                        if(speaker!=null){if(!audioStarted&&clock.primed()){speaker.play();audioStarted=true;}if(fields%50==0)audioUnderruns=speaker.getUnderrunCount();}
                      }catch(RuntimeException e){android.util.Log.e("GoalOriginal","Audio output",e);speaker.release();speaker=null;next=SystemClock.elapsedRealtimeNanos();}
                    }
                    mailbox.publish(raw);droppedPictures=mailbox.dropped();
                    if(speaker!=null){
                        if(audioStarted){
                            try{while(running){
                                // A new audio route can change the required threshold.
                                deviceBufferFrames=speaker.getBufferSizeInFrames();
                                audioTargetFrames=Build.VERSION.SDK_INT>=31?Math.max(AudioPacing.PRIME_FIELDS*AudioPacing.FIELD_FRAMES,speaker.getStartThresholdInFrames()):deviceBufferFrames;
                                clock.setTargetFrames(audioTargetFrames);
                                long wait=clock.waitNanos(speaker.getPlaybackHeadPosition());if(wait<=0)break;LockSupport.parkNanos(wait);
                            }}catch(RuntimeException e){android.util.Log.e("GoalOriginal","Audio clock",e);speaker.release();speaker=null;next=SystemClock.elapsedRealtimeNanos();}
                        }
                    }else{
                        next+=20000000L;long now=SystemClock.elapsedRealtimeNanos();if(next<now-100000000L)next=now;
                        long wait;while(running&&(wait=next-SystemClock.elapsedRealtimeNanos())>0)LockSupport.parkNanos(wait);
                    }
                }
            }finally{
                mailbox.close();renderer.interrupt();boolean interrupted=false;
                while(renderer.isAlive()){try{renderer.join();}catch(InterruptedException e){interrupted=true;}}
                droppedPictures=mailbox.dropped();
                if(speaker!=null){try{audioUnderruns=speaker.getUnderrunCount();speaker.pause();speaker.flush();}catch(RuntimeException e){android.util.Log.e("GoalOriginal","Audio close",e);}finally{speaker.release();}}
                if(interrupted)Thread.currentThread().interrupt();
            }
        }
        private float[] touchGeometry(){return TouchLayout.geometry(getWidth(),getHeight(),touchSize,touchLeft,touchRight,touchY);}
        private float controlSize(){return touchGeometry()[3]*2.5f;}
        private boolean hudAvailable(){int dark=0,ink=0,grass=0;int w=bitmap.getWidth(),scale=w/320;for(int y=32;y<220;y+=8)for(int x=0;x<320;x+=8){int c=image[y*scale*w+x*scale],r=Color.red(c),g=Color.green(c),b=Color.blue(c);if(g>40&&g>r*13/10&&g>b*12/10)grass++;}if(grass<150)return false;for(int y=226;y<256;y++)for(int x=0;x<320;x++){int c=image[y*scale*w+x*scale];if(Color.red(c)<24&&Color.green(c)<40&&Color.blue(c)<40)dark++;else ink++;}return dark>8500&&ink>25&&ink<1000;}
        private void drawFrame(Canvas c){
            c.drawColor(Color.BLACK);float side=controlSize();float[] bounds=DisplayLayout.bounds(c.getWidth(),c.getHeight(),displayMode);
            target.set(bounds[0],bounds[1],bounds[2],bounds[3]);paint.setFilterBitmap(hdGraphics);paint.setColor(Color.WHITE);c.drawBitmap(bitmap,null,target,paint);
            if(readableHUD&&hudAvailable()){
              float width=Math.min(target.width()*.94f,target.height()*1.5f),height=width/10f,top=target.bottom-height;
              paint.setColor(Color.rgb(0,17,17));c.drawRect(target.left,Math.min(top,target.top+target.height()*7/8),target.right,target.bottom,paint);
              paint.setColor(Color.WHITE);c.drawBitmap(bitmap,new Rect(0,bitmap.getHeight()*7/8,bitmap.getWidth(),bitmap.getHeight()),new RectF(target.centerX()-width/2,top,target.centerX()+width/2,target.bottom),paint);
            }
            float pause=24*getResources().getDisplayMetrics().density;paint.setColor(Color.argb(150,12,30,24));c.drawCircle(c.getWidth()-pause,pause,pause*.7f,paint);paint.setColor(Color.WHITE);paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(pause*.8f);c.drawText("II",c.getWidth()-pause,pause*1.3f,paint);
            if(controlsVisible){
            float[] g=touchGeometry();float radius=g[3],y=g[2],leftX=g[0],rightX=g[1];
            paint.setColor(Color.argb(touchOpacity*255/100,35,47,42));c.drawCircle(leftX,y,radius,paint);c.drawCircle(rightX,y,radius,paint);
            paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(Math.max(14,side*.15f));paint.setColor(Color.argb(touchOpacity*255/100,255,255,255));
            c.drawText("▲",leftX,y-radius*.44f,paint);c.drawText("▼",leftX,y+radius*.75f,paint);
            c.drawText("◀",leftX-radius*.60f,y+radius*.15f,paint);c.drawText("▶",leftX+radius*.60f,y+radius*.15f,paint);
            c.drawText("Feuer",rightX,y+side*.05f,paint);
            }
            if(startMode==1&&fields<=2400){paint.setTextSize(14*getResources().getDisplayMetrics().scaledDensity);c.drawText("Automatischer Spielstart …",c.getWidth()/2,c.getHeight()-12,paint);}
            if(startMode==2&&fields<=994){paint.setTextSize(14*getResources().getDisplayMetrics().scaledDensity);c.drawText("Hauptmenü wird geöffnet …",c.getWidth()/2,c.getHeight()-12,paint);}
            if(startMode==3&&fields<250){paint.setTextSize(14*getResources().getDisplayMetrics().scaledDensity);c.drawText("Zum Anstoß Feuer kurz halten",c.getWidth()/2,c.getHeight()-12,paint);}
            if(startMode==0&&fields<900){paint.setTextSize(14*getResources().getDisplayMetrics().scaledDensity);c.drawText("Bild antippen: Intro überspringen",c.getWidth()/2,c.getHeight()-12,paint);}
        }
        @Override public boolean onTouchEvent(android.view.MotionEvent event){
            int action=event.getActionMasked();
            float pause=24*getResources().getDisplayMetrics().density;
            if(action==MotionEvent.ACTION_DOWN&&event.getX()>getWidth()-pause*2&&event.getY()<pause*2){onBackPressed();return true;}
            if(!controlsVisible){touchJoy=0;touchFire=false;introFire=startMode==0&&action!=MotionEvent.ACTION_UP&&action!=MotionEvent.ACTION_CANCEL;return true;}
            if(action==MotionEvent.ACTION_CANCEL){touchJoy=0;touchFire=introFire=false;return true;}
            boolean l=false,r=false,u=false,d=false,f=false,first=false;
            float[] g=touchGeometry();float side=controlSize(),cy=g[2],dead=side*.09f;
            for(int i=0;i<event.getPointerCount();i++){
                if((action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_POINTER_UP)&&i==event.getActionIndex())continue;
                float x=event.getX(i),y=event.getY(i);
                if(Math.abs(x-g[0])<=g[3]*1.25f&&Math.abs(y-cy)<=g[3]*1.25f){float dx=x-g[0],dy=y-cy;l|=dx<-dead;r|=dx>dead;u|=dy<-dead;d|=dy>dead;}
                else if(Math.abs(x-g[1])<=g[3]*1.25f&&Math.abs(y-cy)<=g[3]*1.25f)f=true;
                else first=true;
            }
            touchJoy=(l?1:0)|(r?2:0)|(u?4:0)|(d?8:0);touchFire=f;
            // The original intro uses the first fire pin; gameplay uses port two.
            introFire=first;
            return true;
        }
        private boolean key(int code,boolean pressed){
            switch(code){case KeyEvent.KEYCODE_DPAD_LEFT:left=pressed;break;case KeyEvent.KEYCODE_DPAD_RIGHT:right=pressed;break;
            case KeyEvent.KEYCODE_DPAD_UP:up=pressed;break;case KeyEvent.KEYCODE_DPAD_DOWN:down=pressed;break;
            case KeyEvent.KEYCODE_SPACE:space=pressed;break;case KeyEvent.KEYCODE_ENTER:enter=pressed;break;
            case KeyEvent.KEYCODE_BUTTON_A:buttonA=pressed;break;case KeyEvent.KEYCODE_BUTTON_X:buttonX=pressed;break;
            default:return false;}
            keyJoy=(left?1:0)|(right?2:0)|(up?4:0)|(down?8:0);keyFire=space||enter||buttonA||buttonX;return true;
        }
        private float flat(InputDevice device,int axis,int source){
            InputDevice.MotionRange range=device==null?null:device.getMotionRange(axis,source);
            return range==null?0:range.getFlat();
        }
        @Override public boolean onGenericMotionEvent(MotionEvent event){
            if(event.isFromSource(InputDevice.SOURCE_JOYSTICK)&&event.getActionMasked()==MotionEvent.ACTION_MOVE){
                InputDevice device=event.getDevice();
                padJoy=ControllerInput.directions(event.getAxisValue(MotionEvent.AXIS_X),event.getAxisValue(MotionEvent.AXIS_Y),
                    flat(device,MotionEvent.AXIS_X,event.getSource()),flat(device,MotionEvent.AXIS_Y,event.getSource()),
                    event.getAxisValue(MotionEvent.AXIS_HAT_X),event.getAxisValue(MotionEvent.AXIS_HAT_Y));
                return true;
            }
            return super.onGenericMotionEvent(event);
        }
        private void clearControls(){
            touchJoy=keyJoy=padJoy=0;touchFire=keyFire=introFire=false;
            left=right=up=down=space=enter=buttonA=buttonX=false;
        }
        @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);if(!focus)clearControls();}
        @Override public void onInputDeviceAdded(int id){}
        @Override public void onInputDeviceChanged(int id){clearControls();}
        @Override public void onInputDeviceRemoved(int id){clearControls();}
        @Override public boolean onKeyDown(int code,KeyEvent event){if(code==KeyEvent.KEYCODE_BUTTON_START||code==KeyEvent.KEYCODE_BUTTON_SELECT){if(event.getRepeatCount()==0)onBackPressed();return true;}return key(code,true)||super.onKeyDown(code,event);}
        @Override public boolean onKeyUp(int code,KeyEvent event){if(code==KeyEvent.KEYCODE_BUTTON_START||code==KeyEvent.KEYCODE_BUTTON_SELECT)return true;return key(code,false)||super.onKeyUp(code,event);}
    }
}
