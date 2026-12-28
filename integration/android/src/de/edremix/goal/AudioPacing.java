package de.edremix.goal;

// Playback head is an unsigned 32-bit stereo-frame counter, not a short count.
final class AudioPacing {
    static final int RATE=44100,FIELD_FRAMES=882,FIELD_SHORTS=1764;
    static final int BUFFER_FIELDS=10,PRIME_FIELDS=5;
    private long lastHead,playedFrames,writtenShorts,targetFrames=(long)PRIME_FIELDS*FIELD_FRAMES;
    void setTargetFrames(int frames){if(frames<1)throw new IllegalArgumentException("buffer target");targetFrames=frames;}
    long queuedFrames(int playbackHead){
        long head=playbackHead&0xffffffffL;
        playedFrames+=(head-lastHead)&0xffffffffL;lastHead=head;
        return Math.max(0,writtenShorts/2-playedFrames);
    }
    void submitted(int shorts){if(shorts<0)throw new IllegalArgumentException("samples");writtenShorts+=shorts;}
    boolean primed(){return writtenShorts/2>=targetFrames;}
    long waitNanos(int playbackHead){
        long excess=queuedFrames(playbackHead)-targetFrames;
        // Recheck frequently so pause/surface loss can stop promptly.
        return excess<=0?0:Math.min(10000000L,excess*1000000000L/RATE);
    }
}
