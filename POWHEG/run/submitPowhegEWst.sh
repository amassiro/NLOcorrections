#!/bin/bash
# submit one parallel stage (2 or 4) of a POWHEG-BOX-RES vbs-ssww-nloew run directory to condor (run on hercules)
#   stage 1 (and 3) done on gpu4hep01 with runPowhegEW.sh; the number of jobs can differ from stage 1:
#   POWHEG loads all the grid files of the previous stage (up to maxseeds)
#   submitPowhegEWst.sh <rundir> <stage 2|4> <njobs> <ncall2 (stage 2) or numevts (stage 4) per job> [max running jobs, default 160]
#   ./submitPowhegEWst.sh ew_wpwp 2 400 6250
P=/gwpool/users/amassiro/Claude/POWHEG
D=$1; S=$2; NJ=$3; NC=$4; MM=${5:-160}
cd $P/runs/$D || exit 1
if [ $S = 2 ]; then
  sed 's/parallelstage.*/parallelstage 2/ ; s/fakevirt.*/fakevirt 0/ ; s/^ncall2.*/ncall2 '$NC'/' powheg.input-save > powheg.input
else
  sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/ ; s/^numevts.*/numevts '$NC'/' powheg.input-save > powheg.input
fi
# keep the seeds of the previous stages, add new ones
n=$(wc -l < pwgseeds.dat)
[ $NJ -gt $n ] && seq $((n + 1)) $NJ | awk '{print 1000+$1*137}' >> pwgseeds.dat
mkdir -p condor
cat > condor/st$S.sub <<EOS
executable = $P/runs/runPowhegJob.sh
arguments  = $D $S \$(idx)
output     = condor/st$S-\$(idx).out
error      = condor/st$S-\$(idx).err
log        = condor/st$S.log
request_cpus   = 1
request_memory = 2000
max_materialize = $MM
periodic_remove = (JobStatus == 2) && (time() - EnteredCurrentStatus > 48 * 3600)
queue idx from seq 1 $NJ |
EOS
condor_submit condor/st$S.sub
