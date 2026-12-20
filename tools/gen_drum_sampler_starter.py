#!/usr/bin/env python3
"""Deterministic 32-sound starter bank, within the existing factory flash region."""
import base64, json, math, os, struct, sys, zlib
from pathlib import Path
import gen_sequencer_starter as source

START, END = source.START, source.END
RATE, HEADER = 11025, 1024

def make():
    header, payload, slots = bytearray(HEADER), bytearray(), []
    original_seed = source.SEED
    try:
        for group in range(2):
            source.SEED = original_seed + group * 0x10000
            for i, (name, _, duration) in enumerate(source.ITEMS):
                # Generate alternate sounds at a slightly different source pitch.
                # Windowed-sinc filtering prevents aliasing in the 11 kHz collection.
                step = 2.0 if not group else 2.18
                count = round(duration * RATE)
                raw = source.synth(i, 2 * RATE, (count * step + 16) / (2 * RATE))
                signed = [v if v < 128 else v - 256 for v in raw]
                cutoff = .45 / step
                pcm = bytearray()
                for k in range(count):
                    pos = k * step
                    v = wsum = 0.0
                    for j in range(math.floor(pos)-11, math.floor(pos)+13):
                        x = j-pos
                        if abs(x)>=12: continue
                        w = (2*cutoff if x==0 else math.sin(2*math.pi*cutoff*x)/(math.pi*x)) * (.5+.5*math.cos(math.pi*x/12))
                        v += (signed[j] if 0<=j<len(signed) else 0)*w
                        wsum += w
                    v = v/wsum * min(1,(count-1-k)/max(1,RATE*.008))
                    pcm.append(round(max(-127,min(127,v)))&255)
                name = ("ALT " + name if group else name)[:16]
                slot = group*16+i
                struct.pack_into("<III16s",header,20+slot*28,len(payload),len(pcm),RATE,name.encode("ascii"))
                payload.extend(pcm)
                slots.append(dict(name=name,rate=RATE,pcm=base64.b64encode(pcm).decode("ascii")))
    finally:
        source.SEED = original_seed
    assert len(payload) <= END-START-HEADER
    struct.pack_into("<4sIIII",header,0,b"SMP4",4,0,len(payload),zlib.crc32(payload))
    struct.pack_into("<I",header,HEADER-4,zlib.crc32(header[:-4]))
    return bytes(header+payload),dict(format="mashina-drums-samples",version=1,slots=slots)

def make_hybrid():
    """32 deterministic, original pitched PCM8 samples rooted at MIDI 48 (C3).
    Keep the starter within the same 34-sector factory region."""
    header, payload, slots = bytearray(HEADER), bytearray(), []
    tones = [
        ("SINE", (1.0,)), ("TRI", (1.0,0,-.111,0,.04)),
        ("SAW", (1,.5,.333,.25,.2,.167,.143,.125)),
        ("SQUARE", (1,0,.333,0,.2,0,.143)),
        ("BELL", (1,.18,.42,.08,.30,.06,.12)),
        ("REED", (1,.13,.52,.08,.26,.04,.1)),
        ("ORGAN", (1,.58,.28,.15,.08)),
        ("METAL", (1,-.34,.12,.24,-.12,.06,.16,.07)),
    ]
    envelopes = [("PLUCK",.29,10),("KEY",.36,5),("SOFT",.39,2.5),("PULSE",.35,3.5)]
    freq=440*2**((48-69)/12)
    for suffix,seconds,decay in envelopes:
        for name,harmonics in tones:
            name=(name+" "+suffix)[:16]; count=round(seconds*RATE)
            norm=sum(abs(x) for x in harmonics)
            pcm=bytearray()
            for k in range(count):
                t=k/RATE
                attack=min(1,t/(.025 if suffix=="SOFT" else .004))
                release=min(1,(count-1-k)/(RATE*.012))
                env=attack*release*math.exp(-decay*t)
                sig=sum(a*math.sin(2*math.pi*freq*(j+1)*t) for j,a in enumerate(harmonics))/norm
                pcm.append(round(max(-127,min(127,119*sig*env)))&255)
            slot=len(slots)
            struct.pack_into("<III16s",header,20+slot*28,len(payload),len(pcm),RATE,name.encode("ascii"))
            payload.extend(pcm)
            slots.append(dict(name=name,rate=RATE,pcm=base64.b64encode(pcm).decode("ascii")))
    assert len(slots)==32 and len(payload)<=END-START-HEADER
    struct.pack_into("<4sIIII",header,0,b"SMP4",4,0,len(payload),zlib.crc32(payload))
    struct.pack_into("<I",header,HEADER-4,zlib.crc32(header[:-4]))
    return bytes(header+payload),dict(format="mashina-drums-samples",version=1,slots=slots)

def main():
    out = Path(sys.argv[1]); out.mkdir(parents=True,exist_ok=True)
    data,collection=make_hybrid() if os.environ.get('MASHINA_HYBRID')=='1' else make()
    (out/"starter-samples.bin").write_bytes(data)
    (out/"starter-samples.json").write_text(json.dumps(collection,separators=(",",":"))+"\n")
    print("STARTER: 32 sounds,",len(data)-HEADER,"PCM bytes,",round((len(data)-HEADER)/RATE,2),"seconds")
if __name__=="__main__":main()
