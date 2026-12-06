"""Recording session: write validated samples to a timestamped file.

Default output location is the git-ignored ``recordings/`` folder next
to the recorder tool. Files are named with a local-time timestamp:

    recordings/capture_2026-11-13_15-07-32.dat

The file is a headerless stream of little-endian float32 samples in
GNU Radio's raw binary format: feed it to a File Source block with
Type=Float and set the flowgraph sample rate to ``SAMPLE_RATE``.
Each sample holds the exact numeric value of the uint16 ADC code
that produced it -- no offset, no scaling.
"""

import array
import sys
import time
from pathlib import Path

# tools/recorder/recordings/ (recorder_core/ -> recorder/)
RECORDINGS_DIR = Path(__file__).resolve().parent.parent / "recordings"

FILENAME_PREFIX = "capture"

# Recordings are headerless float32 streams for GNU Radio File Source.
FILE_SUFFIX = ".dat"

# ADC sample rate (Hz). Single source of truth for recording
# metadata: if the firmware rate ever changes, change it here and
# set the same rate in the GNU Radio flowgraph.
SAMPLE_RATE = 44100


class RecordingSession:
    """An open recording file.

    Use ``RecordingSession.open()`` for the default timestamped file in
    the recordings folder, or construct directly with an explicit path.
    """

    def __init__(self, path):
        self.path = Path(path)
        self._file = open(self.path, "wb")
        self.samples_written = 0

    @classmethod
    def open(cls, directory=None, prefix=FILENAME_PREFIX, now=None):
        """Open a new recording file.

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
        """Append samples converted to little-endian float32.

        Input is little-endian uint16 ADC codes. Each code is written
        as a float32 holding the identical numeric value, so nothing
        is offset or scaled. float32 represents every uint16 value
        exactly. A trailing odd byte, if any, is dropped.
        """

        count = len(sample_bytes) // 2
        if count == 0:
            return

        codes = array.array("H")
        codes.frombytes(sample_bytes[: count * 2])
        if sys.byteorder != "little":
            codes.byteswap()

        samples = array.array("f", codes)
        if sys.byteorder != "little":
            samples.byteswap()

        self._file.write(samples.tobytes())
        self.samples_written += count

    def close(self):
        if self._file is not None:
            self._file.close()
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
