# Linux capture replay tool

This tool feeds a recorded ADC capture into the **actual Peregrine Constellation
decoder chain** and prints the CRC-valid packets it finds:

```
FSK decoder -> bit-stuff unstuffing -> byte assembler -> packet decoder -> packet_t
```

It compiles on Linux with CMake. It does not run the Pico ADC, USB, network,
orchestrator, or transmitter; it replaces only the sample source with the file.
The decoding code is the real library code, not a mock or a Python port.

## Build

From this directory:

```bash
cmake -S . -B build
cmake --build build
```

The output is `build/replay_capture`. If your peregrine checkout is elsewhere:

```bash
cmake -S . -B build -DPEREGRINE_DIR=/path/to/peregrine-constellation
cmake --build build
```

## Run

The attached capture is a recorder `.dat` (headerless little-endian float32 ADC
codes) at 500 baud / 44100 Hz. Defaults are set for that case:

```bash
./build/replay_capture /path/to/capture.dat
```

Explicit form:

```bash
./build/replay_capture capture.dat 500 44100 0 0.10
#                      file     baud  fs       uint16 threshold
```

- `uint16=0` for the recorder `.dat` (float32); `uint16=1` for `.raw`
  (little-endian uint16). A `.raw` extension is also detected automatically.
- `threshold` is the FSK power threshold. The pconfig default is 0.5, but this
  capture needs about 0.10 (see below). Use `0.02` through `0.30` to tune.
- The tool prints each packet's source/destination/id/TTL/type/length/CRC, the
  payload hex, and ASCII, plus the approximate sample/time where it was decoded.

Example output from the attached capture at 500/44100/threshold 0.10:

```
PACKET 0 at ~sample ... : src=0x01 dst=0x02 id=110 ttl=10 type=1 len=9 crc=0x034F
  hex: 4B 4D 37 44 45 4A 31 31 30
  asc:KM7DEJ110
PACKET 1 ... id=111 ... KM7DEJ111
PACKET 2 ... id=112 ... KM7DEJ112
RESULT: 3 packet(s) decoded ...
```

## Threshold sweep

```bash
BIN=./build/replay_capture ./sweep.sh /path/to/capture.dat 500 44100
```

This runs thresholds 0.02–0.50 and prints the packet count for each, useful for
seeing how much margin a capture has.

## Important: threshold/gain

The attached capture decodes cleanly with the real decoder at 500 baud / 44100 Hz
using a threshold around **0.02–0.25**. At the pconfig default of **0.5** it
decodes nothing, because this capture's amplitude is below that threshold. At
0.30 it decodes 2 of 3; at 0.25 it decodes all 3. This is a gain/level issue,
not a baud-rate issue: the 500 baud decoder works for this capture.

If your live firmware uses 0.5 and also sees no packets, check the receive
gain/AGC and the threshold; the tool can be used to find the threshold before
changing hardware. Conversely, do not assume a lower threshold is always better:
very low thresholds can admit noise, although the preamble and CRC keep false
packets unlikely.

Also note the working-tree `pconfig.h` still says `pconfigBAUD_RATE (250)` while
its comments and this capture use 500. The tool explicitly configures 500/44100;
make sure the firmware build that produced the capture used the same baud and
sample rate. The tool prints a warning when the CLI values differ from pconfig.

## Format notes

- Recorder `.dat`: headerless little-endian float32, mono, 44100 Hz by default;
  each value is the ADC code (the recorder writes uint16 codes as float32).
- Recorder `.raw`: little-endian uint16 ADC codes.
- The tool assumes a 12-bit ADC code centered at 2048 and clamps to 0..4095.
  If you have a 16-bit or otherwise scaled capture, adjust the centering/clamping
  before feeding it; the actual decoder uses the same 2048 centering.
- The capture may contain dropouts/zeros; the decoder will still decode the
  packets it sees, but a gap can lose a packet or desynchronize the next one.

## What this does not cover

- It does not exercise the Pico ADC/DMA, USB recorder, radio/AGC, antenna,
  transmit path, orchestrator/MAC, ACK/retry, or CRC/link-layer behavior.
- It does not implement a threshold sweep automatically; use `./sweep.sh` or
  pass different thresholds.
- The packet CRC is the existing additive CRC, not a stronger CRC; the tool
  prints whatever the actual decoder accepts.