#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
SOURCE="$SCRIPT_DIR/bin/run-plugin"
TARGET_DIR="${JUCELOADER_BIN:-$HOME/.local/bin}"
TARGET="$TARGET_DIR/run-plugin"

OUTER_PROJECT="$(git -C "$SCRIPT_DIR" rev-parse --show-superproject-working-tree 2>/dev/null || true)"

if [ -n "$OUTER_PROJECT" ]; then
    echo "run-plugin: error: this JuceKit is a submodule of $OUTER_PROJECT, so run-plugin would change with that project's version of it. Install from a separate clone of JuceKit." >&2
    exit 1
fi

mkdir -p "$TARGET_DIR"

if [ -e "$TARGET" ] && [ ! -L "$TARGET" ]; then
    echo "run-plugin: error: $TARGET exists and is not a symlink" >&2
    exit 1
fi

ln -sf "$SOURCE" "$TARGET"
echo "Linked $SOURCE to $TARGET"

case ":$PATH:" in
    *":$TARGET_DIR:"*) ;;
    *) echo "warning: $TARGET_DIR is not on your PATH" >&2 ;;
esac
