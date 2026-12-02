#!/bin/bash
# one job of a parallel stage of POWHEG-BOX-RES vbs-ssww-nloew on condor (powheg.input prepared by submitPowhegEWst.sh)
#   runPowhegJob.sh <rundir> <stage> <job index>
P=/gwpool/users/amassiro/Claude/POWHEG
D=$1; S=$2; I=$3
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$LD_LIBRARY_PATH
cd $P/runs/$D || exit 1
echo $I | $P/POWHEG-BOX-RES/vbs-ssww-nloew/pwhg_main > run-st$S-$I.log 2>&1
echo "done $D st$S $I exit $?"
