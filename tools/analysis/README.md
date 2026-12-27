# Analysis tools

Offline helpers for inspecting raw ADC captures. These do not talk to the
Pico; they work on raw little-endian uint16 captures, typically produced by
[`recorder/`](../recorder/).

Requirements:

```bash
cd tools/analysis
python3 -m venv .venv
. .venv/bin/activate
pip install -r requirements.txt
```

The scripts use relative filenames, so run them from this directory.

## Files

### `dsp.py`

Exploratory DSP/visualization for `capture.raw`:

- bandpass filters around 1200 Hz and 2200 Hz,
- envelope detection and a simple soft metric,
- prints detected edges/bits to stdout,
- writes `output.png`.

Edit the constants at the top (`FILENAME`, `SAMPLE_RATE`, `LOW_TONE`,
`HIGH_TONE`, `BAUD_RATE`) for a different capture.

> Note: the time axis uses `SAMPLE_RATE` (86400) while the filter design
> uses 76800. That inconsistency is inherited from the original script;
> verify the rates before trusting the plotted results.

### `graph_csv.py`

Reads `output.csv` and plots the `y2200` and `metric` columns (the `y1200`
line is commented out), writing `output_csv.png`.

There is no script in this folder that writes `output.csv` — it expects a
CSV from an external or older pipeline. If you don't have one, this script
will fail on first run.

### `center-shift.py`

One-off helper that reads `capture.raw`, subtracts 2048 to convert the
unsigned ADC values to centered signed samples, and writes
`capture_centered2.wav` at 76800 Hz.

Filenames and the sample rate are hardcoded. Run it from the directory
containing `capture.raw`.

### `recorded_data/`

Sample captures and plots from earlier experiments:

| File | What it is |
|---|---|
| `capture.raw` | Raw uint16 input used by the scripts above. |
| `capture_centered.wav` | Centered WAV; checked-in header is legacy 26.4 kHz, 48 kHz equivalent 28.8 kHz. |
| `capture_centered2.wav` | Centered WAV; checked-in header is legacy 70.4 kHz, 48 kHz equivalent 76.8 kHz (output of `center-shift.py`). |
| `output.png` | Example plot from `dsp.py`. |
| `output_csv.png` | Example plot from `graph_csv.py`. |

These are experiment artifacts, not build inputs. The checked-in WAVs
are legacy 44 kHz-based captures with 26.4/70.4 kHz headers; the
script defaults above use the 48 kHz equivalents (86400/76800, with
28800 for the 26.4 kHz-style centered output). To reproduce the old
plots, set the constants back to 79200/70400/26400.

## Requirements

`requirements.txt` lists `numpy`, `scipy`, `matplotlib`, and `pandas`.
`graph_csv.py` needs pandas; the original manifest omitted it.