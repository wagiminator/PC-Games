#!/bin/sh
# LOW END: screenshots of every screen in both languages; texts that had to shrink are reported (LE_CHECK_TEXT)
# tour.sh BUILD_DIR OUT_DIR
B=${1:-build}; O=${2:-/tmp/tour}
export LE_CHECK_TEXT=1
for lang in en de; do
  mkdir -p "$O/$lang"
  s() { name=$1; shift; "$B/lowend" --test --lang $lang "$@" --shot "$O/$lang/$name.png" >/dev/null 2>>"$O/$lang/warn.txt"; }
  : > "$O/$lang/warn.txt"
  s title --state title --seconds 0.5 --stars 30
  s gigs --state gigs --seconds 0.5 --stars 30
  s workshop --state workshop --seconds 0.5 --stars 30
  s setup --state setup --seconds 0.5
  s setup_test --state setup --seconds 0.5 --bass
  s options --state options --seconds 0.5
  for g in 0 1 2 3 4 5 6; do
    s pick$g --state game$g --seconds 0.5
    s howto$g --state game$g --seconds 0.6 --click 510,514@0.2
    s pause$g --state game$g --level 1 --seconds 0.6 --press Escape@0.3
  done
  s lock_play --state game0 --level 2 --auto --seconds 8
  s lock_end --state game0 --level 1 --auto --seconds 53
  s gig_play --state game0 --gig 4 --auto --seconds 20
  s roots_play --state game1 --level 5 --auto --seconds 12
  s roots_end --state game1 --level 1 --auto --seconds 42
  s walk_play --state game2 --level 6 --auto --seconds 2.5
  s walk_fail --state game2 --level 4 --seconds 1.5 --press Digit1@0.3 --press Digit1@0.4 --press Digit7@0.5 --press KeyC@0.8
  s walk_end --state game2 --level 3 --auto --seconds 8
  s rush_play --state game3 --level 3 --auto --seconds 9
  s rush_end --state game3 --level 1 --auto --seconds 62
  for l in 1 2 3 4 5 6; do s ear$l --state game4 --level $l --auto --seconds 3.2; done
  s ear_end --state game4 --level 1 --auto --seconds 50
  for l in 1 2 3 4 5 6; do s pedals$l --state game5 --level $l --seconds 1 --click 290,330@0.5; done
  s pedals_end --state game5 --level 2 --auto --seconds 3
  s sound_play --state game6 --level 4 --seconds 3 --press Digit3@1.5
  s sound_play5 --state game6 --level 2 --seconds 3 --press Digit1@1.5
  s sound_end --state game6 --level 1 --auto --seconds 25
done
