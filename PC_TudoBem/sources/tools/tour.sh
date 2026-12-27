#!/bin/sh
# Tudo bem?: a robot plays every conversation and every game, and every screen is photographed.
# Missing recordings and texts that had to shrink to fit their box are reported. tour.sh [BUILD_DIR [OUT_DIR]]
B=${1:-build}; O=${2:-/tmp/tour}; mkdir -p "$O"
export TB_CHECK_TEXT=1 XDG_DATA_HOME="$O/settings"
L=${LNG:-de}                                       # the language of the explanations: LNG=en for English
s() { name=$1; shift; "$B/tudobem" --test --lang $L --every 6 "$@" --shot "$O/$name.png" 2>&1 | grep -v "^state" | sort -u | sed "s/^/$name: /"; }
TALKS="lucia ivo bia cafe chico yumi banca cida tiao fogao rafa neide feijao juca marina fazenda jacira tonho mar ju severino festa iara taina encontro"
GAMES="padaria radio zahlen kueche wege safari trommeln cordel woche"
ALL=; for c in $TALKS; do ALL="$ALL --set hearts_$c=3"; done; for g in $GAMES; do ALL="$ALL --set stars_${g}0=2"; done
rm -rf "$XDG_DATA_HOME"
for v in title brief karte vila optionen album; do s $v --state $v --seconds 1; done
for sex in ${SEX:-m f}; do
  F=; [ $sex = f ] && F=--fem
  for l in ${LEVELS:-1 2 3}; do
    for c in $TALKS; do s talk_${c}_$l$sex --state talk --scene $c --level $l --auto --seconds 60 --seed $l $F; done
    for g in $GAMES; do s ${g}_$l$sex --state $g --level $l --auto --seconds 120 --seed $l $F; done
  done
done
for i in 2 3 4 5 6 7 8; do s ort_$i --state ort --level $i $ALL --seconds 1; done
s karte_alles --state karte $ALL --seconds 1
s fest --state fest $ALL --auto --seconds 12
s heft --state heft $ALL --seconds 1
s rezept --state heft --scene rezept $ALL --seconds 1
for i in 1 2 3; do s ueben_$i --state ueben $ALL --auto --seconds 30 --seed $i; done
s verbtafel --state heft --scene verben $ALL --seconds 1
for i in 0 1 2 3; do for k in 1 2 3; do s verben_$i$k --state verben $ALL --set vq_src=$i --auto --seconds 30 --seed $k; done; done
