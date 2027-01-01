#!/usr/bin/env bash
# The C++ trail must never break: 15 stops, each naming a next file that exists
# and is the next stop. CI runs this.
set -euo pipefail
file=src/app/main.cpp
for n in $(seq 1 15); do
  line=$(grep -m1 "STOP $n of 15 on the C++ trail" "$file") || { echo "$file is not stop $n"; exit 1; }
  echo "$n $file"
  [ "$n" = 15 ] && break
  next=$(sed -E 's/.*Next: //; s/,? then (.*)$/ \1/' <<< "$line")
  set -- $next
  dir=$(dirname "${1%,}")
  file=${1%,}
  [ $# -gt 1 ] && file=$dir/$2
  [ -f "$file" ] || { echo "stop $n points at $file, which does not exist"; exit 1; }
done
echo "The trail is complete."
