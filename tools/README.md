# Pico Constellation — Tools

Host-side helpers for Pico Constellation. The firmware itself lives in
[`pico-constellation/`](pico-constellation/); this folder contains the tools
used to capture, analyze, and build assets around it.

## Contents

| Folder | What it's for | Needs hardware? |
|---|---|---|
| [`recorder/`](recorder/) | Captures the ADC sample stream from a Pico over USB serial, with frame validation and statistics. | Yes — recorder firmware + USB serial port. |
| [`analysis/`](analysis/) | Offline DSP/visualization scripts for raw audio captures, plus the sample captures they use. | No. |
| [`html/`](html/) | Compresses the web UI and embeds it into a C header for the firmware. | No. |
| [`firmware/`](firmware/) | Firmware helpers: memory reporting and raw-audio-to-C-header conversion. | No. |
| [`replay_capture/`](replay_capture/) | Linux replay of a `.dat`/`.raw` capture through the real Peregrine decoder, printing CRC-valid packets. | No. |

## Notes

- Each folder has its own `requirements.txt` and a README with usage.
- Use a virtual environment per folder; the recorder launchers create one
  automatically.
- The old `scripts/` folder has been renamed to `tools/`. If you have
  bookmarks or shell aliases pointing at `scripts/`, update them.
- These are host tools; none of them are compiled into the firmware except
  the generated HTML header produced by `html/update_html.sh`.

## Quick start

Record a capture:

```bash
cd tools/recorder
./record.sh --port /dev/ttyACM0 --duration 30
```

Rebuild the embedded UI header:

```bash
tools/html/update_html.sh
```

Check firmware memory use:

```bash
python3 tools/firmware/mem_report.py build/pico-constellation/pico-constellation.elf
```

Replay a capture through the real decoder:

```bash
cd tools/replay_capture
cmake -S . -B build
cmake --build build
./build/replay_capture path/to/capture.dat
BIN=./build/replay_capture ./sweep.sh path/to/capture.dat 500 44100
```