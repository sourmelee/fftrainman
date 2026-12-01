package mld.semantic;

import java.io.DataInputStream;
import java.io.EOFException;
import java.util.ArrayList;
import mld.decode.TrackDecoder;
import mld.decode.TrackEvent;
import mld.format.MldReader;
import mld.format.MldDocument;

// Test-only adapter in the reference package to access its package-private API.
public final class MfiDispatchReference {
    public static void main(String[] args) throws Exception {
        DataInputStream input = new DataInputStream(System.in);
        while (true) {
            int length;
            try { length=input.readInt(); } catch(EOFException end) { break; }
            if (length<13 || length>4*1024*1024) throw new IllegalArgumentException("frame limit");
            byte[] data=new byte[length]; input.readFully(data);
            MldDocument document=new MldReader().read(data);
            NativeEventScheduler.Execution execution=NativeEventScheduler.schedule(
                new TrackDecoder().decodeAll(document), new ArrayList<String>());
            StringBuilder output=new StringBuilder("{\"infinite\":").append(execution.loop.hasInfiniteLoop())
                .append(",\"finite_rewinds\":").append(execution.loop.finiteRewindCount).append(",\"events\":[");
            for(int i=0;i<execution.events.size();i++) {
                if(i!=0) output.append(',');
                TrackEvent e=execution.events.get(i);
                output.append('[').append(e.trackIndex).append(',').append(e.eventIndex).append(',').append(e.rawTick).append(']');
            }
            System.out.println(output.append("]}"));
        }
    }
}
