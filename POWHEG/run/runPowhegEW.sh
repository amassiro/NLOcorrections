#!/bin/bash
# run POWHEG-BOX-RES vbs-ssww-nloew in parallel stages on gpu4hep01 (as runpar.sh of the package)
#   runPowhegEW.sh <rundir> <idvecbos 24|-24> <bornonly 0|1> <njobs> <ncall1> <ncall2> <nubound> <numevts per job>
#   nohup ./runPowhegEW.sh ew_wpwp 24 0 12 200000 100000 100000 20000 > ew_wpwp.log 2>&1 &
P=/gwpool/users/amassiro/Claude/POWHEG
D=$1; ID=$2; BO=$3; NJ=$4; N1=$5; N2=$6; NU=$7; NE=$8
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$LD_LIBRARY_PATH
PRG=$P/POWHEG-BOX-RES/vbs-ssww-nloew/pwhg_main
mkdir -p $P/runs/$D && cd $P/runs/$D || exit 1
sed -e "s/IDVECBOS/$ID/; s/BORNONLY/$BO/; s/NUMEVTS/$NE/; s/NCALL1/$N1/; s/NCALL2/$N2/; s/NUBOUND/$NU/" $P/runs/powheg.input-ew > powheg.input-save
seq 1 $NJ | awk '{print 1000+$1*137}' > pwgseeds.dat
runStage() {
  for i in $(seq 1 $NJ); do echo $i | $PRG > run-$1-$i.log 2>&1 & done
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
echo "stage 4 " $(date)
sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/' powheg.input-save > powheg.input
runStage st4
echo "ALLDONE " $(date)
