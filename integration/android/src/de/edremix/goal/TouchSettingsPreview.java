package de.edremix.goal;
import android.content.Context;
import android.graphics.*;
import android.view.*;
final class TouchSettingsPreview extends View {
 private final SettingsDraft draft;private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
 private int pointer=-1;private boolean leftPad;private float grabX,grabY;
 TouchSettingsPreview(Context c,SettingsDraft d){super(c);draft=d;setContentDescription("Touch-Tasten zum Positionieren ziehen");}
 @Override protected void onMeasure(int w,int h){int width=MeasureSpec.getSize(w);setMeasuredDimension(width,Math.max((int)(110*getResources().getDisplayMetrics().density),(int)(getResources().getDisplayMetrics().heightPixels*.28f)));}
 private float[] bounds(){float ratio=getResources().getDisplayMetrics().widthPixels/(float)getResources().getDisplayMetrics().heightPixels;float width=Math.min(getWidth(),getHeight()*ratio),height=width/ratio;return new float[]{(getWidth()-width)/2,(getHeight()-height)/2,width,height};}
 private float[] geometry(){float[] b=bounds();return TouchLayout.geometry(b[2],b[3],draft.size,draft.left,draft.right,draft.y);}
 @Override protected void onDraw(Canvas c){
  float[] b=bounds();float w=b[2],h=b[3];c.save();c.translate(b[0],b[1]);p.setStyle(Paint.Style.FILL);p.setColor(Color.rgb(24,83,47));c.drawRoundRect(0,0,w,h,14,14,p);
  p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.5f*getResources().getDisplayMetrics().density);p.setColor(Color.argb(90,235,255,237));c.drawRect(w*.04f,h*.08f,w*.96f,h*.92f,p);c.drawLine(w/2,h*.08f,w/2,h*.92f,p);c.drawCircle(w/2,h/2,h*.17f,p);p.setStyle(Paint.Style.FILL);
  float[] g=geometry();float r=g[3];p.setColor(Color.argb(draft.opacity*255/100,8,22,17));c.drawCircle(g[0],g[2],r,p);c.drawCircle(g[1],g[2],r,p);
  p.setStyle(Paint.Style.STROKE);p.setColor(Color.rgb(240,202,94));p.setStrokeWidth(pointer>=0?3:1.5f);c.drawCircle(g[0],g[2],r,p);c.drawCircle(g[1],g[2],r,p);p.setStyle(Paint.Style.FILL);
  p.setColor(Color.WHITE);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(Math.max(12*getResources().getDisplayMetrics().scaledDensity,r*.38f));c.drawText("✚",g[0],g[2]+r*.14f,p);p.setTextSize(Math.max(10*getResources().getDisplayMetrics().scaledDensity,r*.30f));c.drawText("Feuer",g[1],g[2]+r*.12f,p);c.restore();
 }
 @Override public boolean onTouchEvent(MotionEvent e){
  float[] b=bounds();int action=e.getActionMasked();if(action==MotionEvent.ACTION_DOWN){float[] g=geometry();float x=e.getX()-b[0],y=e.getY()-b[1];float leftDistance=(x-g[0])*(x-g[0])+(y-g[2])*(y-g[2]),rightDistance=(x-g[1])*(x-g[1])+(y-g[2])*(y-g[2]);if(Math.min(leftDistance,rightDistance)>g[3]*g[3]*2.25f)return false;leftPad=leftDistance<rightDistance;pointer=e.getPointerId(0);grabX=x-g[leftPad?0:1];grabY=y-g[2];getParent().requestDisallowInterceptTouchEvent(true);invalidate();return true;}
  if(pointer<0)return false;
  if(action==MotionEvent.ACTION_MOVE){int i=e.findPointerIndex(pointer);if(i>=0){draft.move(leftPad,(e.getX(i)-b[0]-grabX)*100/b[2],(e.getY(i)-b[1]-grabY)*100/b[3]);invalidate();}return true;}
  if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL||(action==MotionEvent.ACTION_POINTER_UP&&e.getPointerId(e.getActionIndex())==pointer)){pointer=-1;getParent().requestDisallowInterceptTouchEvent(false);invalidate();if(action==MotionEvent.ACTION_UP)performClick();return true;}return true;
 }
 @Override public boolean performClick(){super.performClick();return true;}
}
