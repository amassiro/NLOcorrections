#!/bin/bash
# run POWHEG-BOX-RES vbs-ssww-nloew in parallel stages on gpu4hep01 (as runpar.sh of the package)
#   runPowhegEW.sh <rundir> <idvecbos 24|-24> <bornonly 0|1> <njobs> <ncall1> <ncall2> <nubound> <numevts per job> [max parallel jobs] [stages]
#   nohup ./runPowhegEW.sh ew_wpwp 24 0 25 300000 100000 100000 400 6 "1" > ew_wpwp_st1.log 2>&1 &
#   NB: stage 2 (virtual EW, ~6 s per call) is very slow: better on condor (submitPowhegEWst.sh)
P=/gwpool/users/amassiro/Claude/POWHEG
D=$1; ID=$2; BO=$3; NJ=$4; N1=$5; N2=$6; NU=$7; NE=$8; NP=${9:-$4}; ST=${10:-"1 2 3 4"}
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$LD_LIBRARY_PATH
PRG=$P/POWHEG-BOX-RES/vbs-ssww-nloew/pwhg_main
export PRG
mkdir -p $P/runs/$D && cd $P/runs/$D || exit 1
if [ ! -f powheg.input-save ]; then
  sed -e "s/IDVECBOS/$ID/; s/BORNONLY/$BO/; s/NUMEVTS/$NE/; s/NCALL1/$N1/; s/NCALL2/$N2/; s/NUBOUND/$NU/" $P/runs/powheg.input-ew > powheg.input-save
fi
[ -f pwgseeds.dat ] || seq 1 $NJ | awk '{print 1000+$1*137}' > pwgseeds.dat
runStage() {
  seq 1 $NJ | xargs -P $NP -I{} sh -c "echo {} | \$PRG > run-$1-{}.log 2>&1; true"
}
for s in $ST; do
  case $s in
    1) for ig in 1 2; do
         echo "stage 1 xg$ig " $(date)
         sed "s/xgriditeration.*/xgriditeration $ig/ ; s/parallelstage.*/parallelstage 1/" powheg.input-save > powheg.input
         runStage st1-xg$ig
       done ;;
    2) echo "stage 2 " $(date)
       sed 's/parallelstage.*/parallelstage 2/ ; s/fakevirt.*/fakevirt 0/' powheg.input-save > powheg.input
       runStage st2 ;;
    3) echo "stage 3 " $(date)
       sed 's/parallelstage.*/parallelstage 3/' powheg.input-save > powheg.input
       runStage st3 ;;
    4) echo "stage 4 " $(date)
       sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/' powheg.input-save > powheg.input
       runStage st4 ;;
  esac
done
echo "ALLDONE " $(date)
