package de.edremix.goal;

import android.app.Dialog;
import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.Color;
import android.view.*;
import android.widget.*;

final class GamepadPauseDialog extends Dialog {
    interface Choice {void selected(int index);}
    private final MenuNavigation navigation=new MenuNavigation(8);
    private final Button[] buttons=new Button[8];private final Choice choice;
    GamepadPauseDialog(Context context,Choice listener,boolean axesNeutral){
        super(context);choice=listener;setTitle("Spiel pausiert");setCanceledOnTouchOutside(false);
        if(axesNeutral)navigation.axis(0);
        LinearLayout layout=new LinearLayout(context);layout.setOrientation(LinearLayout.VERTICAL);layout.setPadding(20,8,20,8);
        String[] labels={"Weiterspielen","Speichern und zum Start","Ohne Speichern zum Start","Fehlerbericht","Einstellungen","Speicherplatz wählen","Vorherige Sicherung laden","Speichern und weiterspielen"};
        for(int i=0;i<labels.length;i++){
            final int index=i;Button button=new Button(context);buttons[i]=button;button.setText(labels[i]);button.setAllCaps(false);
            button.setOnClickListener(v->activate(index));button.setOnFocusChangeListener((v,focused)->{if(focused){navigation.selected=index;highlight();}});layout.addView(button);
        }
        ScrollView scroll=new ScrollView(context);scroll.setFillViewport(true);scroll.addView(layout);setContentView(scroll);
        setOnShowListener(d->{getWindow().setLayout(WindowManager.LayoutParams.MATCH_PARENT,WindowManager.LayoutParams.WRAP_CONTENT);showSelection();});
        setOnCancelListener(d->choice.selected(0));
    }
    private void activate(int index){dismiss();choice.selected(index);}
    private void highlight(){for(int i=0;i<buttons.length;i++)if(buttons[i]!=null){boolean selected=i==navigation.selected;buttons[i].setBackgroundTintList(ColorStateList.valueOf(selected?Color.rgb(43,83,62):Color.rgb(224,228,225)));buttons[i].setTextColor(selected?Color.WHITE:Color.BLACK);}}
    private void showSelection(){buttons[navigation.selected].requestFocus();highlight();}
    private boolean confirm(int key){return key==KeyEvent.KEYCODE_BUTTON_A||key==KeyEvent.KEYCODE_BUTTON_X||key==KeyEvent.KEYCODE_ENTER||key==KeyEvent.KEYCODE_NUMPAD_ENTER||key==KeyEvent.KEYCODE_DPAD_CENTER||key==KeyEvent.KEYCODE_SPACE;}
    private boolean cancel(int key){return key==KeyEvent.KEYCODE_BUTTON_START||key==KeyEvent.KEYCODE_BUTTON_SELECT||key==KeyEvent.KEYCODE_BUTTON_B||key==KeyEvent.KEYCODE_BACK;}
    @Override public boolean dispatchKeyEvent(KeyEvent event){
        int key=event.getKeyCode();boolean down=event.getAction()==KeyEvent.ACTION_DOWN,up=event.getAction()==KeyEvent.ACTION_UP;
        if(key==KeyEvent.KEYCODE_DPAD_UP||key==KeyEvent.KEYCODE_DPAD_DOWN){if((up||(down&&event.getRepeatCount()==0))&&navigation.key(key==KeyEvent.KEYCODE_DPAD_UP?-1:1,down))showSelection();return true;}
        if(confirm(key)){if(down&&event.getRepeatCount()==0)navigation.confirmDown(key);if(up&&navigation.confirmUp(key)&&!event.isCanceled())activate(navigation.selected);return true;}
        if(cancel(key)){if(down&&event.getRepeatCount()==0)navigation.cancelDown(key);if(up&&navigation.cancelUp(key)&&!event.isCanceled())activate(0);return true;}
        return super.dispatchKeyEvent(event);
    }
    private float flat(InputDevice device,int axis,int source){InputDevice.MotionRange range=device==null?null:device.getMotionRange(axis,source);return range==null?0:range.getFlat();}
    @Override public boolean dispatchGenericMotionEvent(MotionEvent event){
        if(event.isFromSource(InputDevice.SOURCE_JOYSTICK)&&event.getActionMasked()==MotionEvent.ACTION_MOVE){
            InputDevice device=event.getDevice();
            int directions=ControllerInput.directions(event.getAxisValue(MotionEvent.AXIS_X),event.getAxisValue(MotionEvent.AXIS_Y),
                flat(device,MotionEvent.AXIS_X,event.getSource()),flat(device,MotionEvent.AXIS_Y,event.getSource()),
                event.getAxisValue(MotionEvent.AXIS_HAT_X),event.getAxisValue(MotionEvent.AXIS_HAT_Y));
            int vertical=((directions&ControllerInput.DOWN)!=0?1:0)-((directions&ControllerInput.UP)!=0?1:0);
            if(navigation.axis(vertical))showSelection();return true;
        }
        return super.dispatchGenericMotionEvent(event);
    }
    @Override public void onWindowFocusChanged(boolean focus){super.onWindowFocusChanged(focus);if(!focus)navigation.focusLost();}
}
