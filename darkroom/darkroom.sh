#!/bin/sh
# M-Film Darkroom: build the develop engine if needed, then open the app.
# Needs a C compiler (macOS: xcode-select --install) and Python 3.
set -e
cd "$(dirname "$0")"
make -C ../ml-dev/filmos/sim out/devtest out/FOSFILMS.BIN
exec python3 app.py "$@"
