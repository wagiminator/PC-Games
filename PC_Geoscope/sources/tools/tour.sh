#!/bin/sh
# GEOSCOPE: screenshots of every screen in both languages; texts that had to shrink are reported (GEO_CHECK_TEXT)
# tour.sh BUILD_DIR OUT_DIR
B=${1:-build}; O=${2:-/tmp/tour}
export GEO_CHECK_TEXT=1
for lang in en de; do
  mkdir -p "$O/$lang"
  s() { name=$1; shift; "$B/geoscope" --test --lang $lang "$@" --shot "$O/$lang/$name.png" >/dev/null 2>>"$O/$lang/warn.txt"; }
  : > "$O/$lang/warn.txt"
  s title --state title --seconds 0.5
  s cabinet --state cabinet --found 40 --seconds 0.5
  s cabinet_card --state cabinet --found 40 --seconds 0.6 --click 360,330@0.3
  s options --state options --seconds 0.5
  for g in 0 1 2 3 4 5 6; do
    s pick$g --state game$g --seconds 0.5
    s howto$g --state game$g --seconds 0.6 --click 520,0@0.1 --press Escape@0.2 --click 640,382@0.4 --level 1
    s pause$g --state game$g --level 1 --seconds 0.6 --press Escape@0.3
  done
  s fl_play --state game0 --level 4 --auto --seconds 5
  s fl_guide --state game0 --level 4 --auto --seconds 7.0
  s fl_result --state game0 --level 4 --auto --seconds 8.3
  s fl_end --state game0 --level 1 --auto --seconds 52
  s mi_play --state game1 --level 4 --auto --seconds 3.5
  s mi_rock --state game1 --level 1 --auto --seconds 9.5
  s mi_result --state game1 --level 1 --auto --seconds 11
  s la_play --state game2 --level 4 --seconds 0.5 --move 980,300@0.2
  s la_result --state game2 --level 2 --auto --seconds 14
  s lv_prep --state game3 --level 3 --seconds 0.5
  s lv_play --state game3 --level 5 --auto --seconds 14
  s lv_end --state game3 --level 1 --auto --seconds 40
  s mk_play --state game4 --level 2 --auto --seconds 5
  s mk_end --state game4 --level 3 --auto --seconds 24
  s vw_play --state game5 --level 2 --auto --seconds 3
  s vw_end --state game5 --level 2 --auto --seconds 10
  s oc_play --state game6 --level 3 --auto --seconds 30
  s oc_end --state game6 --level 1 --seconds 1 --click 1066,640@0.5
done
