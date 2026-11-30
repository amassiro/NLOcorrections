//
// Overlay one distribution for all samples, ratio to the first sample
//   root -l histos_wpwp.root 'draw.cxx("m_jj")'
//   root -l -b -q histos_wpwp.root 'draw.cxx("m_jj", "plots/wpwp")'
//   underflow/overflow folded into the first/last bin (fold = 1, default)
//   rebin = n merges groups of n bins (the last group can be shorter)
//

void draw(TString name = "m_jj", TString outdir = "plots", int log_y = -1, double ratio_min = 0.8, double ratio_max = 1.2, int fold = 1, int rebin = 1) {

  TFile* infile = _file0;
  TString samples = ((TNamed*) infile->Get("samples"))->GetTitle();
  TObjArray* labels = samples.Tokenize(",");

  int colors[6] = {kBlack, kRed, kBlue, kGreen+2, kMagenta, kOrange+1};

  //---- axis titles
  std::map<TString, TString> titles = {
    {"pt_j1", "p_{T}^{j1} [GeV]"}, {"pt_j2", "p_{T}^{j2} [GeV]"}, {"y_j1", "y_{j1}"}, {"y_j2", "y_{j2}"},
    {"eta_j1", "#eta_{j1}"}, {"eta_j2", "#eta_{j2}"}, {"m_jj", "m_{jj} [GeV]"}, {"dy_jj", "|#Deltay_{jj}|"},
    {"deta_jj", "|#Delta#eta_{jj}|"}, {"dphi_jj", "#Delta#phi_{jj}"}, {"pt_e", "p_{T}^{e} [GeV]"}, {"pt_mu", "p_{T}^{#mu} [GeV]"},
    {"y_e", "y_{e}"}, {"y_mu", "y_{#mu}"}, {"eta_e", "#eta_{e}"}, {"eta_mu", "#eta_{#mu}"}, {"m_emu", "m_{e#mu} [GeV]"}, {"m_lvlv", "m_{e#nu#mu#nu} [GeV]"},
    {"pt_emu", "p_{T}^{e#mu} [GeV]"}, {"dy_emu", "|#Deltay_{e#mu}|"}, {"deta_emu", "|#Delta#eta_{e#mu}|"},
    {"dphi_emu", "#Delta#phi_{e#mu}"}, {"ptmiss", "p_{T}^{miss} [GeV]"}, {"zep_e", "|z_{e}|"}, {"zep_mu", "|z_{#mu}|"}
  };
  TString x_title = titles.count(name) ? titles[name] : name;

  //---- log scale for the steeply falling distributions
  if (log_y < 0) log_y = (name.BeginsWith("pt") || name.BeginsWith("m_")) ? 1 : 0;

  TCanvas* cc = new TCanvas ("cc", "", 800, 600);
  //---- larger ratio pad (40% of the canvas)
  TPad* pad_up = new TPad("pad_up", "", 0, 0.4, 1, 1);
  pad_up->SetBottomMargin(0.02);
  pad_up->Draw();
  TPad* pad_down = new TPad("pad_down", "", 0, 0, 1, 0.4);
  pad_down->SetTopMargin(0.02);
  pad_down->SetBottomMargin(0.25);
  pad_down->Draw();

  TLegend* leg = new TLegend(0.50, 0.70, 0.90, 0.90);
  leg->SetBorderSize(1);
  leg->SetFillColor(kWhite);

  TH1D* h_ref = 0;
  std::vector<TH1D*> ratios;
  double max_y = 0;
  double min_y = 1e30;

  for (int iSample = 0; iSample < labels->GetEntries(); iSample++) {
    TString label = ((TObjString*) labels->At(iSample))->GetString();
    TH1D* histo = (TH1D*) infile->Get(label + "_" + name);
    if (!histo) {
      std::cout << " missing " << label << "_" << name << std::endl;
      continue;
    }
    TString legend_title = histo->GetTitle();

    //---- fold underflow into the first bin and overflow into the last bin
    if (fold) {
      int n_bins = histo->GetNbinsX();
      histo->SetBinContent(1, histo->GetBinContent(1) + histo->GetBinContent(0));
      histo->SetBinError(1, sqrt(pow(histo->GetBinError(1), 2) + pow(histo->GetBinError(0), 2)));
      histo->SetBinContent(n_bins, histo->GetBinContent(n_bins) + histo->GetBinContent(n_bins + 1));
      histo->SetBinError(n_bins, sqrt(pow(histo->GetBinError(n_bins), 2) + pow(histo->GetBinError(n_bins + 1), 2)));
      histo->SetBinContent(0, 0);
      histo->SetBinError(0, 0);
      histo->SetBinContent(n_bins + 1, 0);
      histo->SetBinError(n_bins + 1, 0);
    }

    //---- merge groups of rebin bins (the last group can be shorter), content is dsigma/dx -> width-weighted average
    if (rebin > 1) {
      int n_bins = histo->GetNbinsX();
      std::vector<double> edges;
      for (int iBin = 1; iBin <= n_bins; iBin += rebin) edges.push_back(histo->GetBinLowEdge(iBin));
      edges.push_back(histo->GetBinLowEdge(n_bins + 1));
      TH1D* merged = new TH1D(TString(histo->GetName()) + "_rebin", histo->GetTitle(), edges.size() - 1, &edges[0]);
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
      histo = merged;
    }
    histo->SetLineColor(colors[iSample % 6]);
    histo->SetMarkerColor(colors[iSample % 6]);
    histo->SetLineWidth(2);
    max_y = std::max(max_y, histo->GetMaximum());
    //---- y minimum from the reference sample only, ignoring bins below 1e-3 x its maximum (tiny edge bins, NLO fluctuations)
    if (!h_ref) {
      for (int iBin = 0; iBin < histo->GetNbinsX(); iBin++) {
        double content = histo->GetBinContent(iBin + 1);
        if (content > 1e-3 * histo->GetMaximum()) min_y = std::min(min_y, content);
      }
    }

    pad_up->cd();
    if (!h_ref) {
      h_ref = histo;
      histo->SetStats(0);
      histo->GetYaxis()->SetTitle("d#sigma/dx [fb/unit]");
      histo->GetXaxis()->SetLabelSize(0);
      histo->Draw("hist E");
    }
    else {
      histo->Draw("hist E same");
    }
    histo->SetTitle("");
    leg->AddEntry(histo, Form("%s (%.3f fb)", legend_title.Data(), histo->Integral("width")), "l");

    //---- ratio to the first sample
    TH1D* ratio = (TH1D*) histo->Clone(label + "_" + name + "_ratio");
    ratio->Divide(h_ref);
    ratios.push_back(ratio);
  }

  if (!h_ref) return;

  pad_up->cd();
  if (log_y) {
    pad_up->SetLogy();
    h_ref->SetMinimum(0.3 * min_y);
    h_ref->SetMaximum(5 * max_y);
  }
  else {
    h_ref->SetMinimum(0);
    h_ref->SetMaximum(1.3 * max_y);
  }
  leg->Draw();
  pad_up->SetGrid();

  pad_down->cd();
  for (unsigned int iRatio = 0; iRatio < ratios.size(); iRatio++) {
    TH1D* ratio = ratios[iRatio];
    if (iRatio == 0) {
      ratio->SetStats(0);
      ratio->SetTitle("");
      ratio->GetYaxis()->SetTitle("ratio");
      ratio->GetYaxis()->SetRangeUser(ratio_min, ratio_max);
      ratio->GetYaxis()->SetNdivisions(505);
      ratio->GetYaxis()->SetTitleSize(0.08);
      ratio->GetYaxis()->SetTitleOffset(0.55);
      ratio->GetYaxis()->SetLabelSize(0.07);
      ratio->GetXaxis()->SetTitle(x_title);
      ratio->GetXaxis()->SetTitleSize(0.09);
      ratio->GetXaxis()->SetLabelSize(0.08);
      ratio->Draw("hist E");
    }
    else {
      ratio->Draw("hist E same");
    }
  }
  pad_down->SetGrid();

  gSystem->mkdir(outdir, kTRUE);
  cc->SaveAs(outdir + "/" + name + ".png");
  cc->SaveAs(outdir + "/" + name + ".pdf");
}
