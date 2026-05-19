#pragma once

#include <map>
#include <string>

#include "TString.h"
#include "TFile.h"
#include "TTree.h"
#include "TMVA/Factory.h"
#include "TMVA/DataLoader.h"
#include "qobject.h"

struct TMVACSignal
{
    int iProgress;
    std::string sMessage;
};

class TMVAClassification : public QObject
{
Q_OBJECT

public:
    TMVAClassification();
    ~TMVAClassification();

    // Read training and test data
    void SetSignalFileName(TString signalFileName, TString treeName = "Features");
    void SetBackgroundFileName(TString backgroundFileName, TString treeName = "Features");

    void SetBackgroundNumber(Int_t nBkg);
    void SetSignalNumber(Int_t nSig);

    // Define MVA methods to be trained + tested
    void SetMethods( TString myMethodList = "");
    
    void StartTMVAClassification();

signals:
    void SignalTMVAC(const TMVACSignal& signal);

private:
    // Load variables from the tree
    void LoadData();

    // Book the MVA methods
    void BookMethods();

    // Move dataset
    void CopyDataSet(const std::string& sourcePath, const std::string& destinationPath);

    // Default MVA methods to be trained + tested
    std::map<std::string, int> Use;

    // training and test data
    TString sSignalFileName = "", sBackgroundFileName = "";
    TFile *fSignal = nullptr, *fBackground = nullptr;
    TTree *tSignal = nullptr, *tBackground = nullptr;

    // Create a ROOT output file where TMVA will store ntuples, histograms, etc.
    TString sDataFolder = "./";
    TString sOutfileName = "" ;
    //TString sOutFName = "";
    TFile* fOutput = nullptr;

    // Number of events for signal and background
    Int_t iNSig = 0, iNBkg = 0;

    // Create the factory object. Later you can choose the methods
    // whose performance you'd like to investigate. The factory is
    // the only TMVA object you have to interact with
    //
    // The first argument is the base of the name of all the
    // weightfiles in the directory weight/
    //
    // The second argument is the output file for the training results
    // All TMVA output can be suppressed by removing the "!" (not) in
    // front of the "Silent" argument in the option string
    TMVA::Factory *factory = nullptr;
    TMVA::DataLoader *dataloader = nullptr;

    // Apply additional cuts on the signal and background samples (can be different)
    TCut mycuts = ""; // for example: TCut mycuts = "abs(var1)<0.5 && abs(var2-0.5)<1";
    TCut mycutb = ""; // for example: TCut mycutb = "abs(var1)<0.5";
};