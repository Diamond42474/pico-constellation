#!/usr/bin/env python3
"""
Tests for recorder_core.session: timestamped recording files.

Runs without hardware; uses a temporary directory.
"""
import os
import struct
import sys
import tempfile
import time
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from recorder_core.session import RECORDINGS_DIR, RecordingSession


def main():
    ok = True

    with tempfile.TemporaryDirectory() as tmp:

        # 1. open() creates the directory and a timestamped data file
        t = time.struct_time((2026, 11, 13, 15, 7, 32, 0, 0, -1))
        s = RecordingSession.open(directory=tmp, now=t)
        expected = os.path.join(tmp, "capture_2026-11-13_15-07-32.dat")
        if str(s.path) != expected:
            print(f"FAIL: path {s.path} != {expected}")
            ok = False
        if not os.path.exists(s.path):
            print("FAIL: file not created")
            ok = False
        s.close()

        # 2. same-second collision gets a _2 suffix
        s2 = RecordingSession.open(directory=tmp, now=t)
        expected2 = os.path.join(tmp, "capture_2026-11-13_15-07-32_2.dat")
        if str(s2.path) != expected2:
            print(f"FAIL: collision path {s2.path} != {expected2}")
            ok = False
        s2.close()

        # 3. custom prefix
        s3 = RecordingSession.open(directory=tmp, prefix="test", now=t)
        if os.path.basename(str(s3.path)) != "test_2026-11-13_15-07-32.dat":
            print(f"FAIL: prefix not honored: {s3.path}")
            ok = False
        s3.close()

        # 4. write() counts samples; dat/raw/wav are exact conversions
        s4 = RecordingSession.open(directory=tmp, now=t)
        s4.write(b"\x01\x00" * 100)          # code 1, 100 samples
        s4.write(b"\xff\xff" * 50)           # code 65535, 50 more
        if s4.samples_written != 150:
            print(f"FAIL: samples_written {s4.samples_written} != 150")
            ok = False
        s4.close()

        with open(s4.path, "rb") as fh:
            dat_bytes = fh.read()
        if len(dat_bytes) != 600:
            print(f"FAIL: dat size {len(dat_bytes)} != 600")
            ok = False
        values = struct.unpack("<150f", dat_bytes)
        if values != (1.0,) * 100 + (65535.0,) * 50:
            print(f"FAIL: float values wrong: {values[:3]} ... {values[-3:]}")
            ok = False

        with open(s4.raw_path, "rb") as fh:
            raw = fh.read()
        if raw != b"\x01\x00" * 100 + b"\xff\xff" * 50:
            print("FAIL: raw uint16 stream differs from device bytes")
            ok = False

        with wave.open(str(s4.wav_path), "rb") as wf:
            if (
                wf.getnchannels() != 1
                or wf.getsampwidth() != 2
                or wf.getframerate() != 44100
            ):
                print(
                    f"FAIL: wav params ch={wf.getnchannels()} "
                    f"width={wf.getsampwidth()} rate={wf.getframerate()}"
                )
                ok = False
            frames = wf.readframes(wf.getnframes())
        if struct.unpack("<150h", frames) != (-32767,) * 100 + (32767,) * 50:
            print("FAIL: wav PCM values wrong")
            ok = False

        # 5. summary mentions sample count
        if "150 samples" not in s4.summary():
            print(f"FAIL: summary missing count: {s4.summary()}")
            ok = False

        # 6. explicit path via constructor (+ .raw/.wav siblings)
        p = os.path.join(tmp, "explicit.dat")
        s5 = RecordingSession(p)
        s5.write(b"\x00\x00")
        s5.close()
        if not os.path.exists(p) or os.path.getsize(p) != 4:
            print("FAIL: explicit path write")
            ok = False
        with open(s5.raw_path, "rb") as fh:
            if fh.read() != b"\x00\x00":
                print("FAIL: explicit raw sibling")
                ok = False
        with wave.open(str(s5.wav_path), "rb") as wf:
            if wf.getnframes() != 1 or struct.unpack(
                "<h", wf.readframes(1)
            ) != (-32768,):
                print("FAIL: explicit wav sibling")
                ok = False

    # 7. default recordings dir location
    parts = RECORDINGS_DIR.parts[-2:]
    if parts != ("recorder", "recordings"):
        print(f"FAIL: unexpected RECORDINGS_DIR {RECORDINGS_DIR}")
        ok = False

    print()
    print("PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
