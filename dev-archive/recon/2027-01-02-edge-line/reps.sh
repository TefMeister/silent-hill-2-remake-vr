#!/usr/bin/env bash
# reps.sh <label> <times> [edgeburst arguments] : edgeburst.py several times (a missed turn is tried again), the EDGE LINE at frames +0, +2, +8, +30 of each and their means. [ID SH2-082]
cd "$(dirname "$0")"; label=$1; n=$2; shift 2; got=0; tries=0; : > /tmp/reps.$$
while [ $got -lt $n ] && [ $tries -lt $((n * 3)) ]; do
  tries=$((tries + 1)); o=$(python edgeburst.py "$label" "$@" 2>&1)
  if echo "$o" | grep -q "frame + 0:"; then got=$((got + 1)); echo "$o" | grep -E "frame \+ ?(0|2|8|30):" | sed -E 's/.*frame \+ ?([0-9]+):.*EDGE LINE +([-+0-9.]+).*/\1 \2/' >> /tmp/reps.$$; fi
  sleep 2
done
awk -v L="$label" '{s[$1]+=$2; c[$1]++; v[$1]=v[$1] " " $2} END {printf "%-14s", L; for (k in s) o[k]=1; split("0 2 8 30", K, " "); for (i=1;i<=4;i++) if (c[K[i]]) printf " | +%s: mean %+.2f (%s )", K[i], s[K[i]]/c[K[i]], v[K[i]]; print ""}' /tmp/reps.$$; rm -f /tmp/reps.$$
