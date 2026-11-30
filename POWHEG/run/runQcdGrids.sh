#!/bin/bash
# grids (stages 1-3) of the four vbf_wp_wp samples on gpu4hep01, one after the other: NLO QCD and LO (VBS approximation), W+W+ and W-W-
#   nohup ./runQcdGrids.sh > runQcdGrids.log 2>&1 &
cd /gwpool/users/amassiro/Claude/POWHEG/runs
export TMAX=3h
for s in "qcd_wpwp wpwp 0" "lo_wpwp wpwp 1" "qcd_wmwm wmwm 0" "lo_wmwm wmwm 1"; do
  set -- $s
  echo "start $1 " $(date)
  ./runPowheg.sh qcd $1 $2 $3 8 150000 150000 100000 5000 3 > $1.log 2>&1
  echo "end $1 " $(date)
done
