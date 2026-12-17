#!/bin/sh
# Rebuild and regenerate the RESULTS.md numbers with the final knobs and weights.
set -e
cd "$(dirname "$0")"
sh build.sh
K="wk_hp_base=1000,soup_credits=2,wk_opening=30,wk_idle_p1=26,wk_idle_p2=17,wk_hp_per=1500,group_extra=2,hook_cd=240"
BS_CFG="$K" ./out/bs report work/wick_final.pol work/mobs_s.pol 600 > work/final_report.txt
BS_CFG="$K" ./out/bs cheese work/wick_final.pol work/mobs_s.pol 300 > work/final_cheese.txt
./out/bs export work/wick_final.pol work/mobs_s.pol out/ai_weights.h
# to retrain the boss scorer from the default-knob policy:
#   cp work/wick_s.pol work/wick_final.pol && BS_CFG="$K" ./out/bs train-wick 80 work/wick_final.pol
