#!/bin/sh
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

mkdir -p /usr/lib/cups/filter /usr/lib/cups/backend /usr/share/ppd

cp "$SCRIPT_DIR/gurich" /usr/lib/cups/filter/
cp "$SCRIPT_DIR/gurich_cbackend" /usr/lib/cups/backend/gurich
cp "$SCRIPT_DIR/"*.ppd /usr/share/ppd/

chmod 755 /usr/lib/cups/filter/gurich /usr/lib/cups/backend/gurich

