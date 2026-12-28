package de.edremix.goal;
final class SettingsDraft {
 boolean modern,hd,controls,hud;
 int aspect,volume,deadzone,size,opacity,left,right,y,tab;
 void move(boolean leftPad,float horizontal,float vertical){
  int x=Math.round(horizontal);if(leftPad)left=Math.max(8,Math.min(35,x));else right=Math.max(65,Math.min(92,x));y=Math.max(40,Math.min(85,Math.round(vertical)));
 }
 void resetTouch(){size=100;opacity=49;left=10;right=90;y=64;controls=true;}
}
