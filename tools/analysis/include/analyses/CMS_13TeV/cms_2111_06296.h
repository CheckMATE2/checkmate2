#ifndef CMS_2111_06296_H_
#define CMS_2111_06296_H_
// AUTHOR: kr
//  EMAIL: krolb@fuw.edu.pl
#include "AnalysisBase.h"
#include <TFile.h>
#include <TH1D.h>
#include <TVector2.h>
#include <cstdlib>

class Cms_2111_06296 : public AnalysisBase {
  public:
    Cms_2111_06296() : AnalysisBase()  {}               
    ~Cms_2111_06296() {}
  
    void initialize();
    void analyze();        
    void finalize();

  private:

    bool SR_2l_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_2l_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_2l_high(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_2l_ultra(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_3l_low(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_3l_med(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_2l_tt_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SR_2l_tt_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );

    bool SRCR_WZ_low(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool SRCR_WZ_med(std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );

    bool CR_2l_DY_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool CR_2l_DY_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool CR_2l_SS(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year);
    bool CR_2l_tt_med(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );
    bool CR_2l_tt_low(std::vector<FinalStateObject*> leptons, std::vector<FinalStateObject*> leptonsTight, std::vector<Jet*> jetsSignal, std::string year );

    double mtautau(std::vector<FinalStateObject*> leptons);

    // control histograms (filled right after lepton selection, 2 SFOS leptons)
    TH1D* h_mll_SFOS;
    TH1D* h_mtautau;
    double sumW_all;   // sum of all event weights (AnalysisBase::sumOfWeights is private)

    // ---- MET diagnostics (only active if the environment variable CMS2111_DIAG is set) ----
    // 2l-EW selection in the CMS cut order (pT(l1)<30 and OS applied late) with emulated raw MET
    // (jet response 1/c, c = DIAG_C[ic]) in the MET/HT cut and the Low-MET raw-MET cut, and MET/HT
    // upper bound DIAG_UP[iu]. Variant index v = 2*ic + iu. Does not touch signal-region counting.
    static const int DIAG_NC = 4, DIAG_NU = 2, DIAG_NV = 8, DIAG_NCUT = 21, DIAG_NREG = 4;
    bool diagOn;
    double dcf[DIAG_NREG][DIAG_NV][DIAG_NCUT], dcf2[DIAG_NREG][DIAG_NV][DIAG_NCUT];
    TH1D *hd_metht[DIAG_NC], *hd_met_presel[2], *hd_met_final[2], *hd_dmet;
    void diagnostics(const std::vector<Jet*>& jetsAll);
    void diagFill(int reg, int v, int k) { dcf[reg][v][k] += weight; dcf2[reg][v][k] += weight*weight; }
};

#endif
