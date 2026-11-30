//
// Convert text histograms (left right value error) into TH1D
//   inputs = "label:dir:title,label:dir:title,..."
//   histograms are named <label>_<name>, from files <dir>/histogram_<name>.dat
//   under/overflow (lines '# underflow sigma error', '# overflow sigma error') go to bins 0 and N+1
//
//   root -l -b -q 'txt2root.cxx("MoCaNLO:/path/mocanlo/wpwp:MoCaNLO #mu=M_{W},MG2:/path/mg2/wpwp:MG #mu=M_{W}", "histos_wpwp.root")'
//

#include <fstream>
#include <sstream>

void txt2root(TString inputs, TString output = "histos.root") {

  TFile* outfile = new TFile(output, "RECREATE");
  TString samples = "";

  TObjArray* list_inputs = inputs.Tokenize(",");
  for (int iInput = 0; iInput < list_inputs->GetEntries(); iInput++) {
    TString one = ((TObjString*) list_inputs->At(iInput))->GetString();
    TObjArray* fields = one.Tokenize(":");
    TString label = ((TObjString*) fields->At(0))->GetString();
    TString dir   = ((TObjString*) fields->At(1))->GetString();
    TString title = fields->GetEntries() > 2 ? ((TObjString*) fields->At(2))->GetString() : label;
    samples += (samples == "" ? "" : ",") + label;

    //---- loop on files in the directory
    TSystemDirectory system_dir("dir", dir);
    TList* files = system_dir.GetListOfFiles();
    TIter next(files);
    TSystemFile* file;
    int n_histos = 0;
    while ((file = (TSystemFile*) next())) {
      TString file_name = file->GetName();
      if (!file_name.BeginsWith("histogram_") || !file_name.EndsWith(".dat")) continue;
      TString name = file_name;
      name.ReplaceAll("histogram_", "");
      name.ReplaceAll(".dat", "");

      std::vector<double> edges;
      std::vector<double> values;
      std::vector<double> errors;
      double flow_value[2] = {0, 0};
      double flow_error[2] = {0, 0};
      std::ifstream infile((dir + "/" + file_name).Data());
      std::string line;
      while (std::getline(infile, line)) {
        //---- "# underflow sigma error" and "# overflow sigma error" (integrated, fb)
        if (line.rfind("# underflow ", 0) == 0 || line.rfind("# overflow ", 0) == 0) {
          std::istringstream iss_flow(line);
          std::string hash, which;
          double value, error;
          iss_flow >> hash >> which >> value >> error;
          int index = (which == "underflow") ? 0 : 1;
          flow_value[index] = value;
          flow_error[index] = error;
          continue;
        }
        if (line.size() == 0 || line[0] == '#') continue;
        std::istringstream iss(line);
        double left, right, value, error;
        if (!(iss >> left >> right >> value >> error)) continue;
        if (edges.size() == 0) edges.push_back(left);
        edges.push_back(right);
        values.push_back(value);
        errors.push_back(error);
      }

      outfile->cd();
      TH1D* histo = new TH1D(label + "_" + name, title, edges.size() - 1, &edges[0]);
      for (unsigned int iBin = 0; iBin < values.size(); iBin++) {
        histo->SetBinContent(iBin + 1, values[iBin]);
        histo->SetBinError(iBin + 1, errors[iBin]);
      }
      //---- under/overflow stored as dsigma/dx, using the width of the first/last bin
      int n_bins = histo->GetNbinsX();
      histo->SetBinContent(0, flow_value[0] / histo->GetBinWidth(1));
      histo->SetBinError(0, flow_error[0] / histo->GetBinWidth(1));
      histo->SetBinContent(n_bins + 1, flow_value[1] / histo->GetBinWidth(n_bins));
      histo->SetBinError(n_bins + 1, flow_error[1] / histo->GetBinWidth(n_bins));
      histo->Write();
      n_histos++;
    }
    std::cout << " " << label << " : " << n_histos << " histograms from " << dir << std::endl;
  }

  //---- keep the order of the samples (first = reference for the ratio)
  TNamed sample_list("samples", samples.Data());
  sample_list.Write();
  outfile->Close();
  std::cout << " written " << output << std::endl;
}
