package de.edremix.goal;

// Three reusable buffers: producer, most recent pending frame, consumer.
// Publishing never waits for display/HD work; only obsolete pictures are dropped.
final class LatestVideoFrames {
    private final int[][] buffers;
    private int writing=-1,ready=-1,reading=-1;
    private boolean closed;
    private long dropped;
    LatestVideoFrames(int pixels){buffers=new int[][]{new int[pixels],new int[pixels],new int[pixels]};}
    synchronized int[] beginWrite(){
        if(closed)return null;
        if(writing!=-1)throw new IllegalStateException("Frame already being written");
        for(int i=0;i<3;i++)if(i!=ready&&i!=reading){writing=i;return buffers[i];}
        throw new IllegalStateException("Frame buffer ownership");
    }
    synchronized void publish(int[] frame){
        if(writing<0||buffers[writing]!=frame)throw new IllegalStateException("Foreign frame");
        if(!closed){if(ready>=0)dropped++;ready=writing;notifyAll();}writing=-1;
    }
    synchronized int[] take()throws InterruptedException{
        if(reading!=-1)throw new IllegalStateException("Frame still being displayed");
        while(!closed&&ready<0)wait();
        if(closed)return null;
        reading=ready;ready=-1;return buffers[reading];
    }
    synchronized void release(int[] frame){
        if(reading<0||buffers[reading]!=frame)throw new IllegalStateException("Foreign displayed frame");
        reading=-1;
    }
    synchronized long dropped(){return dropped;}
    synchronized void close(){closed=true;ready=-1;notifyAll();}
}
