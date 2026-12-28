package de.edremix.goal;

final class MenuNavigation {
    final int count;int selected;
    private boolean axisReady;
    private int confirmKey=-1,cancelKey=-1;
    private int previousDirection,keyDirection,axisDirection;
    MenuNavigation(int entries){if(entries<1)throw new IllegalArgumentException();count=entries;}
    void move(int direction){selected=(selected+direction+count)%count;}
    private boolean navigate(){int direction=keyDirection!=0?keyDirection:axisDirection;boolean changed=direction!=0&&direction!=previousDirection;previousDirection=direction;if(changed)move(direction);return changed;}
    boolean key(int direction,boolean pressed){if(pressed)keyDirection=direction;else if(keyDirection==direction)keyDirection=0;return navigate();}
    boolean axis(int direction){
        if(!axisReady){if(direction==0)axisReady=true;return false;}
        axisDirection=direction;return navigate();
    }
    void confirmDown(int key){if(confirmKey<0)confirmKey=key;}
    boolean confirmUp(int key){if(key!=confirmKey)return false;confirmKey=-1;return true;}
    void cancelDown(int key){if(cancelKey<0)cancelKey=key;}
    boolean cancelUp(int key){if(key!=cancelKey)return false;cancelKey=-1;return true;}
    void focusLost(){axisReady=false;previousDirection=keyDirection=axisDirection=0;confirmKey=cancelKey=-1;}
}
