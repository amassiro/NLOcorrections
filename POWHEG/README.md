POWHEG
====

POWHEG samples of same-sign WW scattering (W+W+ and W-W-, e mu channel), compared with the MoCaNLO
fixed-order results (see [../MOCANLO/README.md](../MOCANLO/README.md)), same setup as the MoCaNLO R = 0.4 runs.

Programs (svn trunk, revision 4135):

    POWHEG-BOX-V2   vbf_wp_wp        LO and NLO QCD, vector-boson-scattering (VBS) approximation:
                                     only t/u-channel VBS diagrams (VBFNLO matrix elements), no s-channel, no interference
    POWHEG-BOX-RES  vbs-ssww-nloew   NLO EW (Recola2 matrix elements, recola2-collier-2.2.4)

    svn checkout svn://powhegbox.mib.infn.it/trunk/POWHEG-BOX-V2
    svn checkout svn://powhegbox.mib.infn.it/trunk/User-Processes-V2/vbf_wp_wp
    svn checkout svn://powhegbox.mib.infn.it/trunk/POWHEG-BOX-RES
    svn checkout svn://powhegbox.mib.infn.it/trunk/User-Processes-RES/vbs-ssww-nloew

Local changes (patches/):

    vbf_wp_wp_init_couplings.diff    masses and widths as in MoCaNLO (MH = 125 GeV, GammaZ, MW, GammaW)
    vbs-ssww-nloew_Makefile.diff     paths of Recola2, LHAPDF, fastjet


Setup
====

    sqrt(s) = 13.6 TeV, PDF NNPDF3.1 NNLO (LHAPDF 325300), fixed scale muR = muF = MW
    off-shell W bosons, W -> e nu, W -> mu nu
    MZ = 91.188 GeV, GammaZ = 2.441404 GeV, MW = 80.419002 GeV, GammaW = 2.0476 GeV, MH = 125 GeV, Gmu = 1.16639e-5 GeV^-2
    no generation cuts on the jets in vbf_wp_wp (only sqrt(s_hat) > 2 MW)

Inputs: run/powheg.input-qcd (vbf_wp_wp), run/powheg.input-ew (vbs-ssww-nloew), placeholders filled by the run scripts.

NB: "bornonly 1" is NOT a fixed-order LO: the weight is the Born one, but POWHEG still generates the hardest
emission (Sudakov from R/B), so the events have one extra parton. A fixed-order LO needs also "LOevents 1".


Samples
====

Where (LHE files):

    /gwpool/users/amassiro/Claude/POWHEG/runs/<sample>/pwgevents-*.lhe

    sample       program          order                              events          fiducial sigma (LHE)
    lo_wpwp      vbf_wp_wp        bornonly 1: LO + 1st emission      200 x 5000      5.132 +- 0.005 fb
    lo_wmwm      vbf_wp_wp        bornonly 1: LO + 1st emission      200 x 5000      1.910 +- 0.002 fb
    lo0_wpwp     vbf_wp_wp        pure LO (bornonly 1, LOevents 1)   200 x 5000      5.211 +- 0.006 fb
    lo0_wmwm     vbf_wp_wp        pure LO (bornonly 1, LOevents 1)   200 x 5000      1.944 +- 0.002 fb
    qcd_wpwp     vbf_wp_wp        NLO QCD (hardest emission)         200 x 5000      4.989 +- 0.007 fb
    qcd_wmwm     vbf_wp_wp        NLO QCD (hardest emission)         200 x 5000      1.812 +- 0.003 fb
    test_ew_wpwp vbs-ssww-nloew   NLO EW, test (low statistics)      4 x 200         -

MoCaNLO (R = 0.4, off-shell, unpolarised): LO 5.182 / 1.938 fb, NLO QCD 6.077 / 2.571 fb (W+W+ / W-W-).

Scripts in run/, to be copied to /gwpool/users/amassiro/Claude/POWHEG/runs (the run directories are created there).

Grids (stages 1-3, 8 parallel jobs, ncall1 = ncall2 = 150000, nubound = 100000) on gpu4hep01, events (stage 4) on condor:

    cd /gwpool/users/amassiro/Claude/POWHEG/runs
    nohup ./runQcdGrids.sh > runQcdGrids.log 2>&1 &
    ./submitPowhegSt4.sh qcd qcd_wpwp 200 5000

Pure LO: grids copied from lo_<channel>, "LOevents 1" added, stage 4 only:

    nohup ./runPowhegLO0.sh lo0_wpwp 1 200 5000 4 > lo0_wpwp.log 2>&1 &

NLO EW:

    nohup ./runPowhegEW.sh ew_wpwp 24 0 25 300000 100000 100000 400 6 1 > ew_wpwp_st1.log 2>&1 &     (stage 1 only, 6 parallel jobs)

Stage 2 on condor (from hercules, 400 jobs x 6250 calls x itmx2 = 2, same total as 25 x 100000; any number of jobs:
POWHEG loads all the grids of the previous stage), then stage 3 on gpu4hep01:

    ./submitPowhegEWst.sh ew_wpwp 2 400 6250
    nohup ./runPowhegEW.sh ew_wpwp 24 0 25 300000 100000 100000 400 6 3 > ew_wpwp_st3.log 2>&1 &

NB: the test with low-statistics grids (test_ew_wpwp: 4 jobs, ncall1 = 20000, ncall2 = nubound = 10000) gives
sigma known at 75% and less than 1 event per hour per job in stage 4: grids with full statistics needed.
Stage 2 (virtual EW) takes ~6 s per call per core: to be run on condor.

NB: single jobs can hang in stage 3 (seen in vbf_wp_wp and vbs-ssww-nloew, ~100% CPU, log not updated):
kill them, the stage goes on with the other jobs (TMAX in runPowheg.sh does it automatically).

Build (gpu4hep01, LCG_105):

    ./buildRecola2.sh
    ./buildPowheg.sh


Analysis
====

LHE level (no parton shower), same selection, recombination and binning as MoCaNLO (analysis/histoDefs.py):

    recombination: anti-kt, Delta R in rapidity, E scheme, |y| < 5; R(parton,parton) = R(parton,photon) = 0.4, R(lepton,photon) = 0.1
    jets: pT > 10 GeV, |y| < 5, >= 2 jets; m_jj > 100 GeV (m_jj = invariant mass of the two pT-leading jets)
    charged leptons: |y| < 3; Delta R(j,l), Delta R(l,l) > 0.01

Run:

    python3 analysis/lhePowhegHistos.py -i 'qcd_wpwp/pwgevents-*.lhe' -o histos/qcd_wpwp
    python3 analysis/lheMjjPeak.py      -i 'qcd_wpwp/pwgevents-*.lhe' -o histos_peak/qcd_wpwp
    python3 analysis/lhePowhegHistos.py -v -i 'qcd_wpwp/pwgevents-*.lhe' -o histos/qcd_wpwp_veto     (MadGraph-like veto: any jet pair with m_jj < 100 GeV)
    python3 analysis/lhePowhegHistos.py -w -i 'qcd_wpwp/pwgevents-*.lhe' -o histos/qcd_wpwp_vetow    (W -> jj veto: any jet pair with |m_jj - M_W| < 5 GeV)

    lhePowhegHistos.py   all the MoCaNLO distributions, text files <outdir>/<channel>/histogram_<name>.dat (dsigma/dx in fb/unit)
    lheMjjPeak.py        m_jj without the m_jj > 100 GeV cut, 4 GeV bins: pT-leading pair, min Delta R pair, >= 3 jets
                         (search for W -> jj / Z -> jj peaks)


Plots
====

ROOT macros in ../macros:

    txt2root.cxx      text histograms (MoCaNLO, LHE analysis) -> TH1D in one ROOT file, one sample per directory
    draw.cxx          overlay of the samples, ratio to the first one
    pwgRatio.C        POWHEG / MoCaNLO and NLO / LO per bin (printed)
    drawPeak.cxx      POWHEG m_jj at low mass, LO and NLO QCD, lines at MW and MZ
    drawKRatio.cxx    K = NLO / LO per polarisation state and compatibility between states (MoCaNLO)
    drawRelCorr.cxx   relative NLO correction per polarisation state (MoCaNLO)

Run (all the POWHEG vs MoCaNLO plots, local data, output in ./plots_powheg):

    ./makePowhegPlots.sh
    POWHEG_LO=lo ./makePowhegPlots.sh     (old LO sample, LO + 1st emission)

Run, one by one (from the macros directory, W+W+; wmwm for W-W-):

    M=/home/amassiro/Claude/mocanlo/runs/ssww_nlo_13p6_R04/histos/sf1
    P=/home/amassiro/Claude/powheg/data/histos_lhe

    root -l -b -q 'txt2root.cxx("MoCaNLO:'$M'/LO/wpwp_ew:MoCaNLO LO,POWHEG:'$P'/lo0_wpwp/wpwp:POWHEG LO", "histos_PWGLO_wpwp.root")'
    root -l -b -q 'txt2root.cxx("MoCaNLO:'$M'/NLOQCD/wpwp:MoCaNLO NLO QCD,POWHEG:'$P'/qcd_wpwp/wpwp:POWHEG NLO QCD (LHE)", "histos_PWGQCD_wpwp.root")'

    root -l histos_PWGLO_wpwp.root  'draw.cxx("m_jj", "plots/PWGLO_wpwp", -1, 0.8, 1.2, 1, 2)'
    root -l histos_PWGQCD_wpwp.root 'draw.cxx("m_jj", "plots/PWGQCD_wpwp", -1, 0.6, 1.4, 1, 2)'
    root -l histos_PWGQCD_wpwp.root 'draw.cxx("pt_e", "plots/PWGQCD_wpwp", -1, 0.6, 1.4, 1, 2)'

    root -l -b -q 'pwgRatio.C("histos_PWGLO_wpwp.root", "histos_PWGQCD_wpwp.root", "m_jj", 2)'

    root -l 'drawPeak.cxx("/home/amassiro/Claude/powheg/data/histos_peak", "wpwp", "mjj_mindr", "plots/PEAK_wpwp", "lo0")'

    draw.cxx arguments:     variable, output dir, log y (-1 = automatic), ratio min, ratio max, fold under/overflow, rebin
    drawPeak.cxx variables: mjj_lead, mjj_mindr, mjj_mindr_fid, mjj_lead_3j, mjj_mindr_3j

NB: the text histograms are not in the repository: local copy in /home/amassiro/Claude/powheg/data (see README.md there),
MoCaNLO histograms in /home/amassiro/Claude/mocanlo/runs/ssww_nlo_13p6_R04/histos/sf1.


Results
====

Pure LO (POWHEG lo0 vs MoCaNLO LO): sigma +0.6% (W+W+), +0.3% (W-W-);
m_jj -15% (-11%) at 100-300 GeV (non-VBS diagrams not in vbf_wp_wp, likely), +1-6% above, -10% (-18%) in the last bin with overflow.
Old LO + 1st emission (lo): sigma -1.0% (-1.4%), m_jj +16% (+11%) at low m_jj, -14% (-22%) above 2.7 TeV.

NLO QCD: POWHEG 4.989 fb vs MoCaNLO 6.077 fb (W+W+), 1.812 vs 2.571 fb (W-W-). The difference is at low m_jj:
NLO / LO at m_jj = 100-300 GeV is 3.2 in MoCaNLO and 0.8 in POWHEG; above 500 GeV the two agree within the MC uncertainties.
In MoCaNLO the low-m_jj excess comes from the real emission of the q qbar' channels (u dbar -> W+W+ ubar d g, ...)
and of the q g channels (u g -> W+W+ d d ubar, ...), about 0.5 fb each: non-VBS topologies (e.g. WWW with W -> jj)
that are not in the VBS approximation of vbf_wp_wp. Hypothesis under test (MoCaNLO m_j1j3, m_j2j3).
No W/Z -> jj peak in POWHEG m_jj, as expected.

MadGraph-like veto (event removed if any pair of jets with pT > 10 GeV has m_jj < 100 GeV), W+W+ NLO QCD, LO 5.18 fb:
MoCaNLO 6.08 -> 2.29 fb (real emission rerun with the veto, one seed), POWHEG 4.99 -> 3.31 fb.
At NLO the veto removes also the VBS real emission with a third jet close to a tagging jet (jet veto): not a clean removal of W -> jj.
