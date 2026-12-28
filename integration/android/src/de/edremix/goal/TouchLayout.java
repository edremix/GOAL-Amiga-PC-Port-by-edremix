package de.edremix.goal;
final class TouchLayout {
 static float[] geometry(float w,float h,int size,int left,int right,int vertical){
  float radius=Math.min(Math.min(w*.08f,h*.28f)*size/100f,Math.min(w*.19f,h*.45f));
  float x=Math.max(radius,Math.min(w-radius,w*left/100f));
  float z=Math.max(radius,Math.min(w-radius,w*right/100f));
  float y=Math.max(radius,Math.min(h-radius,h*vertical/100f));
  return new float[]{x,z,y,radius};
 }
}
