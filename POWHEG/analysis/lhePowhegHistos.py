#
# Distributions from POWHEG LHE files (no parton shower), same selection, recombination and binning as the MoCaNLO
#   ssww_nlo_13p6_R04 runs, to compare POWHEG (LO, NLO EW, NLO QCD) with MoCaNLO at the level of the hardest emission
#   recombination (anti-kt like, Delta R in rapidity, E scheme, only particles with |y| < 5):
#     parton-parton R = 0.4, parton-photon R = 0.4, lepton-photon R = 0.1
#   cuts: >= 2 jets with pT > 10 GeV, |y| < 5; m_jj > 100 GeV (two pT-leading jets); charged leptons |y| < 3;
#     Delta R(j,l) > 0.01, Delta R(l,l) > 0.01
#   output: <outdir>/<channel>/histogram_<name>.dat with columns  left right dsigma/dx[fb/unit] error
#   NB: POWHEG event weights (XWGTUP, pb) are normalised such that sigma = sum(w) / N
#   NB: POWHEG-BOX-RES with ubexcess_correct 1: the weight is multiplied by ub_btilde_corr / ub_remn_corr / ub_reg_corr
#       (rad_type 1 / 2 / 3), read from pwgcounters-st4-XXXX.dat next to pwgevents-XXXX.lhe (as lhef_analysis.f)
#
#   option -v (--veto): MadGraph-like veto (mmjj), event removed if ANY pair of jets has m_jj < 100 GeV
#     (as the pair_invariant_mass veto in the MoCaNLO ssww_nlo_13p6_R04_veto runs)
#   option -w (--vetow): W -> jj veto, event removed if ANY pair of jets has |m_jj - M_W| < 5 GeV
#     (as in the MoCaNLO ssww_nlo_13p6_R04_vetoW runs)
#
#   python3 lhePowhegHistos.py -i 'ew_wpwp/pwgevents-*.lhe' -o histos/ew_wpwp
#

import sys
import math
import os
import glob
import gzip
import argparse

parser = argparse.ArgumentParser()
parser.add_argument('-i', '--input',  required=True, help='LHE files (glob pattern, quoted)')
parser.add_argument('-o', '--outdir', required=True, help='output directory')
parser.add_argument('-d', '--defs',   default=os.path.dirname(os.path.abspath(__file__)), help='directory with histoDefs.py (default: same as this script)')
parser.add_argument('-n', '--nmax',   default=-1, type=int, help='max number of events (-1 = all)')
parser.add_argument('-v', '--veto',   action='store_true', help='veto the event if any pair of jets has m_jj < 100 GeV')
parser.add_argument('-w', '--vetow',  action='store_true', help='veto the event if any pair of jets has 75.4 < m_jj < 85.4 GeV')
args = parser.parse_args()

sys.path.insert(0, args.defs)
from histoDefs import histos

#
# kinematics, p = [px, py, pz, E]
#
def pt(p) :
  return math.hypot(p[0], p[1])

def rapidity(p) :
  if p[3] - abs(p[2]) <= 0 :
    return 99. if p[2] > 0 else -99.
  return 0.5 * math.log((p[3] + p[2]) / (p[3] - p[2]))

def eta(p) :
  pabs = math.sqrt(p[0]**2 + p[1]**2 + p[2]**2)
  if pabs - abs(p[2]) <= 0 :
    return 99. if p[2] > 0 else -99.
  return 0.5 * math.log((pabs + p[2]) / (pabs - p[2]))

def phi(p) :
  return math.atan2(p[1], p[0])

def addP(plist) :
  return [ sum([p[i] for p in plist]) for i in range(4) ]

def mass(p) :
  m2 = p[3]**2 - p[0]**2 - p[1]**2 - p[2]**2
  return math.sqrt(max(m2, 0.))

def deltaR(p1, p2) :
  dphi = abs(phi(p1) - phi(p2))
  if dphi > math.pi :
    dphi = 2 * math.pi - dphi
  return math.hypot(rapidity(p1) - rapidity(p2), dphi)

def observable(htype, plist) :
  if htype == 'transverse_momentum' :
    return pt(addP(plist))
  if htype == 'rapidity' :
    return rapidity(addP(plist))
  if htype == 'pseudorapidity' :
    return eta(addP(plist))
  if htype == 'invariant_mass' :
    return mass(addP(plist))
  if htype == 'rapidity_separation' :
    return rapidity(plist[0]) - rapidity(plist[1])
  if htype == 'pseudorapidity_separation' :
    return eta(plist[0]) - eta(plist[1])
  if htype == 'azimuthal_angle_separation' :
    dphi = abs(phi(plist[0]) - phi(plist[1]))
    return 2 * math.pi - dphi if dphi > math.pi else dphi
  if htype == 'z3rap' :
    # MoCaNLO definition: (2 y_i - y_j - y_k) / (2 (y_j - y_k))
    yi, yj, yk = [rapidity(p) for p in plist]
    return (2 * yi - yj - yk) / (2 * (yj - yk))
  print ("unknown type ", htype)
  sys.exit(1)

#
# recombination: anti-kt with pair-dependent radius, objects = [type, p] with type 'q' (parton), 'a' (photon), 'l<pid>' (lepton)
#
def pairR(t1, t2) :
  if t1 == 'q' and t2 == 'q' : return 0.4
  if 'a' in (t1, t2) and 'q' in (t1, t2) : return 0.4
  if 'a' in (t1, t2) and (t1[0] == 'l' or t2[0] == 'l') : return 0.1
  return 0.

def recombine(objs) :
  objs = [o for o in objs]
  while True :
    best = None
    for i in range(len(objs)) :
      for j in range(i + 1, len(objs)) :
        R = pairR(objs[i][0], objs[j][0])
        if R <= 0 : continue
        if abs(rapidity(objs[i][1])) > 5 or abs(rapidity(objs[j][1])) > 5 : continue
        dr = deltaR(objs[i][1], objs[j][1])
        if dr >= R : continue
        dij = min(pt(objs[i][1])**-2, pt(objs[j][1])**-2) * (dr / R)**2
        if best == None or dij < best[0] :
          best = (dij, i, j)
    if best == None :
      return objs
    dij, i, j = best
    ti, tj = objs[i][0], objs[j][0]
    # resulting type: parton wins over photon, lepton wins over photon
    t = ti if ti != 'a' else tj
    newobj = [t, addP([objs[i][1], objs[j][1]])]
    objs = [o for k, o in enumerate(objs) if k not in (i, j)] + [newobj]

#
# upper bound violation correction factors of one events file, {rad_type : factor}, 1 if not found
#
def getUbCorr(fname) :
  corr = {1 : 1., 2 : 1., 3 : 1.}
  base = os.path.basename(fname)
  tag = base.replace('pwgevents-', '').replace('.lhe', '').replace('.gz', '')
  cname = os.path.dirname(os.path.abspath(fname)) + '/pwgcounters-st4-' + tag + '.dat'
  if not os.path.exists(cname) :
    return corr
  keys = {'ub_btilde_corr' : 1, 'ub_remn_corr' : 2, 'ub_reg_corr' : 3}
  for line in open(cname) :
    for k in keys :
      if k in line :
        corr[keys[k]] = float(line.replace('=', ' ').split()[-1])
  return corr

#
# LHE reader (plain or gzipped), yields (weight, rad_type, [(pid, status, p)])
#
def readLHE(fname) :
  op = gzip.open if fname.endswith('.gz') else open
  inEvent = False
  lines = []
  with op(fname, 'rt') as f :
    for line in f :
      if line.startswith('<event') :
        inEvent = True
        lines = []
        continue
      if line.startswith('</event') :
        inEvent = False
        head = lines[0].split()
        nup = int(head[0])
        w = float(head[2])
        radType = 0
        for l in lines[1 + nup :] :
          if 'rad_type' in l :
            radType = int(l.replace('#', ' ').split()[0])
        parts = []
        for l in lines[1 : 1 + nup] :
          v = l.split()
          parts.append((int(v[0]), int(v[1]), [float(v[6]), float(v[7]), float(v[8]), float(v[9])]))
        yield w, radType, parts
        continue
      if inEvent :
        if line.strip() and not line.startswith('<') and (len(lines) == 0 or not line.startswith('#') or 'rad_type' in line) :
          lines.append(line)

#
# loop on events
#
channels = { 'wpwp' : [-11, -13], 'wmwm' : [11, 13] }
nbins = {}
for h in histos :
  nbins[h[0]] = int(round((h[4] - h[3]) / h[5]))
sumw  = { c : { h[0] : [0.] * nbins[h[0]] for h in histos } for c in channels }
sumw2 = { c : { h[0] : [0.] * nbins[h[0]] for h in histos } for c in channels }
sumwFlow = { c : { h[0] : {'underflow' : [0., 0.], 'overflow' : [0., 0.]} for h in histos } for c in channels }
sumwSel = { c : [0., 0.] for c in channels }
sumwAll = 0.
nAll = 0

files = sorted(glob.glob(args.input))
print ("files = ", len(files))
for fname in files :
  ubCorr = getUbCorr(fname)
  print (fname, " ub corrections = ", ubCorr)
  for w, radType, parts in readLHE(fname) :
    w *= ubCorr.get(radType, 1.)
    if args.nmax > 0 and nAll >= args.nmax :
      break
    sumwAll += w
    nAll += 1
    objs = []
    nus = []
    for pid, status, p in parts :
      if status != 1 :
        continue
      if abs(pid) in [11, 13, 15] :
        objs.append(['l%d' % pid, p])
      elif abs(pid) in [12, 14, 16] :
        nus.append(p)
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
    #
    # cuts
    #
    jets = [p for t, p in objs if t == 'q' and pt(p) > 10. and abs(rapidity(p)) < 5.]
    if len(jets) < 2 :
      continue
    jets.sort(key=pt, reverse=True)
    if mass(addP(jets[0:2])) < 100. :
      continue
    if args.veto and min([mass(addP([jets[i], jets[j]])) for i in range(len(jets)) for j in range(i + 1, len(jets))]) < 100. :
      continue
    if args.vetow and any([abs(mass(addP([jets[i], jets[j]])) - 80.4) < 5. for i in range(len(jets)) for j in range(i + 1, len(jets))]) :
      continue
    le = leptons[channels[channel][0]]
    lm = leptons[channels[channel][1]]
    if abs(rapidity(le)) > 3. or abs(rapidity(lm)) > 3. :
      continue
    if deltaR(le, lm) < 0.01 :
      continue
    if min([deltaR(j, l) for j in jets for l in (le, lm)]) < 0.01 :
      continue
    sumwSel[channel][0] += w
    sumwSel[channel][1] += w * w
    obj = { 'e' : le, 'mu' : lm, 'j1' : jets[0], 'j2' : jets[1], 'nu' : addP(nus) }
    for name, htype, hobjs, xmin, xmax, width, isabs in histos :
      x = observable(htype, [obj[o] for o in hobjs])
      if isabs :
        x = abs(x)
      # under/overflow kept as integrated sigma
      if x < xmin :
        ibin = -1
      else :
        ibin = min(int((x - xmin) / width), nbins[name])
      if ibin < 0 or ibin >= nbins[name] :
        fl = 'underflow' if ibin < 0 else 'overflow'
        sumwFlow[channel][name][fl][0] += w
        sumwFlow[channel][name][fl][1] += w * w
        continue
      sumw[channel][name][ibin] += w
      sumw2[channel][name][ibin] += w * w

print ("events read = ", nAll, "  sigma(all) = %.6f fb" % (sumwAll / max(nAll, 1) * 1000.))

#
# normalise: dsigma/dx in fb / unit, sigma = sum(w) / N
#
norm = 1000. / max(nAll, 1)
for c in channels :
  if sumwSel[c][0] == 0 :
    continue
  print ("sigma(", c, ", fiducial) = %.5f +- %.5f fb" % (sumwSel[c][0] * norm, math.sqrt(sumwSel[c][1]) * norm))
  os.makedirs(args.outdir + '/' + c, exist_ok=True)
  for name, htype, hobjs, xmin, xmax, width, isabs in histos :
    out = open(args.outdir + '/' + c + '/histogram_' + name + '.dat', 'w')
    out.write('# ' + name + '  ' + htype + '  POWHEG LHE  N = %d\n' % nAll)
    for fl in ['underflow', 'overflow'] :
      out.write('# %s %.10e %.10e\n' % (fl, sumwFlow[c][name][fl][0] * norm, math.sqrt(sumwFlow[c][name][fl][1]) * norm))
    out.write('# left right value[fb/unit] error\n')
    for ibin in range(nbins[name]) :
      left = xmin + ibin * width
      val = sumw[c][name][ibin] * norm / width
      err = math.sqrt(sumw2[c][name][ibin]) * norm / width
      out.write('%12.6f %12.6f %.10e %.10e\n' % (left, left + width, val, err))
    out.close()
print ("written ", args.outdir)
