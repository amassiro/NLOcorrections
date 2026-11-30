#!/bin/bash
# build POWHEG-BOX-RES vbs-ssww-nloew (NLO EW, Recola2) and POWHEG-BOX-V2 vbf_wp_wp (NLO QCD, VBS approximation), on gpu4hep01
#   nohup ./buildPowheg.sh > buildPowheg.log 2>&1 &
P=/gwpool/users/amassiro/Claude/POWHEG
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
export LD_LIBRARY_PATH=$P/deps/recola2-collier-2.2.4/recola2-2.2.4:$P/deps/recola2-collier-2.2.4/COLLIER-1.2.5:$LD_LIBRARY_PATH
cd $P/POWHEG-BOX-RES/vbs-ssww-nloew && make -j 8 pwhg_main > make.log 2>&1 && echo EWBUILDOK || { echo EWBUILDFAILED; tail -20 make.log; }
cd $P/POWHEG-BOX-V2/vbf_wp_wp && make -j 8 pwhg_main > make.log 2>&1 && echo QCDBUILDOK || { echo QCDBUILDFAILED; tail -20 make.log; }
