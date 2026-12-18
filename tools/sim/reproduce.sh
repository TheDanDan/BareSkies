#!/bin/sh
# Rebuild and regenerate the v3 RESULTS.md numbers. The final knobs are the defaults in src/mob_tune.h.
set -e
cd "$(dirname "$0")"
sh build.sh
./out/bs report work/wick3_final.pol work/mobs_s.pol 2000 > work/v3_report.txt
./out/bs cheese work/wick3_final.pol work/mobs_s.pol 600 > work/v3_cheese.txt
./out/bs eval-wick work/wick3_final.pol 3000
./out/bs export work/wick3_final.pol work/mobs_s.pol out/ai_weights.h
# to retrain the Wick scorer (resumes from the .pol and its .hof hall of fame):
#   cp work/wick3_final.pol work/wick3_new.pol; cp work/wick3_final.pol.hof work/wick3_new.pol.hof; ./out/bs train-wick 40 work/wick3_new.pol resume
