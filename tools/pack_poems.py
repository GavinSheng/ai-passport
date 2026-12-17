"""Make a local-only voice pack from the same ordered table used by the firmware."""
import argparse
import ctypes as c
import ctypes.util
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import wave

ROOT = Path(__file__).resolve().parents[1]
FRAME = 640  # 40 ms at 16 kHz


def encode(lib, pcm, packet):
    encoder = c.create_string_buffer(lib.opus_encoder_get_size(1))
    decoder = c.create_string_buffer(lib.opus_decoder_get_size(1))
    if (lib.opus_encoder_init(encoder, 16000, 1, 2048) or  # OPUS_APPLICATION_VOIP
            lib.opus_encoder_ctl(encoder, 4002, packet * 200) or  # bitrate
            lib.opus_encoder_ctl(encoder, 4006, 0) or  # no VBR
            lib.opus_decoder_init(decoder, 16000, 1)):
        raise RuntimeError("Opus setup failed")
    buf = c.create_string_buffer(packet)
    check = c.create_string_buffer(FRAME * 2)
    pcm += bytes(FRAME * 2)  # flush encoder delay
    for i in range(0, len(pcm), FRAME * 2):
        block = pcm[i:i + FRAME * 2].ljust(FRAME * 2, b'\0')
        if (lib.opus_encode(encoder, block, FRAME, buf, packet) != packet or
                lib.opus_decode(decoder, buf, packet, check, FRAME, 0) != FRAME):
            raise RuntimeError(f"Invalid Opus frame at byte {i}")
        yield buf.raw


def pack(args, folder):
    lib = c.CDLL(args.lib)
    poems = json.loads((ROOT / "assets/data/tangshi_300.json").read_text())
    offsets = [0]
    data = bytearray()
    for i, poem in enumerate(poems):
        text = '。'.join([poem['title'], poem['author'], ''.join(poem['paragraphs'])])
        path = folder / f'{i:03d}.wav'
        if not args.wav_dir:
            subprocess.run(['say', '-v', 'Tingting', '-r', '150', '-o', str(path),
                            '--data-format=LEI16@16000', text], check=True)
        with wave.open(str(path)) as w:
            if w.getparams()[:3] != (1, 2, 16000):
                raise ValueError(path)
            pcm = w.readframes(w.getnframes())
            if len(pcm) != w.getnframes() * 2 or len(pcm) < 32000 or not any(pcm):
                raise ValueError(path)
        for frame in encode(lib, pcm, args.packet):
            data.extend(frame)
        offsets.append(len(data))
    header = struct.pack(f'<{len(offsets)+2}I', args.packet, len(poems), *offsets)
    dest = ROOT / 'assets/music/poems.bin'
    dest.parent.mkdir(exist_ok=True)
    dest.write_bytes(header + data)
    print(len(poems), 'poems,', len(data) // args.packet, 'frames,',
          len(data) / args.packet * .04, 'seconds,', dest.stat().st_size, 'bytes')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lib', default=ctypes.util.find_library('opus') or 'libopus.dylib')
    parser.add_argument('--wav-dir', type=Path, help='Use existing 000.wav through 299.wav')
    parser.add_argument('--packet', type=int, choices=range(30, 61), default=40)
    options = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        pack(options, options.wav_dir or Path(tmp))
