"""Test the real package builder, distinct clean tag, and pitched factory PCM."""
import struct, sys, zlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import fm1pkg_make as pkg
from gen_drum_sampler_starter import make_hybrid, START, END
bank, collection = make_hybrid()
assert len(collection["slots"]) == 32
assert collection["slots"][0]["name"] == "SINE PLUCK"
assert len(bank)-1024 == struct.unpack_from("<I", bank, 12)[0]
assert zlib.crc32(bank[1024:]) == struct.unpack_from("<I", bank, 16)[0]
assert zlib.crc32(bank[:1020]) == struct.unpack_from("<I", bank, 1020)[0]
pkg.sdk_file = lambda path: bytes(512)
image = pkg.flash_image(b"\x11"*100, pkg.KEY, pkg.HYBRID_CLEAN_TAG)
assert len(image) == 0x93000
assert image[START:START+len(bank)] == bank
assert image[START+len(bank):END] == b"\xff"*(END-START-len(bank))
assert image[0x59000:START] == b"\xff"*(START-0x59000)
tag=bytearray(image[0x40e0:0x4100]);pkg.sfc(tag,0,32,-0xe0,pkg.KEY)
assert bytes(tag) == pkg.HYBRID_CLEAN_TAG != pkg.SAMPLER_CLEAN_TAG
if len(sys.argv)==3:
    ota = b"FELUCCA-LOADER-1"+bytes(1024)
    Path(sys.argv[1]).write_bytes(pkg.ufw(image, ota, "FM-1_921"))
    old = pkg.flash_image(b"\x11"*100, pkg.KEY, pkg.SAMPLER_CLEAN_TAG)
    Path(sys.argv[2]).write_bytes(pkg.ufw(old, ota, "FM-1_920"))
print("PASS: exact HYBRID pitched PCM, independent clean tag and app boundary")
