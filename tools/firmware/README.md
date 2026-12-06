# Firmware helper tools

Host-side utilities for Pico Constellation firmware builds. These are not
compiled into the firmware.

## `mem_report.py`

Prints flash/RAM usage from an ELF using `arm-none-eabi-size`:

```bash
python3 mem_report.py path/to/pico-constellation.elf
```

`build.sh` calls this after a build. Note: the script hardcodes 4 MB flash
and 512 KB RAM; a pico2_w has 2 MB flash and 528 KB RAM, so the percentages
are off for that board. Update the constants if you target a different chip.

## `convert_to_header.py`

Converts a raw uint16 file into a C header containing a `uint16_t` array:

```bash
python3 convert_to_header.py capture.raw capture_data.h --name capture_data
```

The header defines `<NAME>_LEN` and the array. Requires numpy. This is not
referenced by the current build; use it if you want to embed raw samples in
firmware.

## Requirements

- `mem_report.py` needs `arm-none-eabi-size` from the ARM toolchain.
- `convert_to_header.py` needs numpy.