"""Recording session: write validated samples to timestamped files.

Default output location is the git-ignored ``recordings/`` folder next
to the recorder tool. Each capture writes three sibling files sharing
one timestamped basename:

    recordings/capture_2026-11-13_15-07-32.dat   float32 for GNU Radio
    recordings/capture_2026-11-13_15-07-32.raw   exact uint16 ADC stream
    recordings/capture_2026-11-13_15-07-32.wav   16-bit PCM for playback

All formats are mono at ``SAMPLE_RATE``. The .dat holds each ADC code
as a float32 with its identical numeric value (no offset, no
scaling) for GNU Radio's File Source (Type=Float); the .raw is the
device stream byte for byte; the .wav is standard signed PCM
(code - 32768) for audio tools.
"""

import array
import sys
import time
import wave
from pathlib import Path

# tools/recorder/recordings/ (recorder_core/ -> recorder/)
RECORDINGS_DIR = Path(__file__).resolve().parent.parent / "recordings"

FILENAME_PREFIX = "capture"

# Sibling formats written for every capture, sharing one basename.
FILE_SUFFIX = ".dat"    # float32 for GNU Radio
RAW_SUFFIX = ".raw"     # exact uint16 device stream (tests/replay)
WAV_SUFFIX = ".wav"     # 16-bit PCM for playback

# ADC sample rate (Hz). Single source of truth for recording
# metadata: if the firmware rate ever changes, change it here and
# set the same rate in the GNU Radio flowgraph.
SAMPLE_RATE = 44100


class RecordingSession:
    """An open recording (one .dat/.raw/.wav sibling set).

    Use ``RecordingSession.open()`` for the default timestamped files
    in the recordings folder, or construct directly with an explicit
    path; the given path's stem is reused for all three siblings.
    """

    def __init__(self, path):
        stem = Path(path).with_suffix("")
        self.path = stem.with_suffix(FILE_SUFFIX)
        self.raw_path = stem.with_suffix(RAW_SUFFIX)
        self.wav_path = stem.with_suffix(WAV_SUFFIX)

        self._file = open(self.path, "wb")
        self._raw_file = open(self.raw_path, "wb")
        self._wav_file = wave.open(str(self.wav_path), "wb")
        self._wav_file.setnchannels(1)
        self._wav_file.setsampwidth(2)
        self._wav_file.setframerate(SAMPLE_RATE)

        self.samples_written = 0

    @classmethod
    def open(cls, directory=None, prefix=FILENAME_PREFIX, now=None):
        """Open a new recording file set.

        directory: output folder (default: the git-ignored recordings dir)
        prefix: filename prefix (default: "capture")
        now: optional time value for testing (default: current local time)
        """

        directory = Path(directory) if directory else RECORDINGS_DIR

        directory.mkdir(parents=True, exist_ok=True)

        stamp = time.strftime(
            "%Y-%m-%d_%H-%M-%S",
            now if now is not None else time.localtime(),
        )

        path = directory / f"{prefix}_{stamp}{FILE_SUFFIX}"

        suffix = 2
        while path.exists():
            path = directory / f"{prefix}_{stamp}_{suffix}{FILE_SUFFIX}"
            suffix += 1

        return cls(path)

    def write(self, sample_bytes):
        """Append samples in dat/raw/wav formats (see module docstring).

        Input is little-endian uint16 ADC codes. A trailing odd byte,
        if any, is dropped.
        """

        count = len(sample_bytes) // 2
        if count == 0:
            return

        raw_bytes = sample_bytes[: count * 2]

        codes = array.array("H")
        codes.frombytes(raw_bytes)
        if sys.byteorder != "little":
            codes.byteswap()

        floats = array.array("f", codes)
        if sys.byteorder != "little":
            floats.byteswap()

        pcm = array.array("h", (code - 32768 for code in codes))
        if sys.byteorder != "little":
            pcm.byteswap()

        self._file.write(floats.tobytes())
        self._raw_file.write(raw_bytes)
        self._wav_file.writeframes(pcm.tobytes())
        self.samples_written += count

    def close(self):
        if self._file is not None:
            self._file.close()
            self._raw_file.close()
            self._wav_file.close()
            self._file = None

    def summary(self):
        seconds = self.samples_written / SAMPLE_RATE
        return (
            f"{self.samples_written:,} samples "
            f"({seconds:.2f} s) -> {self.path}"
        )

    def __enter__(self):
        return self

    def __exit__(self, *exc_info):
        self.close()
