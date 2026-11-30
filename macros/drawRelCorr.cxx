//
// Relative NLO correction per polarisation state: (NLO / LO - 1) in %, one line per state
//   samples in the file (txt2root.cxx) named LO<pol> and NLO<pol>, e.g. LOUU, NLOUU, LOLL, NLOLL, ...
//   root -l -b -q histos_POLEW_wpwp.root 'drawRelCorr.cxx("m_jj", "plots/POLEW_wpwp", "UU,LL,TT,LTTL", -30, 10, 2, "W^{+}W^{+}, NLO EW, R = 0.4")'
//   underflow/overflow folded into the first/last bin, rebin = n merges groups of n bins
//

TH1D* getHisto(TFile* infile, TString hname, int rebin) {
  TH1D* histo = (TH1D*) infile->Get(hname);
  if (!histo) {
    std::cout << " missing " << hname << std::endl;
    return 0;
  }
  histo = (TH1D*) histo->Clone(hname + "_clone");
  int n_bins = histo->GetNbinsX();
  //---- fold underflow/overflow
  histo->SetBinContent(1, histo->GetBinContent(1) + histo->GetBinContent(0));
  histo->SetBinError(1, sqrt(pow(histo->GetBinError(1), 2) + pow(histo->GetBinError(0), 2)));
  histo->SetBinContent(n_bins, histo->GetBinContent(n_bins) + histo->GetBinContent(n_bins + 1));
  histo->SetBinError(n_bins, sqrt(pow(histo->GetBinError(n_bins), 2) + pow(histo->GetBinError(n_bins + 1), 2)));
  if (rebin <= 1) return histo;
  //---- merge groups of rebin bins, content is dsigma/dx -> width-weighted average
  std::vector<double> edges;
  for (int iBin = 1; iBin <= n_bins; iBin += rebin) edges.push_back(histo->GetBinLowEdge(iBin));
  edges.push_back(histo->GetBinLowEdge(n_bins + 1));
  TH1D* merged = new TH1D(hname + "_rebin", histo->GetTitle(), edges.size() - 1, &edges[0]);
  for (int iGroup = 0; iGroup < (int) edges.size() - 1; iGroup++) {
    double sum = 0;
    double err2 = 0;
    for (int iBin = 1 + iGroup * rebin; iBin <= std::min(n_bins, (iGroup + 1) * rebin); iBin++) {
      sum += histo->GetBinContent(iBin) * histo->GetBinWidth(iBin);
      err2 += pow(histo->GetBinError(iBin) * histo->GetBinWidth(iBin), 2);
    }
    merged->SetBinContent(iGroup + 1, sum / merged->GetBinWidth(iGroup + 1));
    merged->SetBinError(iGroup + 1, sqrt(err2) / merged->GetBinWidth(iGroup + 1));
  }
  return merged;
}

void drawRelCorr(TString name = "m_jj", TString outdir = "plots", TString pols = "UU,LL,TT,LTTL", double y_min = -30, double y_max = 10, int rebin = 2, TString header = "") {

  TFile* infile = _file0;

  std::map<TString, TString> titles = {
    {"pt_j1", "p_{T}^{j1} [GeV]"}, {"pt_j2", "p_{T}^{j2} [GeV]"}, {"y_j1", "y_{j1}"}, {"y_j2", "y_{j2}"},
    {"eta_j1", "#eta_{j1}"}, {"eta_j2", "#eta_{j2}"}, {"m_jj", "m_{jj} [GeV]"}, {"dy_jj", "|#Deltay_{jj}|"},
    {"deta_jj", "|#Delta#eta_{jj}|"}, {"dphi_jj", "#Delta#phi_{jj}"}, {"pt_e", "p_{T}^{e} [GeV]"}, {"pt_mu", "p_{T}^{#mu} [GeV]"},
    {"y_e", "y_{e}"}, {"y_mu", "y_{#mu}"}, {"eta_e", "#eta_{e}"}, {"eta_mu", "#eta_{#mu}"}, {"m_emu", "m_{e#mu} [GeV]"}, {"m_lvlv", "m_{e#nu#mu#nu} [GeV]"},
    {"pt_emu", "p_{T}^{e#mu} [GeV]"}, {"dy_emu", "|#Deltay_{e#mu}|"}, {"deta_emu", "|#Delta#eta_{e#mu}|"},
    {"dphi_emu", "#Delta#phi_{e#mu}"}, {"ptmiss", "p_{T}^{miss} [GeV]"}, {"zep_e", "|z_{e}|"}, {"zep_mu", "|z_{#mu}|"}
  };
  std::map<TString, TString> pol_titles = {
    {"UU", "W_{U}W_{U} (unpolarised)"}, {"LL", "W_{L}W_{L}"}, {"TT", "W_{T}W_{T}"}, {"LTTL", "W_{L}W_{T}+W_{T}W_{L}"}, {"LT", "W_{L}W_{T}"}, {"TL", "W_{T}W_{L}"}
  };
  TString x_title = titles.count(name) ? titles[name] : name;
  int colors[6] = {kBlack, kRed, kBlue, kGreen+2, kMagenta, kOrange+1};

  TCanvas* cc = new TCanvas ("cc", "", 800, 600);
  cc->SetGrid();
  cc->SetLeftMargin(0.13);

  TLegend* leg = new TLegend(0.40, 0.68, 0.89, 0.89);
  leg->SetBorderSize(1);
  leg->SetFillColor(kWhite);
  if (header != "") leg->SetHeader(header);

  TObjArray* list_pols = pols.Tokenize(",");
  bool first = true;
  for (int iPol = 0; iPol < list_pols->GetEntries(); iPol++) {
    TString pol = ((TObjString*) list_pols->At(iPol))->GetString();
    TH1D* h_lo  = getHisto(infile, "LO"  + pol + "_" + name, rebin);
    TH1D* h_nlo = getHisto(infile, "NLO" + pol + "_" + name, rebin);
    if (!h_lo || !h_nlo) continue;
    double sigma_lo  = h_lo->Integral("width");
    double sigma_nlo = h_nlo->Integral("width");
    //---- (NLO - LO) / LO in %, uncertainty from NLO only (dominated by the correction)
    TH1D* rel = (TH1D*) h_nlo->Clone("rel_" + pol + "_" + name);
    for (int iBin = 1; iBin <= rel->GetNbinsX(); iBin++) {
      double lo = h_lo->GetBinContent(iBin);
      if (lo > 0) {
        rel->SetBinContent(iBin, 100. * (h_nlo->GetBinContent(iBin) / lo - 1.));
        rel->SetBinError(iBin, 100. * h_nlo->GetBinError(iBin) / lo);
      }
      else {
        rel->SetBinContent(iBin, 0);
        rel->SetBinError(iBin, 0);
      }
    }
    rel->SetStats(0);
    rel->SetTitle("");
    rel->SetLineColor(colors[iPol % 6]);
    rel->SetMarkerColor(colors[iPol % 6]);
    rel->SetLineWidth(2);
    rel->GetXaxis()->SetTitle(x_title);
    rel->GetYaxis()->SetTitle("#delta = (NLO - LO) / LO [%]");
    rel->GetYaxis()->SetTitleOffset(1.1);
    rel->SetMinimum(y_min);
    rel->SetMaximum(y_max);
    rel->Draw(first ? "hist E" : "hist E same");
    first = false;
    leg->AddEntry(rel, Form("%s: #delta = %.1f%%", pol_titles.count(pol) ? pol_titles[pol].Data() : pol.Data(), 100. * (sigma_nlo / sigma_lo - 1.)), "l");
  }
  leg->Draw();

  gSystem->mkdir(outdir, kTRUE);
  cc->SaveAs(outdir + "/relcorr_" + name + ".png");
  cc->SaveAs(outdir + "/relcorr_" + name + ".pdf");
}
