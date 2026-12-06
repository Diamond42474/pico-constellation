# HTML / UI asset tools

Build steps for the firmware's web UI: compress the HTML source and embed
it into a C header.

## Files

### `compress_html.py`

Minifies an HTML file:

```bash
python3 compress_html.py input.html
# writes input_compressed.html

python3 compress_html.py input.html -o output.html
```

The compressor removes comments and collapses whitespace. It is intentionally
simple, not a full HTML minifier.

### `html_to_header.py`

Converts an HTML file into a C header containing a `static const char[]`
string literal:

```bash
python3 html_to_header.py input.html
# writes input.h

python3 html_to_header.py input.html ui.h --name ui_page --guard UI_PAGE_H
```

Defaults: output is `<input>.h`; the variable and include-guard names are
derived from the filename. `--name` and `--guard` override them.

### `update_html.sh`

Regenerates the embedded UI header from `html/home.html`:

```bash
tools/html/update_html.sh
```

This writes `html/home_compressed.html` and
`pico-constellation/include/ui/pages/home_page.h`. It works from any
directory and changes the working directory to the repo root internally.

## Notes

- The generated header is committed; run this after editing
  `html/home.html`.
- The firmware's `ui/` code includes the generated header directly.