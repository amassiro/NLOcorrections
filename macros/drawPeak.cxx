// m_jj at low mass from the POWHEG LHE files (lheMjjPeak.py), LO and NLO QCD, to look for W -> jj / Z -> jj peaks
//   root -l -b -q 'drawPeak.cxx("/home/amassiro/Claude/powheg/data/histos_peak", "wpwp", "mjj_mindr", "plots/PEAK_wpwp", "lo0")'
//   lo: LO sample, lo0 = pure LO (LOevents 1), lo = bornonly 1 (LO + POWHEG first emission)

TH1D* readDat(const char* fname, const char* hname) {
  ifstream in(fname);
  string line;
  vector<double> left, right, val, err;
  while (getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    double l, r, v, e;
    istringstream ss(line);
    ss >> l >> r >> v >> e;
    left.push_back(l); right.push_back(r); val.push_back(v); err.push_back(e);
  }
  vector<double> edges = left;
  edges.push_back(right.back());
  TH1D* h = new TH1D(hname, "", edges.size() - 1, &edges[0]);
  for (unsigned int i = 0; i < val.size(); i++) {
    h->SetBinContent(i + 1, val[i]);
    h->SetBinError(i + 1, err[i]);
  }
  return h;
}

void drawPeak(const char* dir, const char* c = "wpwp", const char* n = "mjj_mindr", const char* outdir = "plots/PEAK_wpwp", const char* lo = "lo0") {
  gStyle->SetOptStat(0);
  TH1D* h_lo  = readDat(Form("%s/%s_%s/%s/histogram_%s.dat", dir, lo, c, c, n), "h_lo");
  TH1D* h_nlo = readDat(Form("%s/qcd_%s/%s/histogram_%s.dat", dir, c, c, n), "h_nlo");

  TCanvas* cc = new TCanvas("cc", "", 800, 600);
  cc->SetLeftMargin(0.13);
  h_nlo->SetLineColor(kRed);   h_nlo->SetLineWidth(2);
  h_lo->SetLineColor(kBlue);   h_lo->SetLineWidth(2);
  double ymax = 1.2 * max(h_lo->GetMaximum(), h_nlo->GetMaximum());
  h_nlo->SetMaximum(ymax);
  h_nlo->SetMinimum(0.);
  TString xt = TString(n).Contains("mindr") ? "m_{jj} (min #DeltaR pair) [GeV]" : "m_{jj} (p_{T}-leading pair) [GeV]";
  h_nlo->GetXaxis()->SetTitle(xt);
  h_nlo->GetYaxis()->SetTitle("d#sigma/dm_{jj} [fb/GeV]");
  h_nlo->GetYaxis()->SetTitleOffset(1.3);
  h_nlo->Draw("hist e");
  h_lo->Draw("hist e same");

  //---- W and Z masses
  TLine* l_w = new TLine(80.4, 0., 80.4, ymax);
  TLine* l_z = new TLine(91.19, 0., 91.19, ymax);
  l_w->SetLineStyle(2); l_w->SetLineColor(kGray + 2); l_w->Draw();
  l_z->SetLineStyle(3); l_z->SetLineColor(kGray + 2); l_z->Draw();

  TLegend* leg = new TLegend(0.50, 0.70, 0.88, 0.88);
  leg->SetBorderSize(1);
  leg->SetFillColor(kWhite);
  leg->AddEntry(h_lo,  TString(lo) == "lo0" ? "POWHEG LO" : "POWHEG LO + 1st emission", "l");
  leg->AddEntry(h_nlo, "POWHEG NLO QCD (LHE)", "l");
  leg->AddEntry(l_w, "M_{W}", "l");
  leg->AddEntry(l_z, "M_{Z}", "l");
  leg->Draw();

  TLatex tl;
  tl.SetNDC(); tl.SetTextSize(0.035);
  tl.DrawLatex(0.15, 0.92, Form("%s, %s", TString(c) == "wpwp" ? "W^{+}W^{+}" : "W^{-}W^{-}",
    TString(n).Contains("fid") ? "m_{jj}(lead) > 100 GeV" : (TString(n).Contains("3j") ? "#geq 3 jets, no m_{jj} cut" : "no m_{jj} cut")));

  gSystem->mkdir(outdir, kTRUE);
  cc->SaveAs(Form("%s/%s.png", outdir, n));
  cc->SaveAs(Form("%s/%s.pdf", outdir, n));
}
