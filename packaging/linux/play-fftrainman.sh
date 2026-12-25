#!/bin/sh
# FFTrainman release launcher. Put your own .sp chapters and
# Final_Fantasy_Legends.jar in the "game" folder next to this file.
here="$(cd "$(dirname "$0")" && pwd)"
jar="$here/game/Final_Fantasy_Legends.jar"
found=
for sp in "$here"/game/*.sp "$here"/game/*.SP; do [ -f "$sp" ] && found=1; done
if [ -z "$found" ]; then
  echo "Put your chapters (.sp) and Final_Fantasy_Legends.jar in $here/game." >&2
  echo "FFTrainman includes no game files. See README-RELEASE.txt." >&2
  exit 1
fi
[ -f "$jar" ] && set -- --jar "$jar" "$@"
exec "$here/fftrainman_game" --game "$here/game" --saves "$here/saves" "$@"
