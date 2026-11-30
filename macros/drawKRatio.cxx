//
// Compatibility of the NLO / LO correction factors between polarisation states: K_pol / K_ref per bin, K = NLO / LO,
//   with chi2 / ndf of K_pol / K_ref = 1 (the samples of different states are statistically independent)
//   samples in the file (txt2root.cxx) named LO<pol> and NLO<pol>
//   root -l -b -q histos_POLEW_wpwp.root 'drawKRatio.cxx("m_jj", "plots/POLEW_wpwp", "UU", "LL,TT,LTTL", 0.8, 1.2, 2, "W^{+}W^{+}, NLO EW, R = 0.4")'
//   uu_title: legend title of the unpolarised sample (e.g. "W^{+}W^{+} (unpolarized)")
//   ref = "none": K itself per state (no ratio), legend with the inclusive K; pairwise chi2 between the states printed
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


void drawKRatio(TString name = "m_jj", TString outdir = "plots", TString ref = "UU", TString pols = "LL,TT,LTTL", double y_min = 0.8, double y_max = 1.2, int rebin = 2, TString header = "", TString uu_title = "") {

  TFile* infile = _file0;

  std::map<TString, TString> titles = {
    {"pt_j1", "p_{T}^{j1} [GeV]"}, {"pt_j2", "p_{T}^{j2} [GeV]"}, {"m_jj", "m_{jj} [GeV]"}, {"deta_jj", "|#Delta#eta_{jj}|"},
    {"dphi_jj", "#Delta#phi_{jj}"}, {"pt_e", "p_{T}^{e} [GeV]"}, {"pt_mu", "p_{T}^{#mu} [GeV]"}, {"m_emu", "m_{e#mu} [GeV]"},
    {"m_lvlv", "m_{e#nu#mu#nu} [GeV]"}, {"pt_emu", "p_{T}^{e#mu} [GeV]"}, {"ptmiss", "p_{T}^{miss} [GeV]"}
  };
  std::map<TString, TString> pol_titles = {
    {"UU", uu_title != "" ? uu_title : TString("W_{U}W_{U} (unpolarised)")}, {"LL", "W_{L}W_{L}"}, {"TT", "W_{T}W_{T}"}, {"LTTL", "W_{L}W_{T}+W_{T}W_{L}"}, {"LT", "W_{L}W_{T}"}, {"TL", "W_{T}W_{L}"}
  };
  TString x_title = titles.count(name) ? titles[name] : name;
  int colors[6] = {kRed, kBlue, kGreen+2, kMagenta, kOrange+1, kBlack};

  //---- K = NLO / LO per bin, with uncertainty
  auto getK = [&](TString pol, TString tag) -> TH1D* {
    TH1D* h_lo  = getHisto(infile, "LO"  + pol + "_" + name, rebin);
    TH1D* h_nlo = getHisto(infile, "NLO" + pol + "_" + name, rebin);
    if (!h_lo || !h_nlo) return (TH1D*) 0;
    TH1D* k = (TH1D*) h_nlo->Clone("K_" + pol + "_" + name + tag);
    for (int iBin = 1; iBin <= k->GetNbinsX(); iBin++) {
      double lo = h_lo->GetBinContent(iBin);
      double nlo = h_nlo->GetBinContent(iBin);
      if (lo > 0 && nlo > 0) {
        k->SetBinContent(iBin, nlo / lo);
        //---- NLO = LO + delta (same Born runs): K = 1 + delta / LO, sigma_delta^2 = sigma_NLO^2 - sigma_LO^2
        double s_lo = h_lo->GetBinError(iBin);
        double s_delta2 = std::max(0., pow(h_nlo->GetBinError(iBin), 2) - s_lo * s_lo);
        k->SetBinError(iBin, sqrt(s_delta2 / (lo * lo) + pow((nlo - lo) / (lo * lo) * s_lo, 2)));
      }
      else {
        k->SetBinContent(iBin, 0);
        k->SetBinError(iBin, 0);
      }
    }
    return k;
  };

  bool no_ref = (ref == "none");
  TH1D* k_ref = no_ref ? (TH1D*) 0 : getK(ref, "_ref");
  if (!no_ref && !k_ref) return;

  TCanvas* cc = new TCanvas ("cc", "", 800, 600);
  cc->SetGrid();
  cc->SetLeftMargin(0.13);

  TLegend* leg = new TLegend(0.15, 0.70, 0.89, 0.89);
  leg->SetBorderSize(1);
  leg->SetFillColor(kWhite);
  if (header != "") leg->SetHeader(header + ", K = NLO / LO");

  TObjArray* list_pols = pols.Tokenize(",");
  bool first = true;
  std::vector<TH1D*> ks;
  std::vector<TString> kpols;
  for (int iPol = 0; iPol < list_pols->GetEntries(); iPol++) {
    TString pol = ((TObjString*) list_pols->At(iPol))->GetString();
    TH1D* k = getK(pol, "");
    if (!k) continue;
    TH1D* r = (TH1D*) k->Clone("R_" + pol + "_" + name);
    double chi2 = 0;
    int ndf = 0;
    for (int iBin = 1; iBin <= r->GetNbinsX(); iBin++) {
      double a = k->GetBinContent(iBin);
      double b = no_ref ? 1. : k_ref->GetBinContent(iBin);
      if (a > 0 && b > 0) {
        double e = no_ref ? k->GetBinError(iBin) : a / b * sqrt(pow(k->GetBinError(iBin) / a, 2) + pow(k_ref->GetBinError(iBin) / b, 2));
        r->SetBinContent(iBin, a / b);
        r->SetBinError(iBin, e);
        if (e > 0 && !no_ref) {
          chi2 += pow((a / b - 1.) / e, 2);
          ndf++;
        }
      }
      else {
        r->SetBinContent(iBin, 0);
        r->SetBinError(iBin, 0);
      }
    }
    std::cout << " " << name << " " << pol << "/" << ref << " chi2/ndf = " << chi2 << "/" << ndf << " p-value = " << TMath::Prob(chi2, ndf) << std::endl;
    r->SetStats(0);
    r->SetTitle("");
    //---- unpolarised always black
    int color = (pol == "UU") ? kBlack : colors[iPol % 6];
    r->SetLineColor(color);
    r->SetMarkerColor(color);
    //---- unpolarised: open square
    //---- different marker per state: LL full circle, LT+TL full triangle up, TT full triangle down, others full diamond
    std::map<TString, int> markers = {{"LL", 20}, {"LTTL", 22}, {"TT", 23}, {"UU", 25}};
    r->SetMarkerStyle(markers.count(pol) ? markers[pol] : 33);
    r->SetMarkerSize(1.1);
    r->SetLineWidth(2);
    r->GetXaxis()->SetTitle(x_title);
    r->GetYaxis()->SetTitle(no_ref ? "K = NLO / LO" : Form("K_{pol} / K_{%s}", ref.Data()));
    r->GetYaxis()->SetTitleOffset(1.1);
    r->SetMinimum(y_min);
    r->SetMaximum(y_max);
    r->Draw(first ? "E1" : "E1 same");
    first = false;
    if (no_ref) {
      TH1D* h_lo  = getHisto(infile, "LO"  + pol + "_" + name, rebin);
      TH1D* h_nlo = getHisto(infile, "NLO" + pol + "_" + name, rebin);
      leg->AddEntry(r, Form("%s: inclusive K = %.3f", (pol_titles.count(pol) ? pol_titles[pol] : pol).Data(), h_nlo->Integral("width") / h_lo->Integral("width")), "lp");
      ks.push_back(k);
      kpols.push_back(pol);
    }
    else leg->AddEntry(r, Form("%s / %s: #chi^{2}/ndf = %.0f/%d, p = %.1g", (pol_titles.count(pol) ? pol_titles[pol] : pol).Data(),
                          (pol_titles.count(ref) ? pol_titles[ref] : ref).Data(), chi2, ndf, TMath::Prob(chi2, ndf)), "lp");
  }
  leg->Draw();

  //---- pairwise compatibility of the K factors (independent samples)
  for (unsigned int i = 0; i < ks.size(); i++) {
    for (unsigned int j = i + 1; j < ks.size(); j++) {
      double chi2 = 0;
      int ndf = 0;
      for (int iBin = 1; iBin <= ks[i]->GetNbinsX(); iBin++) {
        double e2 = pow(ks[i]->GetBinError(iBin), 2) + pow(ks[j]->GetBinError(iBin), 2);
        if (ks[i]->GetBinContent(iBin) > 0 && ks[j]->GetBinContent(iBin) > 0 && e2 > 0) {
          chi2 += pow(ks[i]->GetBinContent(iBin) - ks[j]->GetBinContent(iBin), 2) / e2;
          ndf++;
        }
      }
      std::cout << " " << name << " K(" << kpols[i] << ") vs K(" << kpols[j] << ") chi2/ndf = " << chi2 << "/" << ndf << " p-value = " << TMath::Prob(chi2, ndf) << std::endl;
    }
  }

  TString tag = no_ref ? "k_" : "kratio_";
  gSystem->mkdir(outdir, kTRUE);
  cc->SaveAs(outdir + "/" + tag + name + ".png");
  cc->SaveAs(outdir + "/" + tag + name + ".pdf");
}
