#
# Common histogram definitions for MoCaNLO (plot_card.xml) and MadGraph (LHE)
#   objects: e, mu, j1, j2 (pT ordered tag jets, j1 j2 = two leading-pT jets), nu (sum of neutrinos)
#   angles in rad
#   NB: at LO all final-state particles are massless, so y = eta for single objects
#

import math

pi = math.pi

# name, type, objects, xmin, xmax, bin width, abs
histos = [
  # ---- jets ----
  ['pt_j1',      'transverse_momentum',        ['j1'],             0.,  600.,  20.,  False],
  ['pt_j2',      'transverse_momentum',        ['j2'],             0.,  400.,  20.,  False],
  ['y_j1',       'rapidity',                   ['j1'],            -5.,    5.,  0.5,  False],
  ['y_j2',       'rapidity',                   ['j2'],            -5.,    5.,  0.5,  False],
  ['eta_j1',     'pseudorapidity',             ['j1'],            -5.,    5.,  0.5,  False],
  ['eta_j2',     'pseudorapidity',             ['j2'],            -5.,    5.,  0.5,  False],
  ['m_jj',       'invariant_mass',             ['j1', 'j2'],     100., 3100., 100.,  False],
  ['dy_jj',      'rapidity_separation',        ['j1', 'j2'],       0.,   10.,  0.5,  True ],
  ['deta_jj',    'pseudorapidity_separation',  ['j1', 'j2'],       0.,   10.,  0.5,  True ],
  ['dphi_jj',    'azimuthal_angle_separation', ['j1', 'j2'],       0.,    pi, pi/20, False],
  # ---- leptons ----
  ['pt_e',       'transverse_momentum',        ['e'],              0.,  400.,  20.,  False],
  ['pt_mu',      'transverse_momentum',        ['mu'],             0.,  400.,  20.,  False],
  ['y_e',        'rapidity',                   ['e'],             -3.,    3.,  0.25, False],
  ['y_mu',       'rapidity',                   ['mu'],            -3.,    3.,  0.25, False],
  ['eta_e',      'pseudorapidity',             ['e'],             -3.,    3.,  0.25, False],
  ['eta_mu',     'pseudorapidity',             ['mu'],            -3.,    3.,  0.25, False],
  ['m_emu',      'invariant_mass',             ['e', 'mu'],        0.,  800.,  20.,  False],
  ['m_lvlv',     'invariant_mass',             ['e', 'mu', 'nu'],  0., 2000.,  50.,  False],
  ['pt_emu',     'transverse_momentum',        ['e', 'mu'],        0.,  400.,  20.,  False],
  ['dy_emu',     'rapidity_separation',        ['e', 'mu'],        0.,    6.,  0.25, True ],
  ['deta_emu',   'pseudorapidity_separation',  ['e', 'mu'],        0.,    6.,  0.25, True ],
  ['dphi_emu',   'azimuthal_angle_separation', ['e', 'mu'],        0.,    pi, pi/20, False],
  # ---- others ----
  ['ptmiss',     'transverse_momentum',        ['nu'],             0.,  400.,  20.,  False],
  ['zep_e',      'z3rap',                      ['e', 'j1', 'j2'],  0.,   2.5,  0.1,  True ],
  ['zep_mu',     'z3rap',                      ['mu', 'j1', 'j2'], 0.,   2.5,  0.1,  True ],
]

# MoCaNLO (jet_type, jet_tag, jet_order) per channel
mocanloObjects = {
  'wpwp' : { 'e' : (4, 1, 1), 'mu' : (16, 1, 1), 'j1' : (1, 1, 1), 'j2' : (1, 1, 2), 'nu' : (6, 0, 0) },
  'wmwm' : { 'e' : (5, 1, 1), 'mu' : (17, 1, 1), 'j1' : (1, 1, 1), 'j2' : (1, 1, 2), 'nu' : (6, 0, 0) },
}
