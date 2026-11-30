//
// POWHEG / MoCaNLO per bin, and NLO / LO per bin for both programs
//   files from txt2root.cxx with samples named MoCaNLO and POWHEG, one file at LO and one at NLO
//   values printed as integrated sigma per (rebinned) bin in fb
//   root -l -b -q 'pwgRatio.C("histos_PWGLO_wpwp.root", "histos_PWGQCD_wpwp.root", "m_jj", 2)'
//

void pwgRatio(TString file_lo = "histos_PWGLO_wpwp.root", TString file_nlo = "histos_PWGQCD_wpwp.root", TString name = "m_jj", int rebin = 2) {
  TFile* f_lo  = new TFile(file_lo);
  TFile* f_nlo = new TFile(file_nlo);
  TH1D* m_lo  = (TH1D*) f_lo->Get("MoCaNLO_" + name);
  TH1D* p_lo  = (TH1D*) f_lo->Get("POWHEG_" + name);
  TH1D* m_nlo = (TH1D*) f_nlo->Get("MoCaNLO_" + name);
  TH1D* p_nlo = (TH1D*) f_nlo->Get("POWHEG_" + name);
  for (auto h : {m_lo, p_lo, m_nlo, p_nlo}) {
    //---- dsigma/dx: rebin sums the densities, divide by rebin to keep dsigma/dx
    h->Rebin(rebin);
    h->Scale(1. / rebin);
  }
  printf("%13s | %9s %9s %6s | %9s %9s %6s | %8s %8s\n", "bin", "MoCa LO", "MoCa NLO", "K", "PWG LO", "PWG NLO", "K", "PWG/MoCa", "PWG/MoCa");
  printf("%13s | %9s %9s %6s | %9s %9s %6s | %8s %8s\n", "", "[fb]", "[fb]", "", "[fb]", "[fb]", "", "LO", "NLO");
  for (int iBin = 1; iBin <= m_lo->GetNbinsX(); iBin++) {
    double w = m_lo->GetBinWidth(iBin);
    double ml = m_lo->GetBinContent(iBin) * w;
    double mn = m_nlo->GetBinContent(iBin) * w;
    double pl = p_lo->GetBinContent(iBin) * w;
    double pn = p_nlo->GetBinContent(iBin) * w;
    printf("%6.0f-%6.0f | %9.5f %9.5f %6.2f | %9.5f %9.5f %6.2f | %8.2f %8.2f\n", m_lo->GetXaxis()->GetBinLowEdge(iBin), m_lo->GetXaxis()->GetBinUpEdge(iBin),
           ml, mn, mn / ml, pl, pn, pn / pl, pl / ml, pn / mn);
  }
}
