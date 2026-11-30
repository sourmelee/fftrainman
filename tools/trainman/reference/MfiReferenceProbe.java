package trainman.reference;

import java.io.DataInputStream;
import java.io.EOFException;
import java.util.List;
import java.util.zip.CRC32;
import mld.format.MldDocument;
import mld.format.MldReader;
import mld.decode.*;

// Test adapter only. Uses the pinned external parser; no MIDI/audio backend.
public final class MfiReferenceProbe {
    private static long checksum(byte[] bytes) {
        CRC32 crc = new CRC32(); crc.update(bytes); return crc.getValue();
    }
    private static String normalize(MldDocument document) throws Exception {
        List<DecodedTrack> tracks = new TrackDecoder().decodeAll(document);
        StringBuilder text = new StringBuilder("{\"tracks\":[");
        for (int i = 0; i < tracks.size(); ++i) {
            if (i != 0) text.append(',');
            DecodedTrack track = tracks.get(i);
            StringBuilder events = new StringBuilder();
            int used = 0;
            for (int j = 0; j < track.events.size(); ++j) {
                TrackEvent event = track.events.get(j);
                long[] row = {event.delta, event.rawTick, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0, 0};
                if (event instanceof NoteEvent) {
                    NoteEvent note = (NoteEvent) event;
                    row[2]=0; row[3]=note.status; row[6]=note.voice; row[7]=note.pitch;
                    row[8]=note.gate; row[9]=note.velocity; row[10]=note.octaveShift;
                    used += 3 + note.noteExtraBytes;
                } else if (event instanceof SystemEvent) {
                    SystemEvent system = (SystemEvent) event;
                    row[2]=1; row[3]=255; row[4]=system.command; row[5]=system.value;
                    used += 4;
                } else {
                    byte[] payload;
                    int command;
                    if (event instanceof ResourceEvent) {
                        ResourceEvent resource = (ResourceEvent) event;
                        row[2]=2; row[3]=127; command=resource.command; payload=resource.copyBody();
                    } else if (event instanceof ReservedEvent) {
                        ReservedEvent reserved = (ReservedEvent) event;
                        row[2]=3; row[3]=reserved.status; command=reserved.command; payload=reserved.copyBody();
                    } else if (event instanceof MachineDependentEvent) {
                        MachineDependentEvent machine = (MachineDependentEvent) event;
                        row[2]=4; row[3]=255; command=machine.command; payload=machine.copyPayload();
                    } else throw new IllegalStateException("Unrecognized reference event");
                    row[4]=command; row[11]=payload.length; row[12]=checksum(payload);
                    used += 3 + payload.length + (command >= 240 ? 2 : 0);
                }
                if (j != 0) events.append(',');
                events.append('[');
                for (int k = 0; k < row.length; ++k) { if (k != 0) events.append(','); events.append(row[k]); }
                events.append(']');
            }
            text.append("{\"used_bytes\":").append(used).append(",\"trailing_bytes\":")
                .append(track.rawLength-used).append(",\"events\":[").append(events).append("]}");
        }
        return text.append("],\"loop_execution\":false}").toString();
    }
    public static void main(String[] args) throws Exception {
        DataInputStream input = new DataInputStream(System.in);
        int frames = 0;
        while (true) {
            int length;
            try { length = input.readInt(); } catch (EOFException done) { break; }
            if (++frames > 1024 || length < 13 || length > 4*1024*1024) throw new IllegalArgumentException("Frame limit");
            byte[] data = new byte[length]; input.readFully(data);
            System.out.println(normalize(new MldReader().read(data)));
        }
    }
}
