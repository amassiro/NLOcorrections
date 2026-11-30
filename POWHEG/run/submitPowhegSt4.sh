#!/bin/bash
# submit stage 4 of a POWHEG run directory to condor (run on hercules)
#   submitPowhegSt4.sh <ew|qcd> <rundir> <njobs> <numevts per job> [max running jobs, default 60: condor slots shared with the MoCaNLO jobs]
P=/gwpool/users/amassiro/Claude/POWHEG
T=$1; D=$2; NJ=$3; NE=$4; MM=${5:-60}
cd $P/runs/$D || exit 1
sed 's/parallelstage.*/parallelstage 4/ ; s/fakevirt.*/fakevirt 0/ ; s/^numevts.*/numevts '$NE'/' powheg.input-save > powheg.input
# keep the seeds of the grid jobs, add new ones
n=$(wc -l < pwgseeds.dat)
[ $NJ -gt $n ] && seq $((n + 1)) $NJ | awk '{print 1000+$1*137}' >> pwgseeds.dat
mkdir -p condor
cat > condor/st4.sub <<EOS
executable = $P/runs/runPowhegSt4.sh
arguments  = $T $D \$(idx)
output     = condor/st4-\$(idx).out
error      = condor/st4-\$(idx).err
log        = condor/st4.log
request_cpus   = 1
request_memory = 2000
max_materialize = $MM
periodic_remove = (JobStatus == 2) && (time() - EnteredCurrentStatus > 48 * 3600)
queue idx from seq 1 $NJ |
EOS
condor_submit condor/st4.sub
