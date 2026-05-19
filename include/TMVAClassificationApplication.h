#pragma once

#include <RtypesCore.h>
#include <qtmetamacros.h>
#include <map>
#include "TString.h"
#include "TFile.h"
#include "TTree.h"
#include "TMVA/Reader.h"
#include "TH1F.h"
#include "qobject.h"

struct TMVAppSignal
{
    int iProgress;
    std::string sMessage;
};

class TMVAClassificationApplication : public QObject
{
Q_OBJECT

public:
    TMVAClassificationApplication();
    ~TMVAClassificationApplication();

    // Define MVA methods to be trained + tested
    void SetMethods( TString myMethodList = "");

    void SetTestFileName(TString testFileName, TString treeName = "Features");
    void SetBackgroundFileName(TString backgroundFileName);
    void SetSignalFileName(TString signalFileName);
    void SetThreshold(Double_t threshold);

    void StartTMVAClassificationApplication();

signals:
    void SignalTMVApp(const TMVAppSignal& signal);

private:
    // Create a set of variables and declare them to the reader
    void ReaderVariable();

    // Book the MVA methods
    void BookMethods();

    // Book output histograms
    void BookOutputHistograms();

    // Event loop
    void EventLoop();

    // Get efficiency for cuts classifier
    void GetEfficiencyForCutsClassifier();

    // Write histograms
    void WriteHistograms();

    // Default MVA methods to be trained + tested
    std::map<std::string, int> Use;

    TFile* fTest = nullptr;
    TTree* tTest = nullptr;

    // Data folder
    TString sDataFolder = "./";
    TString sBackgroundFileName = "", sSignalFileName = "", sTestFileName = "";
    TString sTrainFilePair = "";

    // Create the Reader object
    TMVA::Reader *reader = nullptr;

    Double_t dClassifier = 0.0;
    Double_t dThreshold = 0.0;

    // Create a set of variables and declare them to the reader
    Int_t iEnergyOfEvent = 0;
    Int_t iXHitCounts = 0, iYHitCounts = 0;
    Float_t fXYHitCounts = 0;   // vector sum of iXHitCounts and iYHitCounts
    Int_t iHitCountDiff = 0;    // difference between iXHitCounts and iYHitCounts
    Int_t iTimeDiff = 0;      // difference between the time of the first hit and the time of the last hit
    Int_t iXStartPos = 0, iYStartPos = 0; // the position of the first hit
    Float_t fRatio = 0;
    Float_t fIncidentAngle = 0;
    Float_t fXRho = 0, fYRho = 0;
    Float_t fXTrackLength = 0, fYTrackLength = 0;
    Float_t fdEdx = 0;
    Float_t fXStartPosMC = 0, fYStartPosMC = 0, fZStartPosMC = 0;
    Float_t fKineticEnergyStartMC = 0;
    // Float_t type data
    Float_t fEnergyOfEvent = 0;
    Float_t fXHitCounts = 0, fYHitCounts = 0;
    Float_t fHitCountDiff = 0;
    Float_t fTimeDiff = 0;
    Float_t fXStartPos = 0, fYStartPos = 0;

    // Book output histograms
    UInt_t nbin = 100;
    TH1F *histLk = nullptr;
    TH1F *histLkD = nullptr;
    TH1F *histLkPCA = nullptr;
    TH1F *histLkKDE = nullptr;
    TH1F *histLkMIX = nullptr;
    TH1F *histPD = nullptr;
    TH1F *histPDD = nullptr;
    TH1F *histPDPCA = nullptr;
    TH1F *histPDEFoam = nullptr;
    TH1F *histPDEFoamErr = nullptr;
    TH1F *histPDEFoamSig = nullptr;
    TH1F *histKNN = nullptr;
    TH1F *histHm = nullptr;
    TH1F *histFi = nullptr;
    TH1F *histFiG = nullptr;
    TH1F *histFiB = nullptr;
    TH1F *histLD = nullptr;
    TH1F *histNn = nullptr;
    TH1F *histNnbfgs = nullptr;
    TH1F *histNnbnn = nullptr;
    TH1F *histNnC = nullptr;
    TH1F *histNnT = nullptr;
    TH1F *histBdt = nullptr;
    TH1F *histBdtG = nullptr;
    TH1F *histBdtB = nullptr;
    TH1F *histBdtD = nullptr;
    TH1F *histBdtF = nullptr;
    TH1F *histRf = nullptr;
    TH1F *histSVMG = nullptr;
    TH1F *histSVMP = nullptr;
    TH1F *histSVML = nullptr;
    TH1F *histFDAMT = nullptr;
    TH1F *histFDAGA = nullptr;
    TH1F *histCat = nullptr;
    TH1F *histPBdt = nullptr;
    TH1F *histDnnGpu = nullptr;
    TH1F *histDnnCpu = nullptr;
    TH1F *probHistFi = nullptr, *rarityHistFi = nullptr;


    // Efficiency calculator for cut method
    Int_t    nSelCutsGA = 0;
    Double_t effS       = 0.0;

    std::vector<Float_t> vecVar = {}; // vector for EvaluateMVA tests

};