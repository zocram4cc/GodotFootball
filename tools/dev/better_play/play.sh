#!/usr/bin/bash
# play.sh VARIANT STEPS HOME AWAY SEED LEVEL: one ten-minute match of the variant into the database.
# Needs PES_MATCH and REPORT (the programs), PES_EXE, STATE and ROOT (the start state and the game folder of the dt18 wanted), DB and a folder TMP.
set -o pipefail
name=$TMP/$1-$3-$4-$5-$6
PES_PLAY_LOG=$name "$PES_MATCH" "$STATE" "$PES_EXE" "$ROOT" --home $3 --away $4 --seed $5 --minutes 10 --extra-time 0 --shoot-out 0 --level $6 --better-play $2 --one-match </dev/null 2>$name.err | "$REPORT" >$name.report ||
  { echo "failed: $name: $(tail -n 1 $name.err)"; exit 1; }
python3 "$(dirname "$0")/play_log.py" add "$DB" $1 $3 $4 $5 $6 $name && rm $name.*
