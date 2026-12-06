#!/bin/bash
# Regenerate the embedded UI header from html/home.html.
# Safe to run from any directory.

set -euo pipefail
cd "$(dirname "$0")/../.."

# Compress HTML
python3 tools/html/compress_html.py html/home.html

# Update headers
python3 tools/html/html_to_header.py html/home_compressed.html pico-constellation/include/ui/pages/home_page.h