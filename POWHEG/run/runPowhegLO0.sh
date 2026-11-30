#!/bin/bash
# stage 4 with LOevents 1 (pure LO events, no POWHEG radiation) on gpu4hep01, grids of stages 1-3 copied from the lo_<channel> run
#   runPowhegLO0.sh <rundir> <first job> <last job> <numevts per job> <parallel jobs>
#   nohup ./runPowhegLO0.sh lo0_wpwp 1 200 5000 4 > lo0_wpwp.log 2>&1 &
P=/gwpool/users/amassiro/Claude/POWHEG
D=$1; J1=$2; J2=$3; NE=$4; NP=$5
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
PRG=$P/POWHEG-BOX-V2/vbf_wp_wp/pwhg_main
cd $P/runs/$D || exit 1
sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/ ; s/^numevts.*/numevts '$NE'/' powheg.input-save > powheg.input
export PRG
seq $J1 $J2 | xargs -P $NP -I{} sh -c 'echo {} | $PRG > run-st4-{}.log 2>&1; true'
echo "ALLDONE " $(date)
