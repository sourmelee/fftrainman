#!/bin/sh
# FFTrainman release launcher. Put your own Chapter1.sp and
# Final_Fantasy_Legends.jar in the "game" folder next to this file.
here="$(cd "$(dirname "$0")" && pwd)"
sp="$here/game/Chapter1.sp"
jar="$here/game/Final_Fantasy_Legends.jar"
if [ ! -f "$sp" ]; then
  echo "Put your Chapter1.sp (and Final_Fantasy_Legends.jar) in $here/game." >&2
  echo "FFTrainman includes no game files. See README-RELEASE.txt." >&2
  exit 1
fi
set -- --sp "$sp" --saves "$here/saves" "$@"
[ -f "$jar" ] && set -- --jar "$jar" "$@"
exec "$here/fftrainman_game" "$@"
