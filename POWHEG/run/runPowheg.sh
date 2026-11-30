#!/bin/bash
# run a POWHEG-BOX process in parallel stages on gpu4hep01 (as runpar.sh of vbs-ssww-nloew)
#   runPowheg.sh <ew|qcd> <rundir> <W+W+: wpwp | W-W-: wmwm> <bornonly 0|1> <njobs> <ncall1> <ncall2> <nubound> <numevts per job> [last stage, default 4]
#   stage 4 can also run on condor (runPowhegSt4.sh), with last stage = 3 here
#   nohup ./runPowheg.sh qcd qcd_wpwp wpwp 0 12 200000 100000 100000 20000 > qcd_wpwp.log 2>&1 &
P=/gwpool/users/amassiro/Claude/POWHEG
T=$1; D=$2; C=$3; BO=$4; NJ=$5; N1=$6; N2=$7; NU=$8; NE=$9; LAST=${10:-4}
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$LD_LIBRARY_PATH
if [ $T = ew ]; then PRG=$P/POWHEG-BOX-RES/vbs-ssww-nloew/pwhg_main; else PRG=$P/POWHEG-BOX-V2/vbf_wp_wp/pwhg_main; fi
if [ $C = wpwp ]; then ID=24; V1=-11; V2=-13; else ID=-24; V1=11; V2=13; fi
mkdir -p $P/runs/$D && cd $P/runs/$D || exit 1
sed -e "s/IDVECBOS/$ID/; s/VDEC1/$V1/; s/VDEC2/$V2/; s/BORNONLY/$BO/; s/NUMEVTS/$NE/; s/NCALL1/$N1/; s/NCALL2/$N2/; s/NUBOUND/$NU/" $P/runs/powheg.input-$T > powheg.input-save
seq 1 $NJ | awk '{print 1000+$1*137}' > pwgseeds.dat
runStage() {
  # TMAX (env, e.g. 3h): kill single jobs that hang (seen once in stage 3 of vbf_wp_wp), the stage goes on with the others
  for i in $(seq 1 $NJ); do echo $i | timeout ${TMAX:-0} $PRG > run-$1-$i.log 2>&1 & done
  wait
}
for ig in 1 2; do
  echo "stage 1 xg$ig " $(date)
  sed "s/xgriditeration.*/xgriditeration $ig/ ; s/parallelstage.*/parallelstage 1/" powheg.input-save > powheg.input
  runStage st1-xg$ig
done
echo "stage 2 " $(date)
sed 's/parallelstage.*/parallelstage 2/ ; s/fakevirt.*/fakevirt 0/' powheg.input-save > powheg.input
runStage st2
echo "stage 3 " $(date)
sed 's/parallelstage.*/parallelstage 3/' powheg.input-save > powheg.input
runStage st3
if [ $LAST -lt 4 ]; then echo "ALLDONE (stages 1-3) " $(date); exit 0; fi
echo "stage 4 " $(date)
sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/' powheg.input-save > powheg.input
runStage st4
echo "ALLDONE " $(date)
