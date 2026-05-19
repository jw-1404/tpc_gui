#include "TMVAClassificationApplication.h"

#include <RtypesCore.h>
#include <TString.h>
#include <TStyle.h>
#include <TSystem.h>
#include <filesystem>
#include "TStopwatch.h"

#include "TMVA/Tools.h"
#include "TMVA/MethodCuts.h"


TMVAClassificationApplication::TMVAClassificationApplication()
{
    // This loads the library
    TMVA::Tools::Instance();

    SetMethods();

    std::cout << std::endl;
    std::cout << "==> Start TMVAClassificationApplication" << std::endl;
}

TMVAClassificationApplication::~TMVAClassificationApplication()
{
}

void TMVAClassificationApplication::StartTMVAClassificationApplication()
{
    emit SignalTMVApp({0, "<== Start TMVAClassificationApplication"});
    if (fTest == nullptr) {
        std::cout << "The test file is not set" << std::endl;
        emit SignalTMVApp({0, "<== The test file is not set"});
        return;
    }

    emit SignalTMVApp({10, "<== ReaderVariable"});
    ReaderVariable();

    emit SignalTMVApp({20, "<== BookMethods"});
    BookMethods();

    emit SignalTMVApp({30, "<== BookOutputHistograms"});
    BookOutputHistograms();

    emit SignalTMVApp({80, "<== EventLoop"});
    EventLoop();

    emit SignalTMVApp({90, "<== GetEfficiencyForCutsClassifier"});
    GetEfficiencyForCutsClassifier();

    emit SignalTMVApp({100, "<== WriteHistograms"});
    WriteHistograms();
}

void TMVAClassificationApplication::ReaderVariable()
{
    std::cout << "--- TMVAClassificationApplication    : ReaderVariable" << std::endl;
    // Create the Reader object
    reader = new TMVA::Reader( "!Color:!Silent" );
    // Create a set of variables and declare them to the reader
    // - the variable names MUST corresponds in name and type to those given in the weight file(s) used
    reader->AddVariable("EnergyOfEvent", &fEnergyOfEvent);
    reader->AddVariable("XHitCounts", &fXHitCounts);
    reader->AddVariable("YHitCounts", &fYHitCounts);
    //reader->AddVariable("XYHitCounts", &fXYHitCounts);
    //reader->AddVariable("HitCountDiff", &iHitCountDiff);
    reader->AddVariable("TimeDiff", &fTimeDiff);
    reader->AddVariable("XStartPos", &fXStartPos);
    reader->AddVariable("YStartPos", &fYStartPos);
    reader->AddVariable("Ratio", &fRatio);
    reader->AddVariable("IncidentAngle", &fIncidentAngle);
    reader->AddVariable("XRho", &fXRho);
    reader->AddVariable("YRho", &fYRho);
    reader->AddVariable("XTrackLength", &fXTrackLength);
    reader->AddVariable("YTrackLength", &fYTrackLength);
    reader->AddVariable("dEdx", &fdEdx);
    //reader->AddVariable("XStartPosMC", "XStartPosMC", " ", 'F');
    //reader->AddVariable("YStartPosMC", "YStartPosMC", " ", 'F');
    //reader->AddVariable("ZStartPosMC", "ZStartPosMC", " ", 'F');
    //reader->AddVariable("KineticEnergyStartMC", "KineticEnergyStartMC", " " , 'F');
}

void TMVAClassificationApplication::BookMethods()
{
    std::cout << "--- TMVAClassificationApplication    : BookMethods" << std::endl;
    // Book the MVA methods
    TString dir    = sDataFolder + sTrainFilePair + "_dataset/weights/";
    TString prefix = "TMVAClassification";
    
    // Book method(s)
    for (std::map<std::string,int>::iterator it = Use.begin(); it != Use.end(); it++) {
        if (it->second) {
            TString methodName = TString(it->first) + TString(" method");
            TString weightfile = dir + prefix + TString("_") + TString(it->first) + TString(".weights.xml");
            reader->BookMVA( methodName, weightfile );
        }
    }
}

void TMVAClassificationApplication::BookOutputHistograms()
{
    std::cout << "--- TMVAClassificationApplication    : BookOutputHistograms" << std::endl;
    if (Use["Likelihood"])    histLk      = new TH1F( "MVA_Likelihood",    "MVA_Likelihood",    nbin, -1,       1 );
    if (Use["LikelihoodD"])   histLkD     = new TH1F( "MVA_LikelihoodD",   "MVA_LikelihoodD",   nbin, -1,       0.9999 );
    if (Use["LikelihoodPCA"]) histLkPCA   = new TH1F( "MVA_LikelihoodPCA", "MVA_LikelihoodPCA", nbin, -1,       1 );
    if (Use["LikelihoodKDE"]) histLkKDE   = new TH1F( "MVA_LikelihoodKDE", "MVA_LikelihoodKDE", nbin, -0.00001, 0.99999 );
    if (Use["LikelihoodMIX"]) histLkMIX   = new TH1F( "MVA_LikelihoodMIX", "MVA_LikelihoodMIX", nbin, 0,        1 );
    if (Use["PDERS"])         histPD      = new TH1F( "MVA_PDERS",         "MVA_PDERS",         nbin, 0,        1 );
    if (Use["PDERSD"])        histPDD     = new TH1F( "MVA_PDERSD",        "MVA_PDERSD",        nbin, 0,        1 );
    if (Use["PDERSPCA"])      histPDPCA   = new TH1F( "MVA_PDERSPCA",      "MVA_PDERSPCA",      nbin, 0,        1 );
    if (Use["KNN"])           histKNN     = new TH1F( "MVA_KNN",           "MVA_KNN",           nbin, 0,        1 );
    if (Use["HMatrix"])       histHm      = new TH1F( "MVA_HMatrix",       "MVA_HMatrix",       nbin, -0.95,    1.55 );
    if (Use["Fisher"])        histFi      = new TH1F( "MVA_Fisher",        "MVA_Fisher",        nbin, -4,       4 );
    if (Use["FisherG"])       histFiG     = new TH1F( "MVA_FisherG",       "MVA_FisherG",       nbin, -1,       1 );
    if (Use["BoostedFisher"]) histFiB     = new TH1F( "MVA_BoostedFisher", "MVA_BoostedFisher", nbin, -2,       2 );
    if (Use["LD"])            histLD      = new TH1F( "MVA_LD",            "MVA_LD",            nbin, -2,       2 );
    if (Use["MLP"])           histNn      = new TH1F( "MVA_MLP",           "MVA_MLP",           nbin, -1.25,    1.5 );
    if (Use["MLPBFGS"])       histNnbfgs  = new TH1F( "MVA_MLPBFGS",       "MVA_MLPBFGS",       nbin, -1.25,    1.5 );
    if (Use["MLPBNN"])        histNnbnn   = new TH1F( "MVA_MLPBNN",        "MVA_MLPBNN",        nbin, -1.25,    1.5 );
    if (Use["CFMlpANN"])      histNnC     = new TH1F( "MVA_CFMlpANN",      "MVA_CFMlpANN",      nbin, 0,        1 );
    if (Use["TMlpANN"])       histNnT     = new TH1F( "MVA_TMlpANN",       "MVA_TMlpANN",       nbin, -1.3,     1.3 );
    if (Use["DNN_GPU"])       histDnnGpu  = new TH1F( "MVA_DNN_GPU",       "MVA_DNN_GPU",       nbin, -0.1,     1.1);
    if (Use["DNN_CPU"])       histDnnCpu  = new TH1F( "MVA_DNN_CPU",       "MVA_DNN_CPU",       nbin, -0.1,     1.1);
    if (Use["BDT"])           histBdt     = new TH1F( "MVA_BDT",           "MVA_BDT",           nbin, -0.8,     0.8 );
    if (Use["BDTG"])          histBdtG    = new TH1F( "MVA_BDTG",          "MVA_BDTG",          nbin, -1.0,     1.0 );
    if (Use["BDTB"])          histBdtB    = new TH1F( "MVA_BDTB",          "MVA_BDTB",          nbin, -1.0,     1.0 );
    if (Use["BDTD"])          histBdtD    = new TH1F( "MVA_BDTD",          "MVA_BDTD",          nbin, -0.8,     0.8 );
    if (Use["BDTF"])          histBdtF    = new TH1F( "MVA_BDTF",          "MVA_BDTF",          nbin, -1.0,     1.0 );
    if (Use["RuleFit"])       histRf      = new TH1F( "MVA_RuleFit",       "MVA_RuleFit",       nbin, -2.0,     2.0 );
    if (Use["SVM_Gauss"])     histSVMG    = new TH1F( "MVA_SVM_Gauss",     "MVA_SVM_Gauss",     nbin, 0.0,      1.0 );
    if (Use["SVM_Poly"])      histSVMP    = new TH1F( "MVA_SVM_Poly",      "MVA_SVM_Poly",      nbin, 0.0,      1.0 );
    if (Use["SVM_Lin"])       histSVML    = new TH1F( "MVA_SVM_Lin",       "MVA_SVM_Lin",       nbin, 0.0,      1.0 );
    if (Use["FDA_MT"])        histFDAMT   = new TH1F( "MVA_FDA_MT",        "MVA_FDA_MT",        nbin, -2.0,     3.0 );
    if (Use["FDA_GA"])        histFDAGA   = new TH1F( "MVA_FDA_GA",        "MVA_FDA_GA",        nbin, -2.0,     3.0 );
    if (Use["Category"])      histCat     = new TH1F( "MVA_Category",      "MVA_Category",      nbin, -2.,      2. );
    if (Use["Plugin"])        histPBdt    = new TH1F( "MVA_PBDT",          "MVA_BDT",           nbin, -0.8,     0.8 );

    // PDEFoam also returns per-event error, fill in histogram, and also fill significance
    if (Use["PDEFoam"]) {
        histPDEFoam    = new TH1F( "MVA_PDEFoam",       "MVA_PDEFoam",              nbin,  0, 1 );
        histPDEFoamErr = new TH1F( "MVA_PDEFoamErr",    "MVA_PDEFoam error",        nbin,  0, 1 );
        histPDEFoamSig = new TH1F( "MVA_PDEFoamSig",    "MVA_PDEFoam significance", nbin,  0, 10 );
    }

    // Book example histogram for probability (the other methods are done similarly)
    if (Use["Fisher"]) {
        probHistFi   = new TH1F( "MVA_Fisher_Proba",  "MVA_Fisher_Proba",  nbin, 0, 1 );
        rarityHistFi = new TH1F( "MVA_Fisher_Rarity", "MVA_Fisher_Rarity", nbin, 0, 1 );
    }
}

void TMVAClassificationApplication::SetMethods( TString myMethodList )
{
    std::cout << "--- TMVAClassificationApplication    : SetMethods" << std::endl;
    // Cut optimisation
    Use["Cuts"]            = 0;
    Use["CutsD"]           = 0;
    Use["CutsPCA"]         = 0;
    Use["CutsGA"]          = 0;
    Use["CutsSA"]          = 0;
    //
    // 1-dimensional likelihood ("naive Bayes estimator")
    Use["Likelihood"]      = 0;
    Use["LikelihoodD"]     = 0; // the "D" extension indicates decorrelated input variables (see option strings)
    Use["LikelihoodPCA"]   = 0; // the "PCA" extension indicates PCA-transformed input variables (see option strings)
    Use["LikelihoodKDE"]   = 0;
    Use["LikelihoodMIX"]   = 0;
    //
    // Mutidimensional likelihood and Nearest-Neighbour methods
    Use["PDERS"]           = 0;
    Use["PDERSD"]          = 0;
    Use["PDERSPCA"]        = 0;
    Use["PDEFoam"]         = 0;
    Use["PDEFoamBoost"]    = 0; // uses generalised MVA method boosting
    Use["KNN"]             = 0; // k-nearest neighbour method
    //
    // Linear Discriminant Analysis
    Use["LD"]              = 0; // Linear Discriminant identical to Fisher
    Use["Fisher"]          = 0;
    Use["FisherG"]         = 0;
    Use["BoostedFisher"]   = 0; // uses generalised MVA method boosting
    Use["HMatrix"]         = 0;
    //
    // Function Discriminant analysis
    Use["FDA_GA"]          = 0; // minimisation of user-defined function using Genetics Algorithm
    Use["FDA_SA"]          = 0;
    Use["FDA_MC"]          = 0;
    Use["FDA_MT"]          = 0;
    Use["FDA_GAMT"]        = 0;
    Use["FDA_MCMT"]        = 0;
    //
    // Neural Networks (all are feed-forward Multilayer Perceptrons)
    Use["MLP"]             = 0; // Recommended ANN
    Use["MLPBFGS"]         = 0; // Recommended ANN with optional training method
    Use["MLPBNN"]          = 0; // Recommended ANN with BFGS training method and bayesian regulator
    Use["CFMlpANN"]        = 0; // Depreciated ANN from ALEPH
    Use["TMlpANN"]         = 0; // ROOT's own ANN
    Use["DNN_CPU"] = 0;         // CUDA-accelerated DNN training.
    Use["DNN_GPU"] = 0;         // Multi-core accelerated DNN.
    //
    // Support Vector Machine
    Use["SVM"]             = 0;
    //
    // Boosted Decision Trees
    Use["BDT"]             = 1; // uses Adaptive Boost
    Use["BDTG"]            = 0; // uses Gradient Boost
    Use["BDTB"]            = 0; // uses Bagging
    Use["BDTD"]            = 0; // decorrelation + Adaptive Boost
    Use["BDTF"]            = 0; // allow usage of fisher discriminant for node splitting
    //
    // Friedman's RuleFit method, ie, an optimised series of cuts ("rules")
    Use["RuleFit"]         = 0;
    // ---------------------------------------------------------------
    Use["Plugin"]          = 0;
    Use["Category"]        = 0;
    Use["SVM_Gauss"]       = 0;
    Use["SVM_Poly"]        = 0;
    Use["SVM_Lin"]         = 0;

    // Select methods (don't look at this code - not of interest)
    if (myMethodList != "") {
        for (std::map<std::string,int>::iterator it = Use.begin(); it != Use.end(); it++) it->second = 0;

        std::vector<TString> mlist = TMVA::gTools().SplitString( myMethodList, ',' );
        for (UInt_t i=0; i<mlist.size(); i++) {
            std::string regMethod(mlist[i]);

            if (Use.find(regMethod) == Use.end()) {
                std::cout << "Method \"" << regMethod
                          << "\" not known in TMVA under this name. Choose among the following:" << std::endl;
                for (std::map<std::string,int>::iterator it = Use.begin(); it != Use.end(); it++) {
                    std::cout << it->first << " ";
                }
                std::cout << std::endl;
                return;
            }
            Use[regMethod] = 1;
        }
    }
}

void TMVAClassificationApplication::SetThreshold(Double_t threshold)
{
    std::cout << "--- TMVAClassificationApplication    : SetThreshold" << std::endl;
    dThreshold = threshold;
}

void TMVAClassificationApplication::SetTestFileName(TString testFileName, TString treeName)
{
    std::cout << "--- TMVAClassificationApplication    : SetTestFileName" << std::endl;
    if (gSystem->AccessPathName( testFileName )) {
        std::cout << "The test file " << testFileName << " does not exist" << std::endl;
        return;
    }
    sTestFileName = std::filesystem::path(testFileName.Data()).stem().string();
    fTest = TFile::Open( testFileName );
    if (!fTest) {
        std::cout << "The test file " << testFileName << " could not be opened" << std::endl;
        return;
    }
    std::cout << "--- TMVAClassificationApp    : Using input file: " << fTest->GetName() << std::endl;

    std::cout << "--- Select signal sample" << std::endl;
    tTest = (TTree*)fTest->Get( treeName );
    sDataFolder = static_cast<TString>(std::filesystem::path(testFileName.Data()).parent_path().string() + "/");
}

void TMVAClassificationApplication::SetBackgroundFileName(TString backgroundFileName)
{
    sBackgroundFileName = std::filesystem::path(backgroundFileName.Data()).stem().string();
    sTrainFilePair = sBackgroundFileName + "_" + sSignalFileName;
}

void TMVAClassificationApplication::SetSignalFileName(TString signalFileName)
{
    sSignalFileName = std::filesystem::path(signalFileName.Data()).stem().string();
    sTrainFilePair = sBackgroundFileName + "_" + sSignalFileName;
}

void TMVAClassificationApplication::EventLoop()
{
    std::cout << "--- TMVAClassificationApplication    : EventLoop" << std::endl;
    // Event loop

    // Prepare the event tree
    // - Here the variable names have to corresponds to your tree
    // - You can use the same variables as above which is slightly faster,
    //   but of course you can use different ones and copy the values inside the event loop
    //

    tTest->SetBranchAddress( "EnergyOfEvent",           &iEnergyOfEvent );
    tTest->SetBranchAddress( "XHitCounts",              &iXHitCounts );
    tTest->SetBranchAddress( "YHitCounts",              &iYHitCounts );
    tTest->SetBranchAddress( "XYHitCounts",             &fXYHitCounts );
    tTest->SetBranchAddress( "HitCountDiff",            &iHitCountDiff );
    tTest->SetBranchAddress( "TimeDiff",                &iTimeDiff );
    tTest->SetBranchAddress( "XStartPos",               &iXStartPos );
    tTest->SetBranchAddress( "YStartPos",               &iYStartPos );
    tTest->SetBranchAddress( "Ratio",                   &fRatio );
    tTest->SetBranchAddress( "IncidentAngle",           &fIncidentAngle );
    tTest->SetBranchAddress( "XRho",                    &fXRho );
    tTest->SetBranchAddress( "YRho",                    &fYRho );
    tTest->SetBranchAddress( "XTrackLength",            &fXTrackLength );
    tTest->SetBranchAddress( "YTrackLength",            &fYTrackLength );
    tTest->SetBranchAddress( "dEdx",                    &fdEdx );
    tTest->SetBranchAddress( "XStartPosMC",             &fXStartPosMC );
    tTest->SetBranchAddress( "YStartPosMC",             &fYStartPosMC );
    tTest->SetBranchAddress( "ZStartPosMC",             &fZStartPosMC );
    tTest->SetBranchAddress( "KineticEnergyStartMC",    &fKineticEnergyStartMC );

    // Efficiency calculator for cut method
    nSelCutsGA = 0;
    effS       = 0.7;

    vecVar.resize(4); // vector for EvaluateMVA tests

    std::cout << "--- Processing: " << tTest->GetEntries() << " events" << std::endl;
    TStopwatch sw;
    sw.Start();
    for (Long64_t ievt=0; ievt<tTest->GetEntries();ievt++) {

        if (ievt%1000 == 0) std::cout << "--- ... Processing event: " << ievt << std::endl;

        tTest->GetEntry(ievt);

        fEnergyOfEvent = iEnergyOfEvent;
        fXHitCounts = iXHitCounts, fYHitCounts = iYHitCounts;
        fHitCountDiff = iHitCountDiff;
        fTimeDiff = iTimeDiff;
        fXStartPos = iXStartPos, fYStartPos = iYStartPos;

        // Return the MVA outputs and fill into histograms


        if (Use["CutsGA"]) 
        {
            // Cuts is a special case: give the desired signal efficiency
            Bool_t passed = reader->EvaluateMVA( "CutsGA method", effS );
            if (passed) nSelCutsGA++;
        }

        if (Use["Likelihood"   ])   
        {
            dClassifier = reader->EvaluateMVA( "Likelihood method"    );
            if (dClassifier > dThreshold)
            {
                histLk     ->Fill( dClassifier );
            }
        }

        if (Use["LikelihoodD"  ])   
        {
            dClassifier = reader->EvaluateMVA( "LikelihoodD method"   );
            if (dClassifier > dThreshold)
            {
                histLkD    ->Fill( dClassifier );
            }
        }
        
        if (Use["LikelihoodPCA"])   
        {
            dClassifier = reader->EvaluateMVA( "LikelihoodPCA method" );
            if (dClassifier > dThreshold)
            {
                histLkPCA    ->Fill( dClassifier );
            }
        }
        
        if (Use["LikelihoodKDE"])   
        {
            dClassifier = reader->EvaluateMVA( "LikelihoodKDE method" );
            if (dClassifier > dThreshold)
            {
                histLkKDE    ->Fill( dClassifier );
            }
        }
        
        if (Use["LikelihoodMIX"])   
        {
            dClassifier = reader->EvaluateMVA( "LikelihoodMIX method" );
            if (dClassifier > dThreshold)
            {
                histLkMIX    ->Fill( dClassifier );
            }
        }
        
        if (Use["PDERS"        ])   
        {
            dClassifier = reader->EvaluateMVA( "PDERS method"         );
            if (dClassifier > dThreshold)
            {
                histPD    ->Fill( dClassifier );
            }
        }
        
        if (Use["PDERSD"       ])   
        {
            dClassifier = reader->EvaluateMVA( "PDERSD method"        );
            if (dClassifier > dThreshold)
            {
                histPDD    ->Fill( dClassifier );
            }
        }
        
        if (Use["PDERSPCA"     ])   
        {
            dClassifier = reader->EvaluateMVA( "PDERSPCA method"      );
            if (dClassifier > dThreshold)
            {
                histPDPCA    ->Fill( dClassifier );
            }
        }
        
        if (Use["KNN"          ])   
        {
            dClassifier = reader->EvaluateMVA( "KNN method"           );
            if (dClassifier > dThreshold)
            {
                histKNN    ->Fill( dClassifier );
            }
        }
        
        if (Use["HMatrix"      ])   
        {
            dClassifier = reader->EvaluateMVA( "HMatrix method"       );
            if (dClassifier > dThreshold)
            {
                histHm    ->Fill( dClassifier );
            }
        }
        
        if (Use["Fisher"       ])   
        {
            dClassifier = reader->EvaluateMVA( "Fisher method"        );
            if (dClassifier > dThreshold)
            {
                histFi    ->Fill( dClassifier );
            }
        }
        
        if (Use["FisherG"      ])   
        {
            dClassifier = reader->EvaluateMVA( "FisherG method"       );
            if (dClassifier > dThreshold)
            {
                histFiG    ->Fill( dClassifier );
            }
        }
        
        if (Use["BoostedFisher"])   
        {
            dClassifier = reader->EvaluateMVA( "BoostedFisher method" );
            if (dClassifier > dThreshold)
            {
                histFiB    ->Fill( dClassifier );
            }
        }
        
        if (Use["LD"           ])   
        {
            dClassifier = reader->EvaluateMVA( "LD method"            );
            if (dClassifier > dThreshold)
            {
                histLD    ->Fill( dClassifier );
            }
        }
        
        if (Use["MLP"          ])   
        {
            dClassifier = reader->EvaluateMVA( "MLP method"           );
            if (dClassifier > dThreshold)
            {
                histNn    ->Fill( dClassifier );
            }
        }
        
        if (Use["MLPBFGS"      ])   
        {
            dClassifier = reader->EvaluateMVA( "MLPBFGS method"       );
            if (dClassifier > dThreshold)
            {
                histNnbfgs    ->Fill( dClassifier );
            }
        }
        
        if (Use["MLPBNN"       ])   
        {
            dClassifier = reader->EvaluateMVA( "MLPBNN method"        );
            if (dClassifier > dThreshold)
            {
                histNnbnn    ->Fill( dClassifier );
            }
        }
        
        if (Use["CFMlpANN"     ])   
        {
            dClassifier = reader->EvaluateMVA( "CFMlpANN method"      );
            if (dClassifier > dThreshold)
            {
                histNnC    ->Fill( dClassifier );
            }
        }
        
        if (Use["TMlpANN"      ])   
        {
            dClassifier = reader->EvaluateMVA( "TMlpANN method"       );
            if (dClassifier > dThreshold)
            {
                histNnT    ->Fill( dClassifier );
            }
        }
        
        if (Use["DNN_GPU"      ])   
        {
            dClassifier = reader->EvaluateMVA( "DNN_GPU method"       );
            if (dClassifier > dThreshold)
            {
                histDnnGpu    ->Fill( dClassifier );
            }
        }
        
        if (Use["DNN_CPU"      ])   
        {
            dClassifier = reader->EvaluateMVA( "DNN_CPU method"       );
            if (dClassifier > dThreshold)
            {
                histDnnCpu    ->Fill( dClassifier );
            }
        }
        
        if (Use["BDT"          ])   
        {
            dClassifier = reader->EvaluateMVA( "BDT method"           );
            if (dClassifier > dThreshold)
            {
                histBdt    ->Fill( dClassifier );
            }
        }
        
        if (Use["BDTG"         ])   
        {
            dClassifier = reader->EvaluateMVA( "BDTG method"          );
            if (dClassifier > dThreshold)
            {
                histBdtG    ->Fill( dClassifier );
            }
        }
        
        if (Use["BDTB"         ])   
        {
            dClassifier = reader->EvaluateMVA( "BDTB method"          );
            if (dClassifier > dThreshold)
            {
                histBdtB    ->Fill( dClassifier );
            }
        }
        
        if (Use["BDTD"         ])   
        {
            dClassifier = reader->EvaluateMVA( "BDTD method"          );
            if (dClassifier > dThreshold)
            {
                histBdtD    ->Fill( dClassifier );
            }
        }
        
        if (Use["BDTF"         ])   
        {
            dClassifier = reader->EvaluateMVA( "BDTF method"          );
            if (dClassifier > dThreshold)
            {
                histBdtF    ->Fill( dClassifier );
            }
        }
        
        if (Use["RuleFit"      ])   
        {
            dClassifier = reader->EvaluateMVA( "RuleFit method"       );
            if (dClassifier > dThreshold)
            {
                histRf    ->Fill( dClassifier );
            }
        }
        
        if (Use["SVM_Gauss"    ])   
        {
            dClassifier = reader->EvaluateMVA( "SVM_Gauss method"     );
            if (dClassifier > dThreshold)
            {
                histSVMG    ->Fill( dClassifier );
            }
        }
        
        if (Use["SVM_Poly"     ])   
        {
            dClassifier = reader->EvaluateMVA( "SVM_Poly method"      );
            if (dClassifier > dThreshold)
            {
                histSVMP    ->Fill( dClassifier );
            }
        }
        
        if (Use["SVM_Lin"      ])   
        {
            dClassifier = reader->EvaluateMVA( "SVM_Lin method"       );
            if (dClassifier > dThreshold)
            {
                histSVML    ->Fill( dClassifier );
            }
        }
        
        if (Use["FDA_MT"       ])   
        {
            dClassifier = reader->EvaluateMVA( "FDA_MT method"        );
            if (dClassifier > dThreshold)
            {
                histFDAMT    ->Fill( dClassifier );
            }
        }
        
        if (Use["FDA_GA"       ])   
        {
            dClassifier = reader->EvaluateMVA( "FDA_GA method"        );
            if (dClassifier > dThreshold)
            {
                histFDAGA    ->Fill( dClassifier );
            }
        }
        
        if (Use["Category"     ])   
        {
            dClassifier = reader->EvaluateMVA( "Category method"      );
            if (dClassifier > dThreshold)
            {
                histCat    ->Fill( dClassifier );
            }
        }
        
        if (Use["Plugin"       ])   
        {
            dClassifier = reader->EvaluateMVA( "P_BDT method"         );
            if (dClassifier > dThreshold)
            {
                histPBdt    ->Fill( dClassifier );
            }
        }


        // Retrieve also per-event error
        if (Use["PDEFoam"]) 
        {
            dClassifier = reader->EvaluateMVA( "PDEFoam method" );
            Double_t err = reader->GetMVAError();
            if (dClassifier > dThreshold)
            {
                histPDEFoam   ->Fill( dClassifier );
                histPDEFoamErr->Fill( err );
                if (err>1.e-50) histPDEFoamSig->Fill( dClassifier/err );
            }
        }

        // Retrieve probability instead of MVA output
        if (Use["Fisher"])   
        {
            probHistFi  ->Fill( reader->GetProba ( "Fisher method" ) );
            rarityHistFi->Fill( reader->GetRarity( "Fisher method" ) );
        }
    }
    // Get elapsed time
    sw.Stop();
    std::cout << "--- End of event loop: "; sw.Print();
}

void TMVAClassificationApplication::GetEfficiencyForCutsClassifier()
{
    std::cout << "--- TMVAClassificationApplication    : GetEfficiencyForCutsClassifier" << std::endl;
    // Get efficiency for cuts classifier
    if (Use["CutsGA"]) std::cout << "--- Efficiency for CutsGA method: " << double(nSelCutsGA)/tTest->GetEntries()
                                 << " (for a required signal efficiency of " << effS << ")" << std::endl;

    if (Use["CutsGA"]) {

        // test: retrieve cuts for particular signal efficiency
        // CINT ignores dynamic_casts so we have to use a cuts-specific Reader function to access the pointer
        TMVA::MethodCuts* mcuts = reader->FindCutsMVA( "CutsGA method" ) ;

        if (mcuts) {
            std::vector<Double_t> cutsMin;
            std::vector<Double_t> cutsMax;
            mcuts->GetCuts( 0.7, cutsMin, cutsMax );
            std::cout << "--- -------------------------------------------------------------" << std::endl;
            std::cout << "--- Retrieve cut values for signal efficiency of 0.7 from Reader" << std::endl;
            for (UInt_t ivar=0; ivar<cutsMin.size(); ivar++) {
                std::cout << "... Cut: "
                          << cutsMin[ivar]
                          << " < \""
                          << mcuts->GetInputVar(ivar)
                          << "\" <= "
                          << cutsMax[ivar] << std::endl;
            }
            std::cout << "--- -------------------------------------------------------------" << std::endl;
        }
    }
}

void TMVAClassificationApplication::WriteHistograms()
{
    std::cout << "--- TMVAClassificationApplication    : WriteHistograms" << std::endl;
    // Write histograms

    TFile *target  = new TFile( sDataFolder + sTestFileName + "_TMVApp.root","RECREATE" );

    if (Use["Likelihood"   ])   histLk     ->Write();
    if (Use["LikelihoodD"  ])   histLkD    ->Write();
    if (Use["LikelihoodPCA"])   histLkPCA  ->Write();
    if (Use["LikelihoodKDE"])   histLkKDE  ->Write();
    if (Use["LikelihoodMIX"])   histLkMIX  ->Write();
    if (Use["PDERS"        ])   histPD     ->Write();
    if (Use["PDERSD"       ])   histPDD    ->Write();
    if (Use["PDERSPCA"     ])   histPDPCA  ->Write();
    if (Use["KNN"          ])   histKNN    ->Write();
    if (Use["HMatrix"      ])   histHm     ->Write();
    if (Use["Fisher"       ])   histFi     ->Write();
    if (Use["FisherG"      ])   histFiG    ->Write();
    if (Use["BoostedFisher"])   histFiB    ->Write();
    if (Use["LD"           ])   histLD     ->Write();
    if (Use["MLP"          ])   histNn     ->Write();
    if (Use["MLPBFGS"      ])   histNnbfgs ->Write();
    if (Use["MLPBNN"       ])   histNnbnn  ->Write();
    if (Use["CFMlpANN"     ])   histNnC    ->Write();
    if (Use["TMlpANN"      ])   histNnT    ->Write();
    if (Use["DNN_GPU"      ])   histDnnGpu ->Write();
    if (Use["DNN_CPU"      ])   histDnnCpu ->Write();
    if (Use["BDT"          ])   histBdt    ->Write();
    if (Use["BDTG"         ])   histBdtG   ->Write();
    if (Use["BDTB"         ])   histBdtB   ->Write();
    if (Use["BDTD"         ])   histBdtD   ->Write();
    if (Use["BDTF"         ])   histBdtF   ->Write();
    if (Use["RuleFit"      ])   histRf     ->Write();
    if (Use["SVM_Gauss"    ])   histSVMG   ->Write();
    if (Use["SVM_Poly"     ])   histSVMP   ->Write();
    if (Use["SVM_Lin"      ])   histSVML   ->Write();
    if (Use["FDA_MT"       ])   histFDAMT  ->Write();
    if (Use["FDA_GA"       ])   histFDAGA  ->Write();
    if (Use["Category"     ])   histCat    ->Write();
    if (Use["Plugin"       ])   histPBdt   ->Write();

    // Write also error and significance histos
    if (Use["PDEFoam"]) { histPDEFoam->Write(); histPDEFoamErr->Write(); histPDEFoamSig->Write(); }

    // Write also probability hists
    if (Use["Fisher"]) { if (probHistFi != 0) probHistFi->Write(); if (rarityHistFi != 0) rarityHistFi->Write(); }
    target->Close();

    std::cout << "--- Created root file: \"TMVApp.root\" containing the MVA output histograms" << std::endl;

    delete reader;

    std::cout << "==> TMVAClassificationApplication is done!" << std::endl << std::endl;
}