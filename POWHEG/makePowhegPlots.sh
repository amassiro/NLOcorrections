#!/bin/bash
# POWHEG vs MoCaNLO plots (LO and NLO QCD, W+W+ and W-W-) and POWHEG m_jj at low mass (W/Z -> jj search)
#   inputs: text histograms of the POWHEG LHE files (analysis/lhePowhegHistos.py, analysis/lheMjjPeak.py) and of MoCaNLO
#   ./makePowhegPlots.sh [output dir, default ./plots_powheg]
#   NB: data paths below (local), ROOT >= 6 in the PATH
G=$(cd $(dirname $0)/.. && pwd)
M=${MOCANLO_HISTOS:-/home/amassiro/Claude/mocanlo/runs/ssww_nlo_13p6_R04/histos/sf1}
P=${POWHEG_HISTOS:-/home/amassiro/Claude/powheg/data/histos_lhe}
K=${POWHEG_PEAK:-/home/amassiro/Claude/powheg/data/histos_peak}
# LO sample: lo0 = pure LO (LOevents 1); lo = bornonly 1 (LO + POWHEG first emission, NOT a fixed-order LO)
LOS=${POWHEG_LO:-lo0}
O=${1:-plots_powheg}
mkdir -p $O && cd $O || exit 1

for c in wpwp wmwm; do
  root -l -b -q "$G/macros/txt2root.cxx(\"MoCaNLO:$M/LO/${c}_ew:MoCaNLO LO,POWHEG:$P/${LOS}_$c/$c:POWHEG LO\", \"histos_PWGLO_$c.root\")" | tail -1
  root -l -b -q "$G/macros/txt2root.cxx(\"MoCaNLO:$M/NLOQCD/$c:MoCaNLO NLO QCD,POWHEG:$P/qcd_$c/$c:POWHEG NLO QCD (LHE)\", \"histos_PWGQCD_$c.root\")" | tail -1
  for n in m_jj pt_e; do
    root -l -b -q histos_PWGLO_$c.root  "$G/macros/draw.cxx(\"$n\", \"PWGLO_$c\", -1, 0.8, 1.2, 1, 2)"  > /dev/null 2>&1
    root -l -b -q histos_PWGQCD_$c.root "$G/macros/draw.cxx(\"$n\", \"PWGQCD_$c\", -1, 0.6, 1.4, 1, 2)" > /dev/null 2>&1
  done
  root -l -b -q "$G/macros/pwgRatio.C(\"histos_PWGLO_$c.root\", \"histos_PWGQCD_$c.root\", \"m_jj\", 2)" | grep -v Processing > pwgRatio_m_jj_$c.txt
  # low-mass m_jj (pT-leading pair, min Delta R pair, ...), POWHEG LO and NLO QCD
  if [ -d $K/qcd_$c ]; then
    for n in mjj_lead mjj_mindr mjj_mindr_fid mjj_lead_3j mjj_mindr_3j; do
      root -l -b -q "$G/macros/drawPeak.cxx(\"$K\", \"$c\", \"$n\", \"PEAK_$c\", \"$LOS\")" > /dev/null 2>&1
    done
  fi
done
ls -d $PWD/*
