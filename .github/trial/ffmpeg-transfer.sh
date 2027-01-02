#!/bin/bash
# ffmpeg-transfer.sh <url> <temp-file>: stream the pinned archive to <temp-file> under a
# physical write bound. head -c 12557533 admits at most one byte past the exact archive
# size (12557532), whatever the response advertises: on Ubuntu 22.04, curl's size option
# can only refuse an advertised size (stream enforcement starts at curl 8.4), so curl's
# own output file would be unbounded for a response without one. pipefail makes a curl
# failure (including the write error when head closes the pipe on an overlong stream)
# the script's status; the caller still requires the exact size and pinned digest,
# which reject the one-byte overflow sentinel.
set -o pipefail
url=${1:?usage: ffmpeg-transfer.sh <url> <temp-file>}
tmp=${2:?usage: ffmpeg-transfer.sh <url> <temp-file>}
curl -sS --fail "$url" | head -c 12557533 > "$tmp"
