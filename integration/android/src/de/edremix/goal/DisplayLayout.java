package de.edremix.goal;
final class DisplayLayout {
    static float[] bounds(int width,int height,int mode){
        if(width<=0||height<=0)return new float[]{0,0,0,0};
        if(mode==0)return new float[]{0,0,width,height};
        float ratio=mode==1?4f/3:mode==2?16f/9:mode==3?32f/9:mode==5?21f/9:320f/256;
        float w=width,h=w/ratio;if(h>height){h=height;w=h*ratio;}
        return new float[]{(width-w)/2,(height-h)/2,(width+w)/2,(height+h)/2};
    }
}
