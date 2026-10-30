#!/bin/sh
set -e

TARGET=""
REMOTE_DIR="/opt/cups/driver"

usage() {
	echo "Usage: $0 <user@host> [-d <remote_dir>]"
	echo "Example: $0 root@debianlounge.galleon.co.za -d /opt/cups/driver"
	exit 1
}

while [ $# -gt 0 ]; do
	case "$1" in
		-d|--dir)
			if [ -z "$2" ]; then
				usage
			fi
			REMOTE_DIR="$2"
			shift 2
			;;
		-h|--help)
			usage
			;;
		-*)
			echo "Unknown option: $1"
			usage
			;;
		*)
			if [ -z "$TARGET" ]; then
				TARGET="$1"
			else
				REMOTE_DIR="$1"
			fi
			shift
			;;
	esac
done

if [ -z "$TARGET" ]; then
	usage
fi

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
DIST_DIR="$SCRIPT_DIR/dist"

if [ ! -d "$DIST_DIR" ] || [ ! -f "$DIST_DIR/gurich" ]; then
	echo "ERROR: $DIST_DIR is missing or not built yet."
	exit 1
fi

echo "==> Copying dist files to $TARGET:$REMOTE_DIR..."
ssh "$TARGET" "mkdir -p '$REMOTE_DIR'"
scp "$DIST_DIR/gurich" "$DIST_DIR/gurich_cbackend" "$DIST_DIR/"*.ppd "$DIST_DIR/install.sh" "$TARGET:$REMOTE_DIR/"
ssh "$TARGET" "chmod +x '$REMOTE_DIR/install.sh' '$REMOTE_DIR/gurich' '$REMOTE_DIR/gurich_cbackend'"

echo "==> Done. Files deployed to $TARGET:$REMOTE_DIR"
