#include "cms_2111_06296.h"
// AUTHOR: kr
//  EMAIL: krolb@fuw.edu.pl
void Cms_2111_06296::initialize() {
  setAnalysisName("cms_2111_06296");          
  setInformation(""
    "\n"
  "");
  setLuminosity(137.0*units::INVFB);      
  bookSignalRegions("2l_low_04;2l_low_10;2l_low_20;2l_low_30;2l_med_01;2l_med_04;2l_med_10;2l_med_20;2l_med_30;2l_high_01;2l_high_04;2l_high_10;2l_high_20;2l_high_30;2l_ultra_01;2l_ultra_04;2l_ultra_10;2l_ultra_20;2l_ultra_30;3l_low_04;3l_low_10;3l_low_20;3l_low_30;3l_med_01;3l_med_04;3l_med_10;3l_med_20;3l_med_30;3l_WZ_low_04;3l_WZ_low_10;3l_WZ_low_20;3l_WZ_med_01;3l_WZ_med_04;3l_WZ_med_10;3l_WZ_med_20;stop_low_03;stop_low_08;stop_low_12;stop_low_16;stop_low_20;stop_low_25;stop_med_03;stop_med_08;stop_med_12;stop_med_16;stop_med_20;stop_med_25;stop_high_03;stop_high_08;stop_high_12;stop_high_16;stop_high_20;stop_high_25;stop_ultra_03;stop_ultra_08;stop_ultra_12;stop_ultra_16;stop_ultra_20;stop_ultra_25");
  bookSignalRegions("sos_2los_cr_dy_low_0;sos_2los_cr_dy_low_1;sos_2los_cr_dy_low_2;sos_2los_cr_dy_low_3;sos_2los_cr_dy_med_0;sos_2los_cr_dy_med_1;sos_2los_cr_dy_med_2;sos_2los_cr_dy_med_3;sos_2los_cr_dy_med_4;sos_2los_cr_ss_med_0;sos_2los_cr_ss_med_1;sos_2los_cr_ss_med_2;sos_2los_cr_ss_med_3;sos_2los_cr_ss_med_4;sos_2los_cr_tt_low_0;sos_2los_cr_tt_low_1;sos_2los_cr_tt_low_2;sos_2los_cr_tt_low_3;sos_2los_cr_tt_med_0;sos_2los_cr_tt_med_1;sos_2los_cr_tt_med_2;sos_2los_cr_tt_med_3;sos_2los_cr_tt_med_4;sos_3l_cr_wz_low_3;sos_3l_cr_wz_med_4");
  // You can also book cutflow regions with bookCutflowRegions("CR1;CR2;..."). Note that the regions are
  //  always ordered alphabetically in the cutflow output files.

  // You should initialize any declared variables here

  // Control histograms. Filled with raw event weights (Sum_W); normalised copies (events at 137/fb)
  // are written in finalize() next to the raw ones.
  h_mll_SFOS = new TH1D("mll_SFOS", "SFOS dilepton invariant mass;M(ll) [GeV];Sum_W / bin", 60, 0., 60.);
  h_mtautau  = new TH1D("mtautau", "m_{#tau#tau} (SFOS pair);m_{#tau#tau} [GeV];Sum_W / bin", 60, -200., 400.);
  h_mll_SFOS->SetDirectory(0);  h_mll_SFOS->Sumw2();
  h_mtautau->SetDirectory(0);   h_mtautau->Sumw2();
  sumW_all = 0.;

  diagOn = (getenv("CMS2111_DIAG") != nullptr);
  for (int r = 0; r < DIAG_NREG; r++) for (int v = 0; v < DIAG_NV; v++) for (int k = 0; k < DIAG_NCUT; k++) dcf[r][v][k] = dcf2[r][v][k] = 0.;
  if (diagOn) {
    const double C[DIAG_NC] = {1.00, 1.05, 1.10, 1.15};
    for (int ic = 0; ic < DIAG_NC; ic++) {
      hd_metht[ic] = new TH1D(Form("diag_metrawoverht_c%03.0f", 100*C[ic]),
          Form("raw MET/HT (c=%.2f), 2l presel. + ISR jet, HT>100, MET>200;MET_{raw}/H_{T};Sum_W", C[ic]), 80, 0., 4.);
      hd_metht[ic]->SetDirectory(0); hd_metht[ic]->Sumw2();
    }
    const char* tag[2] = {"nominal", "c110_up14"};
    for (int i = 0; i < 2; i++) {
      hd_met_presel[i] = new TH1D(Form("diag_met_presel_%s", tag[i]), "MET after 2l-EW preselection (cut_08);MET [GeV];Sum_W", 60, 0., 600.);
      hd_met_final[i]  = new TH1D(Form("diag_met_final_%s", tag[i]), "MET after all 2l Med/High/Ultra cuts except MET bin and trigger;MET [GeV];Sum_W", 60, 0., 600.);
      hd_met_presel[i]->SetDirectory(0); hd_met_presel[i]->Sumw2();
      hd_met_final[i]->SetDirectory(0);  hd_met_final[i]->Sumw2();
    }
    hd_dmet = new TH1D("diag_dmet_c110", "MET - MET_{raw}(c=1.10), 2l presel. + ISR jet;#Delta MET [GeV];Sum_W", 80, -20., 60.);
    hd_dmet->SetDirectory(0); hd_dmet->Sumw2();
  }
}

void Cms_2111_06296::analyze() {
  missingET->addMuons(muonsCombined);  // Adds muons to missing ET. This should almost always be done which is why this line is not commented out. Probably not since 3.4.2
  
  std::string year = "1900";
  double y = rand()/(RAND_MAX+1.);
  if (y < 0.262) year = "2016";
  else if (y > 0.565) year = "2018";
  else year = "2017";
  
  countCutflowEvent("00_all");
  sumW_all += weight;

  electronsLoose = filterPhaseSpace(electronsLoose, 3., -2.5, 2.5);
  electronsTight = filterPhaseSpace(electronsTight, 3., -2.5, 2.5);
  muonsCombined = filterPhaseSpace(muonsCombined, 3., -2.4, 2.4);
  electronsLoose = filterIsolation(electronsLoose);
  electronsTight = filterIsolation(electronsTight);
  muonsCombined = filterIsolation(muonsCombined);
  std::vector<Jet*> jetsAllDiag;
  if (diagOn) jetsAllDiag = jets;   // all reconstructed jets, for the raw-MET emulation
  jets = filterPhaseSpace(jets, 20., -2.4, 2.4);
  
  jets = overlapRemoval(jets, electronsLoose, 0.4);
  jets = overlapRemoval(jets, muonsCombined, 0.4);
  electronsLoose = overlapRemoval(electronsLoose, jets, 0.4);
  electronsTight = overlapRemoval(electronsTight, jets, 0.4);
  muonsCombined = overlapRemoval(muonsCombined, jets, 0.4);

  if (diagOn) diagnostics(jetsAllDiag);

  if (electronsLoose.size() + muonsCombined.size() > 3) return;
  countCutflowEvent("00_leptons<4");
  
  electronsLoose = filterPhaseSpace(electronsLoose, 30., -2.5, 2.5, false, true); //this excludes leptons with pt>30
  std::vector<Electron*> electronsSignal = filterPhaseSpace(electronsTight, 30., -2.5, 2.5, false, true); //this excludes leptons with pt>30
  std::vector<Muon*> muonsSignal = filterPhaseSpace(muonsCombined, 30., -2.4, 2.4, false, true);
  std::vector<Jet*> jetsSignal = filterPhaseSpace(jets, 25., -2.4, 2.4);
  if (electronsSignal.size() + muonsSignal.size() < 2) return;
  if (electronsSignal.size() + muonsSignal.size() < electronsTight.size() + muonsCombined.size()) return; //veto events with additional leptons with pt>30
  countCutflowEvent("01_2-3leptons");

  bool SS = false; //this selects events for SS CR
  if (electronsSignal.size() == 2 and muonsSignal.size() == 0 and electronsSignal[0]->Charge * electronsSignal[1]->Charge > 0) SS = true;
  if (muonsSignal.size() == 2 and electronsSignal.size() == 0 and muonsSignal[0]->Charge * muonsSignal[1]->Charge > 0) SS = true;
  if (muonsSignal.size() == 1 and electronsSignal.size() == 1 and muonsSignal[0]->Charge * electronsSignal[0]->Charge > 0) SS = true;
  
  std::vector<FinalStateObject*> leptonsLoose;
  for ( int i = 0; i <  electronsLoose.size(); i++ ) { //we later check that Loose survives to Tight
    FinalStateObject* lep = newFinalStateObject(electronsLoose[i]);
    leptonsLoose.push_back(lep);
    //cout << "e " ;
  }
  for ( int i = 0; i < muonsSignal.size(); i++ ) {
    FinalStateObject* lep = newFinalStateObject(muonsSignal[i]);
    leptonsLoose.push_back(lep);
    //cout << "mu " ;
  }
  std::sort(leptonsLoose.begin(), leptonsLoose.end(), FinalStateObject::sortByPT);

  // control histograms: exactly two leptons forming a same-flavour opposite-sign pair
  if (leptonsLoose.size() == 2 and leptonsLoose[0]->Type == leptonsLoose[1]->Type
      and leptonsLoose[0]->Charge * leptonsLoose[1]->Charge < 0) {
    h_mll_SFOS->Fill((leptonsLoose[0]->P4() + leptonsLoose[1]->P4()).M(), weight);
    h_mtautau->Fill(mtautau(leptonsLoose), weight);
  }

  std::vector<FinalStateObject*> leptonsTight;
  for ( int i = 0; i <  electronsTight.size(); i++ ) { //we later check that Tight survives
    double eff = rand()/double(RAND_MAX);
    if (electronsTight[i]->PT < 10. and eff > 0.6) continue;
    FinalStateObject* lep = newFinalStateObject(electronsTight[i]);
    leptonsTight.push_back(lep);
    //cout << "e " ;
  }
  for ( int i = 0; i < muonsSignal.size(); i++ ) {
    double eff = rand()/double(RAND_MAX);
    if (muonsSignal[i]->PT < 10. and eff > 0.70) continue;
    else if (muonsSignal[i]->PT < 20. and eff > 0.75) continue;
    else if (eff > 0.80) continue; //efficiency correction for muon trigger
    FinalStateObject* lep = newFinalStateObject(muonsSignal[i]);
    leptonsTight.push_back(lep);
    //cout << "mu " ;
  }
  std::sort(leptonsTight.begin(), leptonsTight.end(), FinalStateObject::sortByPT);

  if (SS) {
    // run SS selection and quit
    return;
  }

  std::vector<Jet*> bjets;
  for(int i=0; i<jets.size(); i++) {
    if ( checkBTag(jets[i]) ) {
      bjets.push_back(jets[i]);
    }
  }
  
 /* double mllOSmin = 999999.;
  double mllmin = 999999.;
  double mllmax = 0.;
  for ( int i = 0; i < leptons.size(); i++ ) {
    for ( int j = i+1; j < leptons.size(); j++ ) {
      if (leptons[i]->Charge * leptons[j]->Charge < 0 and leptons[i]->Type == leptons[j]->Type ) {
        double mll = (leptons[i]->P4() + leptons[j]->P4()).M();
        if (mll < mllmin) mllmin = mll;
      }
      if (leptons[i]->Charge * leptons[j]->Charge < 0  ) {
        double mll = (leptons[i]->P4() + leptons[j]->P4()).M();
        if (mll > mllmax) mllmax = mll;

      }
    }
  }*/

  bool SR = false; bool CR = false;
  //eventually OS-check is actually later in the cutflow... need to adjust here.. or maybe not
  // the CMS cutflow is totally stupid
  if (leptonsLoose.size() == 2) {
    countCutflowEvent("02_tt_dilep"); //found OS pair
    // run stop selections
    countCutflowEvent("02_2l_dilep");
    SR = SR_2l_low(leptonsLoose, leptonsTight, jetsSignal, year);
    SR = SR_2l_med(leptonsLoose, leptonsTight, jetsSignal, year);
    SR = SR_2l_high(leptonsLoose, leptonsTight, jetsSignal, year);
    SR = SR_2l_ultra(leptonsLoose, leptonsTight, jetsSignal, year);
    SR = SR_2l_tt_med(leptonsLoose, leptonsTight, jetsSignal, year);
    SR = SR_2l_tt_low(leptonsLoose, leptonsTight, jetsSignal, year);

    CR = CR_2l_DY_low(leptonsLoose, leptonsTight, jetsSignal, year);
    CR = CR_2l_DY_med(leptonsLoose, leptonsTight, jetsSignal, year);
    CR = CR_2l_SS(leptonsLoose, leptonsTight, jetsSignal, year);
    CR = CR_2l_tt_med(leptonsLoose, leptonsTight, jetsSignal, year);
    CR = CR_2l_tt_low(leptonsLoose, leptonsTight, jetsSignal, year);
  }
  else if  (leptonsTight.size() == 3 ) {
    countCutflowEvent("02_3l_dilep");
    SR = SR_3l_low(leptonsTight, jetsSignal, year);
    SR = SR_3l_med(leptonsTight, jetsSignal, year);
    SR = SRCR_WZ_low(leptonsTight, jetsSignal, year);
    SR = SRCR_WZ_med(leptonsTight, jetsSignal, year);
    // run 3l selections
  }
  else return; // 3 SS leptons or something weird

 
}

void Cms_2111_06296::finalize() {
  // Whatever should be done after the run goes here

  // Write control histograms to <output>/analysis/<prefix>_cms_2111_06296_histos.root
  //  - mll_SFOS, mtautau: raw Sum_W per bin (add these when combining runs, then scale by
  //    xsect*lumi/sum(SumOfWeights))
  //  - *_norm: expected events at the analysis luminosity, for this run alone
  // bookFile() is the only way to get the output path from a derived class; close its text stream
  // and write the ROOT file under that name instead.
  int ifile = bookFile("cms_2111_06296_histos.root", true);
  fStreams[ifile]->close();
  TFile hfile(fNames[ifile].c_str(), "RECREATE");
  h_mll_SFOS->Write();
  h_mtautau->Write();
  double scale = 0.;
  if (sumW_all > 0.) {
    scale = normalize(1.);   // xsect*lumi/sumOfWeights
    TH1D* hn1 = (TH1D*) h_mll_SFOS->Clone("mll_SFOS_norm");
    TH1D* hn2 = (TH1D*) h_mtautau->Clone("mtautau_norm");
    hn1->Scale(scale); hn1->GetYaxis()->SetTitle("events / bin");
    hn2->Scale(scale); hn2->GetYaxis()->SetTitle("events / bin");
    hn1->Write(); hn2->Write();
    delete hn1; delete hn2;
  }
  TH1D hsw("SumOfWeights", "bin 1: sum of all event weights, bin 2: xsect*lumi/SumOfWeights (=_norm scale)", 2, 0., 2.);
  hsw.SetBinContent(1, sumW_all);
  hsw.SetBinContent(2, scale);
  hsw.Write();
  hfile.Close();
  delete h_mll_SFOS; delete h_mtautau;

  if (diagOn) {
    // cutflow text file: per region, variant and CMS cut, events at 137/fb and raw Sum_W
    const double C[DIAG_NC] = {1.00, 1.05, 1.10, 1.15}, UP[DIAG_NU] = {1.4, 1.6};
    const char* reg[DIAG_NREG] = {"2los_sr_low", "2los_sr_med", "2los_sr_high", "2los_sr_ultra"};
    const char* cutsLow[DIAG_NCUT] = {"00_all", "01_none", "02_dilep", "03_sublepPt", "04_mll", "05_upsilonVeto", "06_dilepPt",
        "07_ISRjet", "08_METoverHT", "09_minHT", "10_metlow", "11_metlow_trig", "12_OS", "13_ledlepPt", "14_twoTight",
        "15_bveto", "16_mtautau", "17_mT", "18_SF", "19_mm", "20_pt5sublep"};
    const char* cutsHigh[DIAG_NCUT] = {"00_all", "01_none", "02_dilep", "03_sublepPt", "04_upsilonVeto", "05_dilepPt", "06_ISRjet",
        "07_METoverHT", "08_minHT", "09_met", "10_met_trig", "11_OS", "12_twoTight", "13_bveto", "14_mtautau", "15_mT",
        "16_SF", "17_mll_low", "18_JPsiVeto", "19_ledlepPt3p5", "20_mindR"};
    int itxt = bookFile("cms_2111_06296_diag_cutflow.txt", true);
    std::ofstream& os = *fStreams[itxt];
    os << "# MET diagnostics, CMS cut order. Columns: region variant c upper cut events(137/fb) err sumW\n";
    os << "# normalisation xsect*lumi/SumOfWeights = " << scale << "  SumOfWeights = " << sumW_all << "\n";
    for (int r = 0; r < DIAG_NREG; r++)
      for (int v = 0; v < DIAG_NV; v++)
        for (int k = 0; k < DIAG_NCUT; k++) {
          if (k == 1) continue;
          os << reg[r] << " v" << v << " " << C[v/2] << " " << UP[v%2] << " cut_" << (r == 0 ? cutsLow[k] : cutsHigh[k])
             << " " << dcf[r][v][k]*scale << " " << sqrt(dcf2[r][v][k])*scale << " " << dcf[r][v][k] << "\n";
        }
    os.close();
    int iroot = bookFile("cms_2111_06296_diag.root", true);
    fStreams[iroot]->close();
    TFile dfile(fNames[iroot].c_str(), "RECREATE");
    for (int ic = 0; ic < DIAG_NC; ic++) { hd_metht[ic]->Write(); delete hd_metht[ic]; }
    for (int i = 0; i < 2; i++) { hd_met_presel[i]->Write(); hd_met_final[i]->Write(); delete hd_met_presel[i]; delete hd_met_final[i]; }
    hd_dmet->Write(); delete hd_dmet;
    hsw.Write("SumOfWeights");
    dfile.Close();
  }
}

// ---------------------------------------------------------------------------------------------
// MET diagnostics: 2l-EW selection in the CMS cut order with emulated raw MET (see header).
void Cms_2111_06296::diagnostics(const std::vector<Jet*>& jetsAll) {
  const double C[DIAG_NC] = {1.00, 1.05, 1.10, 1.15}, UP[DIAG_NU] = {1.4, 1.6};
  for (int r = 0; r < DIAG_NREG; r++) for (int v = 0; v < DIAG_NV; v++) diagFill(r, v, 0);

  // leptons without the upper pT cut; tight flag with the same per-lepton emulation as the nominal code
  std::vector<std::pair<FinalStateObject*, bool> > lep;
  for (size_t i = 0; i < electronsLoose.size(); i++) {
    bool tight = false;
    for (size_t j = 0; j < electronsTight.size(); j++)
      if (electronsTight[j] == electronsLoose[i] or electronsTight[j]->P4().DeltaR(electronsLoose[i]->P4()) < 0.01) tight = true;
    if (tight and electronsLoose[i]->PT < 10. and rand()/double(RAND_MAX) > 0.6) tight = false;
    lep.push_back(std::make_pair(newFinalStateObject(electronsLoose[i]), tight));
  }
  for (size_t i = 0; i < muonsCombined.size(); i++) {
    double eff = rand()/double(RAND_MAX), pt = muonsCombined[i]->PT;
    bool tight = !((pt < 10. and eff > 0.70) or (pt >= 10. and pt < 20. and eff > 0.75) or (pt >= 20. and eff > 0.80));
    lep.push_back(std::make_pair(newFinalStateObject(muonsCombined[i]), tight));
  }
  if (lep.size() != 2) return;
  if (lep[1].first->PT > lep[0].first->PT) std::swap(lep[0], lep[1]);
  FinalStateObject *l1 = lep[0].first, *l2 = lep[1].first;
  bool twoTight = lep[0].second and lep[1].second;
  std::vector<FinalStateObject*> ll; ll.push_back(l1); ll.push_back(l2);

  std::vector<Jet*> jetsSig = filterPhaseSpace(jets, 25., -2.4, 2.4);
  double ht = 0.; for (size_t i = 0; i < jetsSig.size(); i++) ht += jetsSig[i]->PT;
  bool bveto = true; for (size_t i = 0; i < jetsSig.size(); i++) if (checkBTag(jetsSig[i])) bveto = false;

  double met = missingET->PT;
  double metRaw[DIAG_NC];
  for (int ic = 0; ic < DIAG_NC; ic++) {
    TVector2 m(missingET->P4().Px(), missingET->P4().Py());
    for (size_t i = 0; i < jetsAll.size(); i++)
      if (jetsAll[i]->PT > 15.) m += (1. - 1./C[ic]) * TVector2(jetsAll[i]->P4().Px(), jetsAll[i]->P4().Py());
    metRaw[ic] = m.Mod();
  }

  bool sublep = !((l2->Type == "muon" and l2->PT < 3.5) or (l2->Type == "electron" and l2->PT < 5.));
  double mll = (l1->P4() + l2->P4()).M(), pll = (l1->P4() + l2->P4()).Pt();
  bool ups = !(mll > 9. and mll < 10.5);
  bool dilepPt = !(l1->Type == "muon" and l2->Type == "muon" and pll < 3.);
  bool isr = jetsSig.size() >= 1;
  bool OS = l1->Charge * l2->Charge < 0;
  bool SF = l1->Type == l2->Type, mumu = l1->Type == "muon" and l2->Type == "muon";
  double mtata = mtautau(ll);
  bool mtt = !(mtata > 0. and mtata < 160.);
  bool mT70 = mT(l1->P4(), missingET->P4()) < 70. and mT(l2->P4(), missingET->P4()) < 70.;
  bool jpsi = !(mll > 3. and mll < 3.2);
  bool lead = !((l1->Type == "electron" and l1->PT < 5.) or (l1->Type == "muon" and l1->PT < 3.5) or l1->PT > 30.);
  bool mindR = l1->P4().DeltaR(l2->P4()) >= 0.3;
  bool trigMed = rand()/double(RAND_MAX) <= 0.95;

  if (sublep and ups and dilepPt and isr and ht >= 100.) {
    if (met > 200.) for (int ic = 0; ic < DIAG_NC; ic++) hd_metht[ic]->Fill(metRaw[ic]/ht, weight);
    hd_dmet->Fill(met - metRaw[2], weight);
  }

  for (int v = 0; v < DIAG_NV; v++) {
    int ic = v/2; double up = UP[v%2], rat = metRaw[ic]/ht;
    bool metht = rat > 2./3. and rat < up;
    int hv = (v == 1) ? 0 : (v == 4 ? 1 : -1);   // histogram variants: (1.00,1.6) nominal, (1.10,1.4)
    // ---- Med / High / Ultra ----
    for (int r = 1; r <= 3; r++) {
      int k = 2; diagFill(r, v, k);
      bool steps[] = {sublep, ups, dilepPt, isr, metht, ht >= 100.};
      bool ok = true;
      for (int s = 0; s < 6 and ok; s++) { if (!steps[s]) ok = false; else diagFill(r, v, ++k); }
      if (!ok) continue;
      if (r == 1 and hv >= 0) hd_met_presel[hv]->Fill(met, weight);
      bool fin = OS and twoTight and bveto and mtt and mT70 and SF and mll > 1. and mll < 50. and jpsi and lead and mindR;
      if (r == 1 and hv >= 0 and fin) hd_met_final[hv]->Fill(met, weight);
      bool bin = (r == 1) ? (met > 200. and met < 240.) : (r == 2 ? (met > 240. and met < 290.) : met > 290.);
      bool steps2[] = {bin, r == 1 ? trigMed : true, OS, twoTight, bveto, mtt, mT70, SF, mll > 1. and mll < 50., jpsi, lead, mindR};
      for (int s = 0; s < 12; s++) { if (!steps2[s]) break; diagFill(r, v, ++k); }
    }
    // ---- Low ----
    {
      int k = 2; diagFill(0, v, k);
      bool steps[] = {sublep, mll > 4. and mll < 50., ups, dilepPt, isr, metht, ht >= 100.,
                      met > 125. and met < 200. and metRaw[ic] > 125., mumu, OS,
                      l1->PT > 5. and l1->PT < 30., twoTight, bveto, mtt, mT70, SF, mumu, l2->PT >= 5.};
      for (int s = 0; s < 18; s++) { if (!steps[s]) break; diagFill(0, v, ++k); }
    }
  }
}       

bool Cms_2111_06296::SR_3l_low(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

  double mllOSSFmin = 999999.;
  double mllSFASmax = 0.;
  bool ismuon = false;
  for ( int i = 0; i < leptonsTight.size(); i++ ) {
    for ( int j = i+1; j < leptonsTight.size(); j++ ) {
      if (leptonsTight[i]->Charge * leptonsTight[j]->Charge < 0 and leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll < mllOSSFmin) mllOSSFmin = mll;
        if (leptonsTight[i]->Type == "muon") ismuon = true; else ismuon = false;
      }
      if (leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll > mllSFASmax) mllSFASmax = mll;
      }
    }
  }


  double ht=0.;
  for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
  for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;

  //if (rand()/double(RAND_MAX) > 0.7) return false; //educated guess for dimu trigger efficiency

  double met = missingET->PT;
  double mll = mllOSSFmin;
  if ( mllOSSFmin < 4. or mllOSSFmin > 50. or mllSFASmax > 60. or (mll > 9. and mll < 10.5) or (mll > 3. and mll < 3.2) or leptonsTight[0]->PT > 30. or leptonsTight[2]->PT < 5. or ht < 100. or !ismuon or met > 200. or met < 125. ) return false;

  countCutflowEvent("3llow_SR");
  if (mll > 4. and mll <  10.) {
    countSignalEvent("3l_low_04");
    countControlEvent("sos_3l_sr_low_"+year+"_0");
  }
  if (mll > 10. and mll <  20.) {
    countSignalEvent("3l_low_10");
    countControlEvent("sos_3l_sr_low_"+year+"_1");
  }
  if (mll > 20. and mll <  30.) {
    countSignalEvent("3l_low_20");
    countControlEvent("sos_3l_sr_low_"+year+"_2");
  }
  if (mll > 30. and mll <  50.) {
    countSignalEvent("3l_low_30");
    countControlEvent("sos_3l_sr_low_"+year+"_3");
  }

  return true;

}

bool Cms_2111_06296::SR_3l_med(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

  double mllOSSFmin = 999999.;
  double mllSFASmax = 0.;
  for ( int i = 0; i < leptonsTight.size(); i++ ) {
    for ( int j = i+1; j < leptonsTight.size(); j++ ) {
      if (leptonsTight[i]->P4().DeltaR(leptonsTight[j]->P4()) < 0.3) return false;
      if (leptonsTight[i]->Charge * leptonsTight[j]->Charge < 0 and leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll < mllOSSFmin) mllOSSFmin = mll;
      }
      if (leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll > mllSFASmax) mllSFASmax = mll;
      }
    }
  }


  double ht=0.;
  for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
  for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;

  for ( int i = 0; i < leptonsTight.size(); i++ ) {
    if (leptonsTight[i]->PT < 3.5 and leptonsTight[i]->Type == "muon" ) return false;
    if (leptonsTight[i]->PT < 5. and leptonsTight[i]->Type == "electron" ) return false;
  }

  double met = missingET->PT;
  double mll = mllOSSFmin;
  if ( mllOSSFmin < 1. or mllOSSFmin > 50. or (mll > 9. and mll < 10.5) or (mll > 3. and mll < 3.2) or leptonsTight[0]->PT > 30. or ht < 100. or met < 200. ) return false;

  countCutflowEvent("3lmed_SR");

  if (mll > 1. and mll <  4.) {
    countSignalEvent("3l_med_01");
    countControlEvent("sos_3l_sr_med_"+year+"_0");
  }
  if (mll > 4. and mll <  10.) {
    countSignalEvent("3l_med_04");
    countControlEvent("sos_3l_sr_med_"+year+"_1");
  }
  if (mll > 10. and mll <  20.) {
    countSignalEvent("3l_med_10");
    countControlEvent("sos_3l_sr_med_"+year+"_2");
  }
  if (mll > 20. and mll <  30.) {
    countSignalEvent("3l_med_20");
    countControlEvent("sos_3l_sr_med_"+year+"_3");
  }
  if (mll > 30. and mll <  50.) {
    countSignalEvent("3l_med_30");
    countControlEvent("sos_3l_sr_med_"+year+"_4");
  }
  return true;

}


bool Cms_2111_06296::SR_2l_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

    countCutflowEvent("2llow_02_dilep");
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    countCutflowEvent("2llow_03_subleppt"); 
    
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 4. or mll > 50. ) return false;
    countCutflowEvent("2llow_04_mll");
    
    if ( (mll > 9. and mll < 10.5) ) return false; //veto J/psi and Upsilon
    countCutflowEvent("2llow_05_Ups_veto");
    
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    countCutflowEvent("2llow_06_dilepPt"); //unclear if it's just for muons or any leptons
    
    if ( jetsSignal.size() < 1 ) return false;  
    countCutflowEvent("2llow_07_ISRjet");
    
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    countCutflowEvent("2llow_08_METoverHT");
    
    if ( ht < 100. ) return false;
    
    countCutflowEvent("2llow_09_minHT");
    
    if ( met > 200. or met < 125. ) return false;
    countCutflowEvent("2llow_10_MET");
    //if (rand()/double(RAND_MAX + 1.) > 0.7) return false; //educated guess for dimu trigger efficiency
    //double ptrig = 0.4 + 0.5/75.*(met-125.); // some approx of fig.5 in 1903.06078; trigger efficiency for met
    //eventually it seems only muon trigger is used
    //if (rand()/double(RAND_MAX) > ptrig) return false;
    
    if (leptons[0]->Type != "muon" or leptons[1]->Type != "muon") return false; 
    countCutflowEvent("2llow_11_METtrigger");
    
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    countCutflowEvent("2llow_12_OS");
    
    if (leptons[0]->PT < 5. or leptons[0]->PT > 30.) return false;
    countCutflowEvent("2llow_13_leadlepPT");
    
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    countCutflowEvent("2llow_14_twoTight");
    
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    countCutflowEvent("2llow_15_bveto");
    
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    countCutflowEvent("2llow_16_mtautau");
    
    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    countCutflowEvent("2llow_17_mT");
    
    countCutflowEvent("2llow_18_SF");
    countCutflowEvent("2llow_19_mm");
    
    if (leptons[1]->PT < 5.) return false;
    countCutflowEvent("2llow_20_pt5sublep");

    if (mll > 4. and mll <  10.) {
      countSignalEvent("2l_low_04");
      countControlEvent("sos_2los_sr_low_"+year+"_0");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("2l_low_10");
      countControlEvent("sos_2los_sr_low_"+year+"_1");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("2l_low_20");
      countControlEvent("sos_2los_sr_low_"+year+"_2");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("2l_low_30");
      countControlEvent("sos_2los_sr_low_"+year+"_3");
    }
    return true;

}

bool Cms_2111_06296::SR_2l_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

    countCutflowEvent("2lmed_02_dilep");
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    countCutflowEvent("2lmed_03_subleppt"); 
    
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( (mll > 9. and mll < 10.5) ) return false; //veto J/psi and Upsilon
    countCutflowEvent("2lmed_04_Ups_veto");

    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if ( leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    countCutflowEvent("2lmed_05_dilepPt"); //unclear if it's just for muons or any leptons
    
    if ( jetsSignal.size() < 1 ) return false;  
    countCutflowEvent("2lmed_06_ISRjet");

    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    countCutflowEvent("2lmed_07_METoverHT");

    if ( ht < 100. ) return false;
    countCutflowEvent("2lmed_08_minHT");

    if ( met < 200. or met > 240. ) return false;
    countCutflowEvent("2lmed_09_MET");
    
    if (rand()/double(RAND_MAX) > 0.95) return false; //efficency correction
    countCutflowEvent("2lmed_10_METtrigger");
    
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    countCutflowEvent("2lmed_11_OS");
    
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    countCutflowEvent("2lmed_12_twoTight");

    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    countCutflowEvent("2lmed_13_bveto");

    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    countCutflowEvent("2lmed_14_mtautau");

    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    countCutflowEvent("2lmed_15_mT");

    if (leptons[0]->Type != leptons[1]->Type) return false;
    countCutflowEvent("2lmed_16_SF");

    if ( mll < 1. or mll > 50. ) return false;
    countCutflowEvent("2lmed_17_mll");
    
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi
    countCutflowEvent("2lmed_18_Jpsi_veto");
    
    if ((leptons[0]->Type == "electron" and leptons[0]->PT < 5.) or (leptons[0]->Type == "muon" and leptons[0]->PT < 3.5) or leptons[0]->PT > 30.) return false;
    countCutflowEvent("2lmed_19_leadlepPT");
    
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    countCutflowEvent("2lmed_20_mindR");

    if (mll > 1. and mll <  4.) {
      countSignalEvent("2l_med_01");
      countControlEvent("sos_2los_sr_med_"+year+"_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("2l_med_04");
      countControlEvent("sos_2los_sr_med_"+year+"_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("2l_med_10");
      countControlEvent("sos_2los_sr_med_"+year+"_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("2l_med_20");
      countControlEvent("sos_2los_sr_med_"+year+"_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("2l_med_30");
      countControlEvent("sos_2los_sr_med_"+year+"_4");
    }
    return true;

}

bool Cms_2111_06296::SR_2l_high(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

    countCutflowEvent("2lhigh_02_dilep");
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    countCutflowEvent("2lhigh_03_subleppt"); 
    
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( (mll > 9. and mll < 10.5) ) return false; //veto J/psi and Upsilon
    countCutflowEvent("2lhigh_04_Ups_veto");

    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if ( leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    countCutflowEvent("2lhigh_05_dilepPt"); //unclear if it's just for muons or any leptons
    
    if ( jetsSignal.size() < 1 ) return false;  
    countCutflowEvent("2lhigh_06_ISRjet");

    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    countCutflowEvent("2lhigh_07_METoverHT");

    if ( ht < 100. ) return false;
    countCutflowEvent("2lhigh_08_minHT");

    if ( met < 240. or met > 290. ) return false;
    countCutflowEvent("2lhigh_09_MET");
    
    if (rand()/double(RAND_MAX) > 1.) return false; //efficency correction
    countCutflowEvent("2lhigh_10_METtrigger");
    
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    countCutflowEvent("2lhigh_11_OS");
    
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    countCutflowEvent("2lhigh_12_twoTight");

    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    countCutflowEvent("2lhigh_13_bveto");

    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    countCutflowEvent("2lhigh_14_mtautau");

    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    countCutflowEvent("2lhigh_15_mT");

    if (leptons[0]->Type != leptons[1]->Type) return false;
    countCutflowEvent("2lhigh_16_SF");

    if ( mll < 1. or mll > 50. ) return false;
    countCutflowEvent("2lhigh_17_mll");
    
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi
    countCutflowEvent("2lhigh_18_Jpsi_veto");
    
    if ((leptons[0]->Type == "electron" and leptons[0]->PT < 5.) or (leptons[0]->Type == "muon" and leptons[0]->PT < 3.5) or leptons[0]->PT > 30.) return false;
    countCutflowEvent("2lhigh_19_leadlepPT");
    
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    countCutflowEvent("2lhigh_20_mindR");

    if (mll > 1. and mll <  4.) {
      countSignalEvent("2l_high_01");
      countControlEvent("sos_2los_sr_high_"+year+"_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("2l_high_04");
      countControlEvent("sos_2los_sr_high_"+year+"_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("2l_high_10");
      countControlEvent("sos_2los_sr_high_"+year+"_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("2l_high_20");
      countControlEvent("sos_2los_sr_high_"+year+"_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("2l_high_30");
      countControlEvent("sos_2los_sr_high_"+year+"_4");
    }
    return true;

}

bool Cms_2111_06296::SR_2l_ultra(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

    countCutflowEvent("2lultra_02_dilep");
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    countCutflowEvent("2lultra_03_subleppt"); 
    
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( (mll > 9. and mll < 10.5) ) return false; //veto J/psi and Upsilon
    countCutflowEvent("2lultra_04_Ups_veto");

    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if ( leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    countCutflowEvent("2lultra_05_dilepPt"); //unclear if it's just for muons or any leptons
    
    if ( jetsSignal.size() < 1 ) return false;  
    countCutflowEvent("2lultra_06_ISRjet");

    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    countCutflowEvent("2lultra_07_METoverHT");

    if ( ht < 100. ) return false;
    countCutflowEvent("2lultra_08_minHT");

    if ( met < 290. ) return false;
    countCutflowEvent("2lultra_09_MET");
    
    if (rand()/double(RAND_MAX) > 1.) return false; //efficency correction
    countCutflowEvent("2lultra_10_METtrigger");
    
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    countCutflowEvent("2lultra_11_OS");
    
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    countCutflowEvent("2lultra_12_twoTight");

    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    countCutflowEvent("2lultra_13_bveto");

    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    countCutflowEvent("2lultra_14_mtautau");

    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    countCutflowEvent("2lultra_15_mT");

    if (leptons[0]->Type != leptons[1]->Type) return false;
    countCutflowEvent("2lultra_16_SF");

    if ( mll < 1. or mll > 50. ) return false;
    countCutflowEvent("2lultra_17_mll");
    
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi
    countCutflowEvent("2lultra_18_Jpsi_veto");
    
    if ((leptons[0]->Type == "electron" and leptons[0]->PT < 5.) or (leptons[0]->Type == "muon" and leptons[0]->PT < 3.5) or leptons[0]->PT > 30.) return false;
    countCutflowEvent("2lultra_19_leadlepPT");
    
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    countCutflowEvent("2lultra_20_mindR");

    if (mll > 1. and mll <  4.) {
      countSignalEvent("2l_ultra_01");
      countControlEvent("sos_2los_sr_ultra_"+year+"_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("2l_ultra_04");
      countControlEvent("sos_2los_sr_ultra_"+year+"_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("2l_ultra_10");
      countControlEvent("sos_2los_sr_ultra_"+year+"_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("2l_ultra_20");
      countControlEvent("sos_2los_sr_ultra_"+year+"_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("2l_ultra_30");
      countControlEvent("sos_2los_sr_ultra_"+year+"_4");
    }
    return true;

}

bool Cms_2111_06296::CR_2l_DY_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 4. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    if (  leptons[0]->Type != leptons[1]->Type ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met > 200. or met < 125. ) return false;
    if (leptons[0]->Type != "muon" or leptons[1]->Type != "muon") return false; 
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons[0]->PT < 5.) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    double mtata = mtautau(leptons);
    if (mtata < 0. or mtata >  160.) return false;
    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    if (leptons[1]->PT < 5.) return false;
    
    if (mll > 4. and mll <  10.) {
      countSignalEvent("sos_2los_cr_dy_low_0");
      countControlEvent("sos_2los_cr_dy_low_"+year+"_0");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("sos_2los_cr_dy_low_1");
      countControlEvent("sos_2los_cr_dy_low_"+year+"_1");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("sos_2los_cr_dy_low_2");
      countControlEvent("sos_2los_cr_dy_low_"+year+"_2");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("sos_2los_cr_dy_low_3");
      countControlEvent("sos_2los_cr_dy_low_"+year+"_3");
    }

    return true;
}

bool Cms_2111_06296::CR_2l_DY_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 1. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    if (  leptons[0]->Type != leptons[1]->Type ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met < 200.  ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    double mtata = mtautau(leptons);
    if (mtata < 0. or mtata >  160.) return false;
    double mtl1 = mT(leptons[0]->P4(), missingET->P4());
    double mtl2 = mT(leptons[1]->P4(), missingET->P4());
    if (mtl1 > 70. or mtl2 > 70.) return false;
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    
    if (mll > 1. and mll <  4.) {
      countSignalEvent("sos_2los_cr_dy_med_0");
      countControlEvent("sos_2los_cr_dy_med_"+year+"_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("sos_2los_cr_dy_med_1");
      countControlEvent("sos_2los_cr_dy_med_"+year+"_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("sos_2los_cr_dy_med_2");
      countControlEvent("sos_2los_cr_dy_med_"+year+"_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("sos_2los_cr_dy_med_3");
      countControlEvent("sos_2los_cr_dy_med_"+year+"_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("sos_2los_cr_dy_med_4");
      countControlEvent("sos_2los_cr_dy_med_"+year+"_4");
    }

    return true;
}

bool Cms_2111_06296::CR_2l_SS(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 1. or mll > 30. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met < 200.  ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge < 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    
    if (mll > 1. and mll <  4.) {
      countSignalEvent("sos_2los_cr_ss_med_0");
      countControlEvent("sos_2los_cr_ss_med_"+year+"_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("sos_2los_cr_ss_med_1");
      countControlEvent("sos_2los_cr_ss_med_"+year+"_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("sos_2los_cr_ss_med_2");
      countControlEvent("sos_2los_cr_ss_med_"+year+"_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("sos_2los_cr_ss_med_3");
      countControlEvent("sos_2los_cr_ss_med_"+year+"_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("sos_2los_cr_ss_med_4");
      countControlEvent("sos_2los_cr_ss_med_"+year+"_4");
    }

    return true;
}

bool Cms_2111_06296::SR_2l_tt_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( leptons[0]->Type != "muon" or leptons[1]->Type != "muon" ) return false;
    if (  leptons[0]->PT >  30. ) return false;
    if (  leptons[1]->PT < 5. ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 4. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  pll < 3. ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met  > 200. or met < 125. ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    //if (rand()/double(RAND_MAX + 1.) > 0.7) return false;

    countCutflowEvent("2l_tt_low_SR");
    double ptl = leptonsTight[0]->PT;
    if (ptl > 3.5 and ptl <  8.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_0");
      countSignalEvent("stop_low_03");
    }
    if (ptl > 8. and ptl <  12.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_1");
      countSignalEvent("stop_low_08");
    }
    if (ptl > 12. and ptl <  16.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_2");
      countSignalEvent("stop_low_12");
    }
    if (ptl > 16. and ptl <  20.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_3");
      countSignalEvent("stop_low_16");
    }
    if (ptl > 20. and ptl <  25.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_4");
      countSignalEvent("stop_low_20");
    }
    if (ptl > 25. and ptl <  30.) {
      countControlEvent("sos_2los_sr_col_low_" + year + "_4");
      countSignalEvent("stop_low_25");
    }

    return true;
}

bool Cms_2111_06296::SR_2l_tt_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    if (  leptons[0]->PT >  50. ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 1. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met < 200.  ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;
    
    std::string region = "dummy";
    if(met < 240.) region = "med";
    else if(met < 290.) region = "high";
    else region = "ultra";

    countCutflowEvent("2l_tt_"+region+"_SR");
    double ptl = leptonsTight[0]->PT;
    if (ptl > 3.5 and ptl <  8.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_0");
      countSignalEvent("stop_" + region + "_03");
    }
    if (ptl > 8. and ptl <  12.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_1");
      countSignalEvent("stop_" + region + "_08");
    }
    if (ptl > 12. and ptl <  16.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_2");
      countSignalEvent("stop_" + region + "_12");
    }
    if (ptl > 16. and ptl <  20.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_3");
      countSignalEvent("stop_" + region + "_16");
    }
    if (ptl > 20. and ptl <  25.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_4");
      countSignalEvent("stop_" + region + "_20");
    }
    if (ptl > 25. and ptl <  30.) {
      countControlEvent("sos_2los_sr_col_" + region + "_" + year + "_4");
      countSignalEvent("stop_" + region + "_25");
    }

    return true;
}

bool Cms_2111_06296::CR_2l_tt_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( leptons[0]->Type != "muon" or leptons[1]->Type != "muon" ) return false;
    if (  leptons[1]->PT < 5. ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 4. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  pll < 3. ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met  > 200. or met < 125. ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    bool btag = false;
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) btag = true;
    if ( !btag ) return false;
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    //if (rand()/double(RAND_MAX + 1.) > 0.7) return false;

    countCutflowEvent("2l_tt_low_CR");
    if (mll > 4. and mll <  10.) {
      countSignalEvent("sos_2los_cr_tt_low_0");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("sos_2los_cr_tt_low_1");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("sos_2los_cr_tt_low_2");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("sos_2los_cr_tt_low_3");
    }

    return true;
}

bool Cms_2111_06296::CR_2l_tt_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {
    
    if ( (leptons[1]->Type == "muon" and leptons[1]->PT < 3.5) or (leptons[1]->Type == "electron" and leptons[1]->PT < 5.) ) return false;
    double mll = (leptons[0]->P4() + leptons[1]->P4()).M();
    if ( mll < 1. or mll > 50. ) return false;
    if ( (mll > 9. and mll < 10.5) ) return false;
    if ( (mll > 3. and mll < 3.2) ) return false; //veto J/psi and Upsilon
    double pll = (leptons[0]->P4() + leptons[1]->P4()).Pt();
    if (  leptons[0]->Type == "muon" and leptons[1]->Type == "muon" and pll < 3. ) return false;
    if ( jetsSignal.size() < 1 ) return false;  
    double ht=0.;
    double met = missingET->PT;
    for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
    if ( met/ht < 0.66666 or met/ht > 1.6 ) return false;
    if ( ht < 100. ) return false;
    if ( met < 200.  ) return false;
    if ( leptons[0]->Charge * leptons[1]->Charge > 0 ) return false;
    if (leptons.size() != leptonsTight.size() ) return false; //veto events with additional leptons with pt>30
    bool btag = false;
    for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) btag = true;
    if ( !btag ) return false;
    double mtata = mtautau(leptons);
    if (mtata > 0. and mtata <  160.) return false;
    if( leptons[0]->P4().DeltaR(leptons[1]->P4()) < 0.3 ) return false;

    countCutflowEvent("2l_tt_med_CR");
    if (mll > 1. and mll <  4.) {
      countSignalEvent("sos_2los_cr_tt_med_0");
    }
    if (mll > 4. and mll <  10.) {
      countSignalEvent("sos_2los_cr_tt_med_1");
    }
    if (mll > 10. and mll <  20.) {
      countSignalEvent("sos_2los_cr_tt_med_2");
    }
    if (mll > 20. and mll <  30.) {
      countSignalEvent("sos_2los_cr_tt_med_3");
    }
    if (mll > 30. and mll <  50.) {
      countSignalEvent("sos_2los_cr_tt_med_4");
    }

    return true;
}

bool Cms_2111_06296::SRCR_WZ_low(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

  double mllOSSFmin = 999999.;
  double mllSFASmax = 0.;
  bool ismuon = false;
  for ( int i = 0; i < leptonsTight.size(); i++ ) {
    for ( int j = i+1; j < leptonsTight.size(); j++ ) {
      if (leptonsTight[i]->Charge * leptonsTight[j]->Charge < 0 and leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll < mllOSSFmin) mllOSSFmin = mll;
        if (leptonsTight[i]->Type == "muon") ismuon = true; else ismuon = false;
      }
      if (leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll > mllSFASmax) mllSFASmax = mll;
      }
    }
  }

  bool mupt = false;
  for ( int i = 0; i < leptonsTight.size(); i++ ) 
    if ( leptonsTight[i]->PT > 20. and leptonsTight[i]->Type == "muon" ) mupt = true;
  

  double ht=0.;
  for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
  for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;

  //if (rand()/double(RAND_MAX + 1.) > 0.7) return false; //educated guess for dimu trigger efficiency

  double met = missingET->PT;
  double mll = mllOSSFmin;
  if ( mllOSSFmin < 4. or mllOSSFmin > 50. or mllSFASmax > 60. or (mll > 9. and mll < 10.5) or (mll > 3. and mll < 3.2) or leptonsTight[0]->PT < 30. or leptonsTight[2]->PT < 10. or ht < 100. or !ismuon or !mupt or met > 200. or met < 125. ) return false;

  countCutflowEvent("3l_WZ_low_SR");
  if (mll > 4. and mll <  10.) {
    countSignalEvent("3l_WZ_low_04");
    countControlEvent("sos_3l_cr_wz_low_"+year+"_0");
  }
  if (mll > 10. and mll <  20.) {
    countSignalEvent("3l_WZ_low_10");
    countControlEvent("sos_3l_cr_wz_low_"+year+"_1");
  }
  if (mll > 20. and mll <  30.) {
    countSignalEvent("3l_WZ_low_20");
    countControlEvent("sos_3l_cr_wz_low_"+year+"_2");
  }
  if (mll > 30. and mll <  50.) {
    countSignalEvent("sos_3l_sr_wz_low_3");
    countControlEvent("sos_3l_cr_wz_low_"+year+"_3");
  }

  return true;

}


bool Cms_2111_06296::SRCR_WZ_med(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year) {

  double mllOSSFmin = 999999.;
  double mllSFASmax = 0.;
  for ( int i = 0; i < leptonsTight.size(); i++ ) {
    for ( int j = i+1; j < leptonsTight.size(); j++ ) {
      if (leptonsTight[i]->P4().DeltaR(leptonsTight[j]->P4()) < 0.3) return false;
      if (leptonsTight[i]->Charge * leptonsTight[j]->Charge < 0 and leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll < mllOSSFmin) mllOSSFmin = mll;
      }
      if (leptonsTight[i]->Type == leptonsTight[j]->Type ) {
        double mll = (leptonsTight[i]->P4() + leptonsTight[j]->P4()).M();
        if (mll > mllSFASmax) mllSFASmax = mll;
      }
    }
  }


  double ht=0.;
  for(int i=0; i<jetsSignal.size(); i++) ht += jetsSignal[i]->PT;
  for(int i=0; i<jetsSignal.size(); i++) if ( checkBTag(jetsSignal[i]) ) return false;

  bool mupt = false;
  for ( int i = 0; i < leptonsTight.size(); i++ ) 
    if ( leptonsTight[i]->PT > 20. and leptonsTight[i]->Type == "muon" ) mupt = true;

  if ( leptonsTight[1]->Type == "muon" and leptonsTight[1]->PT < 10. ) return false;
  if ( leptonsTight[1]->Type == "electron" and leptonsTight[1]->PT < 15. ) return false;
  if ( leptonsTight[2]->Type == "muon" and leptonsTight[2]->PT < 10. ) return false;
  if ( leptonsTight[2]->Type == "electron" and leptonsTight[2]->PT < 15. ) return false;

  double met = missingET->PT;
  double mll = mllOSSFmin;
  if ( mllOSSFmin < 1. or mllOSSFmin > 50. or (mll > 9. and mll < 10.5) or (mll > 3. and mll < 3.2) or leptonsTight[0]->PT < 30. or ht < 100. or met < 200. or !mupt ) return false;

  countCutflowEvent("3l_WZ_med_SR");

  if (mll > 1. and mll <  4.) {
    countSignalEvent("3l_WZ_med_01");
    countControlEvent("sos_3l_cr_wz_med_"+year+"_0");
  }
  if (mll > 4. and mll <  10.) {
    countSignalEvent("3l_WZ_med_04");
    countControlEvent("sos_3l_cr_wz_med_"+year+"_1");
  }
  if (mll > 10. and mll <  20.) {
    countSignalEvent("3l_WZ_med_10");
    countControlEvent("sos_3l_cr_wz_med_"+year+"_2");
  }
  if (mll > 20. and mll <  30.) {
    countSignalEvent("3l_WZ_med_20");
    countControlEvent("sos_3l_cr_wz_med_"+year+"_3");
  }
  if (mll > 30. and mll <  50.) {
    countSignalEvent("sos_3l_cr_wz_med_4");
    countControlEvent("sos_3l_cr_wz_med_"+year+"_4");
  }
  return true;

}

double Cms_2111_06296::mtautau(std::vector<FinalStateObject*> leptons) {
  
  TVector3 p1(leptons[0]->P4().Px(), leptons[0]->P4().Py(), 0.);
  TVector3 p2(leptons[1]->P4().Px(), leptons[1]->P4().Py(), 0.);
  TVector3 pmiss(missingET->P4().Px(), missingET->P4().Py(), 0.);

  double a11 =  p1.Dot(p1);
  double a12 =  p1.Dot(p2);
  double a22 =  p2.Dot(p2);
  double b1 =  p1.Dot(pmiss);
  double b2 =  p2.Dot(pmiss);
  double det = a11*a22 - a12*a12;
  if (det != 0.) {
    double x1 = (a22*b1 - a12*b2)/det;
    double x2 = (a11*b2 - a12*b1)/det;
    double mtautau2 = 2.*leptons[0]->P4().Dot(leptons[1]->P4())*(1+x1)*(1+x2);
    if (mtautau2 > 0.) return sqrt(mtautau2);
    else return -sqrt(-mtautau2);
  }
  else return 0.;
}
