package de.edremix.goal;

// Directions remain independent until the final Amiga quadrature encoding.
final class ControllerInput {
    static volatile float deadzone=.24f;
    static final int LEFT=1,RIGHT=2,UP=4,DOWN=8;
    static int axis(float value,float flat){
        float dead=Math.max(deadzone,flat);
        return value < -dead ? -1 : value > dead ? 1 : 0;
    }
    static int directions(float x,float y,float flatX,float flatY,float hatX,float hatY){
        int h=axis(hatX,0),v=axis(hatY,0);
        if(h==0)h=axis(x,flatX);if(v==0)v=axis(y,flatY);
        return (h<0?LEFT:h>0?RIGHT:0)|(v<0?UP:v>0?DOWN:0);
    }
    static int encode(int directions){
        boolean l=(directions&LEFT)!=0,r=(directions&RIGHT)!=0;
        boolean u=(directions&UP)!=0,d=(directions&DOWN)!=0;
        if(l&&r)l=r=false;if(u&&d)u=d=false;
        return (l?512:0)|((u^l)?256:0)|(r?2:0)|((d^r)?1:0);
    }
}
