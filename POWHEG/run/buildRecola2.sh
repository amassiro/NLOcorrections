#!/bin/bash
# build Recola2 (recola2-collier-2.2.4, SM model) for the POWHEG-BOX-RES vbs-ssww-nloew process, on gpu4hep01
#   nohup ./buildRecola2.sh > buildRecola2.log 2>&1 &
P=/gwpool/users/amassiro/Claude/POWHEG
source /cvmfs/sft.cern.ch/lcg/views/LCG_105/x86_64-centos7-gcc12-opt/setup.sh
IFS=$' \t\n'
cd $P/deps/recola2-collier-2.2.4/build || exit 1
cmake .. -Dmodel=SM -DCMAKE_Fortran_COMPILER=gfortran -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ || { echo CMAKEFAILED; exit 2; }
make -j 8 || { echo BUILDFAILED; exit 3; }
echo BUILDOK
find $P/deps/recola2-collier-2.2.4 -name "librecola*" -o -name "recola.mod" | head
