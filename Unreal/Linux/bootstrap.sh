#!/bin/bash
# First installation only. PostgreSQL binaries under pg/ are extracted from Ubuntu packages.
set -euo pipefail
umask 077
base="$HOME/.local/share/dhaka-life"
cd "$base/game"
ip=$(tailscale ip -4)
[[ -n "$ip" && ! -e "$base/db" && ! -e "$base/env" ]]
mkdir -p "$base/socket" "$HOME/.config/systemd/user"
cat > "$base/env" <<ENV
DHAKA_BIND=$ip
PGHOST=$base/socket
PGPORT=55432
PGUSER=dhaka
PGDATABASE=dhaka
PG_BIN=$base/pg/usr/lib/postgresql/16/bin
LD_LIBRARY_PATH=$base/pg/usr/lib/x86_64-linux-gnu
ENV
set -a
source "$base/env"
set +a
"$PG_BIN/initdb" -D "$base/db" -U postgres --auth-local=trust --auth-host=reject --locale=C.UTF-8 --encoding=UTF8 --data-checksums
cat >> "$base/db/postgresql.conf" <<CONFIG
listen_addresses = ''
unix_socket_directories = '$PGHOST'
unix_socket_permissions = 0700
port = $PGPORT
max_connections = 12
shared_buffers = '32MB'
max_wal_size = '128MB'
min_wal_size = '32MB'
jit = off
log_parameter_max_length_on_error = 0
CONFIG
install -m 600 Linux/dhaka-postgres.service Linux/dhaka-life.service "$HOME/.config/systemd/user/"
systemctl --user daemon-reload
systemctl --user enable --now dhaka-postgres.service
for retry in {1..20}; do
    if "$PG_BIN/pg_isready" -q -U postgres -d postgres; then break; fi
    sleep 1
done
"$PG_BIN/createuser" -U postgres -S -D -R dhaka
"$PG_BIN/createdb" -U postgres -O dhaka dhaka
python3 accounts.py init
python3 accounts.py create rashik Rashik --home Banasree
python3 release.py configure invited --capacity 2 --support 'Rashik' --notice 'Private playtest on rashik-dev'
python3 release.py invite rashik
python3 recovery.py reconcile
