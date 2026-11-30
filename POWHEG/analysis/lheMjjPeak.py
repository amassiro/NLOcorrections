#
# search for hadronic W/Z peaks (W -> jj, Z -> jj) in POWHEG LHE files (no parton shower):
#   same objects, recombination and cuts as lhePowhegHistos.py, but m_jj > 100 GeV (pT-leading pair) NOT applied,
#   fine binning at low mass
#   histograms (dsigma/dm in fb/GeV):
#     mjj_lead        m of the two pT-leading jets
#     mjj_mindr       m of the jet pair with minimum Delta R (all jets with pT > 10 GeV, |y| < 5)
#     mjj_mindr_fid   as mjj_mindr, with m_jj(pT-leading) > 100 GeV (fiducial selection)
#     mjj_lead_3j, mjj_mindr_3j   as above, only events with >= 3 jets
#   output: <outdir>/<channel>/histogram_<name>.dat with columns  left right dsigma/dx[fb/unit] error
#
#   python3 lheMjjPeak.py -i 'qcd_wpwp/pwgevents-*.lhe' -o histos_peak/qcd_wpwp
#

import sys
import math
import os
import glob
import argparse

parser = argparse.ArgumentParser()
parser.add_argument('-i', '--input',  required=True, help='LHE files (glob pattern, quoted)')
parser.add_argument('-o', '--outdir', required=True, help='output directory')
parser.add_argument('-n', '--nmax',   default=-1, type=int, help='max number of events (-1 = all)')
parser.add_argument('-w', '--width',  default=4., type=float, help='bin width [GeV]')
parser.add_argument('-x', '--xmax',   default=400., type=float, help='histogram upper edge [GeV]')
args = parser.parse_args()

# reuse kinematics, recombination and LHE reader of lhePowhegHistos.py (only the definitions, not the event loop)
src = open(os.path.dirname(os.path.abspath(__file__)) + '/lhePowhegHistos.py').read()
src = src[src.index('def pt(p)') : src.index('#\n# loop on events')]
exec(src)

names = ['mjj_lead', 'mjj_mindr', 'mjj_mindr_fid', 'mjj_lead_3j', 'mjj_mindr_3j']
channels = { 'wpwp' : [-11, -13], 'wmwm' : [11, 13] }
nb = int(round(args.xmax / args.width))
sumw  = { c : { n : [0.] * (nb + 1) for n in names } for c in channels }
sumw2 = { c : { n : [0.] * (nb + 1) for n in names } for c in channels }
nAll = 0

def fill(c, n, x, w) :
  ib = min(int(x / args.width), nb)
  sumw[c][n][ib] += w
  sumw2[c][n][ib] += w * w

files = sorted(glob.glob(args.input))
print ("files = ", len(files))
for fname in files :
  ubCorr = getUbCorr(fname)
  for w, radType, parts in readLHE(fname) :
    w *= ubCorr.get(radType, 1.)
    if args.nmax > 0 and nAll >= args.nmax :
      break
    nAll += 1
    objs = []
    for pid, status, p in parts :
      if status != 1 :
        continue
      if abs(pid) in [11, 13, 15] :
        objs.append(['l%d' % pid, p])
      elif pid == 22 :
        objs.append(['a', p])
      elif abs(pid) <= 5 or pid == 21 :
        objs.append(['q', p])
    objs = recombine(objs)
    leptons = {}
    for t, p in objs :
      if t[0] == 'l' :
        leptons[int(t[1:])] = p
    channel = None
    for c in channels :
      if sorted(leptons.keys()) == sorted(channels[c]) :
        channel = c
    if channel == None :
      continue
    jets = [p for t, p in objs if t == 'q' and pt(p) > 10. and abs(rapidity(p)) < 5.]
    if len(jets) < 2 :
      continue
    jets.sort(key=pt, reverse=True)
    le = leptons[channels[channel][0]]
    lm = leptons[channels[channel][1]]
    if abs(rapidity(le)) > 3. or abs(rapidity(lm)) > 3. :
      continue
    if deltaR(le, lm) < 0.01 :
      continue
    if min([deltaR(j, l) for j in jets for l in (le, lm)]) < 0.01 :
      continue
    mlead = mass(addP(jets[0:2]))
    pairs = [(deltaR(jets[i], jets[j]), i, j) for i in range(len(jets)) for j in range(i + 1, len(jets))]
    dr, i, j = min(pairs)
    mmin = mass(addP([jets[i], jets[j]]))
    fill(channel, 'mjj_lead', mlead, w)
    fill(channel, 'mjj_mindr', mmin, w)
    if mlead > 100. :
      fill(channel, 'mjj_mindr_fid', mmin, w)
    if len(jets) >= 3 :
      fill(channel, 'mjj_lead_3j', mlead, w)
      fill(channel, 'mjj_mindr_3j', mmin, w)

print ("events read = ", nAll)
norm = 1000. / max(nAll, 1)
for c in channels :
  if sum(sumw[c]['mjj_lead']) == 0 :
    continue
  os.makedirs(args.outdir + '/' + c, exist_ok=True)
  for n in names :
    out = open(args.outdir + '/' + c + '/histogram_' + n + '.dat', 'w')
    out.write('# ' + n + '  invariant_mass  POWHEG LHE  N = %d\n' % nAll)
    out.write('# underflow 0 0\n')
    out.write('# overflow %.10e %.10e\n' % (sumw[c][n][nb] * norm, math.sqrt(sumw2[c][n][nb]) * norm))
    out.write('# left right value[fb/unit] error\n')
    for ib in range(nb) :
      left = ib * args.width
      out.write('%12.6f %12.6f %.10e %.10e\n' % (left, left + args.width, sumw[c][n][ib] * norm / args.width, math.sqrt(sumw2[c][n][ib]) * norm / args.width))
    out.close()
  print ("sigma(", c, ", >= 2 jets, no m_jj cut) = %.5f fb" % (sum(sumw[c]['mjj_lead']) * norm))
print ("written ", args.outdir)
