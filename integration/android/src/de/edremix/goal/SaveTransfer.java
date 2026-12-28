package de.edremix.goal;
import java.io.*;

final class SaveTransfer {
    static final long MAX_BYTES=18L*1024*1024;
    static long copy(InputStream input,OutputStream output) throws IOException {return copy(input,output,MAX_BYTES);}
    static long copy(InputStream input,OutputStream output,long limit) throws IOException {
        if(input==null||output==null)throw new IOException("Datei konnte nicht geoeffnet werden.");
        byte[] buffer=new byte[32768];long total=0;
        while(true){
            int n=input.read(buffer);
            if(n<0)break;
            if(n==0){int value=input.read();if(value<0)break;buffer[0]=(byte)value;n=1;}
            if(n>limit-total)throw new IOException("Datei ist groesser als ein Goal-Spielstand.");
            output.write(buffer,0,n);total+=n;
        }
        if(total==0)throw new IOException("Die Datei ist leer.");
        output.flush();return total;
    }
}
