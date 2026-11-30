#!/bin/bash
# stage 4 (event generation) of one POWHEG job on condor, grids of stages 1-3 already in the run directory (runPowheg.sh with last stage 3)
#   runPowhegSt4.sh <ew|qcd> <rundir> <job index>
#   powheg.input with parallelstage 4 and pwgseeds.dat with enough seeds are prepared by submitPowhegSt4.sh
P=/gwpool/users/amassiro/Claude/POWHEG
T=$1; D=$2; I=$3
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$LD_LIBRARY_PATH
if [ $T = ew ]; then PRG=$P/POWHEG-BOX-RES/vbs-ssww-nloew/pwhg_main; else PRG=$P/POWHEG-BOX-V2/vbf_wp_wp/pwhg_main; fi
cd $P/runs/$D || exit 1
echo $I | $PRG > run-st4-$I.log 2>&1
echo "done $D $I exit $?"
