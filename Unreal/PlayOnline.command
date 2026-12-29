#!/bin/bash
# Operator launcher. Each session gets a fresh ticket via Tailscale SSH.
set -euo pipefail
cd "$(dirname "$0")"
if [[ ! -r Saved/OnlineHost ]]; then
    echo 'See docs/operations.md to configure the private host.' >&2
    exit 1
fi
read -r host operator character < Saved/OnlineHost
if [[ ! "$host" =~ ^100\.[0-9]+\.[0-9]+\.[0-9]+$ ||
      ! "$operator" =~ ^[a-z_][a-z0-9_-]*$ || ! "$character" =~ ^[a-zA-Z0-9_][a-zA-Z0-9_-]*$ ]]; then
    echo 'Invalid private host settings.' >&2
    exit 1
fi
ticket=$(ssh -o ConnectTimeout=10 -o BatchMode=yes "$operator@$host" \
    "set -eu; cd ~/.local/share/dhaka-life/game; set -a; . ../env; set +a; python3 accounts.py ticket $character")
if [[ ! "$ticket" =~ ^[0-9a-f]{64}$ ]]; then
    echo 'Could not obtain a city ticket from the host.' >&2
    exit 1
fi
export DHAKA_TICKET="$ticket"
exec ./PlayPackaged.command "-DhakaNative=$host" -DhakaWalk -DhakaProfile=M4 -NoSteam -NoMessaging -NoTrace "$@"
