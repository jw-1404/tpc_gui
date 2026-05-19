#include "TMVAClassification.h"
#include <TString.h>

#include "TMVA/Tools.h"
#include "TROOT.h"
#include "TMVA/TMVAGui.h"

#include <filesystem>

TMVAClassification::TMVAClassification()
{
    // This loads the library
    TMVA::Tools::Instance();

    SetMethods();

    std::cout << std::endl;
    std::cout << "==> Start TMVAClassification" << std::endl;
    //emit SignalTMVAC({ 0, "==> Start TMVAClassification" });
}

TMVAClassification::~TMVAClassification()
{
}

void TMVAClassification::StartTMVAClassification()
{
    emit SignalTMVAC({ 0, "==> Start TMVAClassification" });
    if (fSignal == nullptr || fBackground == nullptr) {
        //std::cerr << "Error: Signal or background file is not set!" << std::endl;
        emit SignalTMVAC({ 0, "Error: Signal or background file is not set!" });
        return;
    }

    // Create a ROOT output file where TMVA will store ntuples, histograms, etc.
    sOutfileName = sBackgroundFileName + "_" + sSignalFileName;
    fOutput = TFile::Open(sDataFolder + sOutfileName + "_TMVAC.root", "RECREATE");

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
    emit SignalTMVAC({ 10, "==> Creating the factory object..." });
    factory = new TMVA::Factory( "TMVAClassification", fOutput,
                                 "!V:!Silent:Color:DrawProgressBar:Transformations=I;D;P;G,D:AnalysisType=Classification" );


    emit SignalTMVAC({ 20, "==> Loading data..." });

    LoadData();

    emit SignalTMVAC({ 30, "==> Booking methods..." });

    BookMethods();

    // For an example of the category classifier usage, see: TMVAClassificationCategory
    //
    // --------------------------------------------------------------------------------------------------
    //  Now you can optimize the setting (configuration) of the MVAs using the set of training events
    // STILL EXPERIMENTAL and only implemented for BDT's !
    //
    //     factory->OptimizeAllMethods("SigEffAtBkg0.01","Scan");
    //     factory->OptimizeAllMethods("ROCIntegral","FitGA");
    //
    // --------------------------------------------------------------------------------------------------

    // Now you can tell the factory to train, test, and evaluate the MVAs
    //
    // Train MVAs using the set of training events
    emit SignalTMVAC({ 50, "==> Training all methods..." });
    factory->TrainAllMethods();

    // Evaluate all MVAs using the set of test events
    emit SignalTMVAC({ 70, "==> Testing all methods..." });
    factory->TestAllMethods();

    // Evaluate and compare performance of all configured MVAs
    emit SignalTMVAC({ 90, "==> Evaluating all methods..." });
    factory->EvaluateAllMethods();

    // --------------------------------------------------------------
    emit SignalTMVAC({ 95, "==> Writing results to file..." });

    // Save the output
    fOutput->Close();

    std::string sourcePath = std::filesystem::current_path().string() + "/dataset";
    CopyDataSet(sourcePath, std::string(sDataFolder.Data()) + sOutfileName.Data() + "_dataset");

    //std::cout << "==> Wrote root file: " << fOutput->GetName() << std::endl;
    //std::cout << "==> TMVAClassification is done!" << std::endl;
    emit SignalTMVAC({ 100, "==> Wrote root file: " + std::string(fOutput->GetName()) });
    emit SignalTMVAC({ 100, "==> TMVAClassification is done!" });

    delete factory;
    delete dataloader;
    // Launch the GUI for the root macros
    //if (!gROOT->IsBatch()) TMVA::TMVAGui( sDataFolder + sOutfileName + "_TMVAC.root" );

    //return 0;
}

void TMVAClassification::CopyDataSet(const std::string& sourcePath, const std::string& destinationPath)
{
    std::filesystem::path sourceDir(sourcePath);
    std::filesystem::path destinationDir(destinationPath);

    // 检查源目录是否存在
    if (!std::filesystem::exists(sourceDir) || !std::filesystem::is_directory(sourceDir)) {
        std::cerr << "Source directory does not exist or is not a directory: " << sourceDir << std::endl;
        return;
    }

    // 检查目标目录是否存在，如果存在则删除
    if (std::filesystem::exists(destinationDir)) {
        std::filesystem::remove_all(destinationDir);
    }

    try {
        // 创建目标目录
        std::filesystem::create_directories(destinationDir);

        // 遍历源目录的内容
        for (const auto& entry : std::filesystem::recursive_directory_iterator(sourceDir)) {
            const auto& path = entry.path();
            auto relativePathStr = path.lexically_relative(sourceDir).string();
            std::filesystem::path targetPath = destinationDir / relativePathStr;

            if (std::filesystem::is_directory(path)) {
                std::filesystem::create_directories(targetPath);
            } else if (std::filesystem::is_regular_file(path)) {
                std::filesystem::copy(path, targetPath, std::filesystem::copy_options::overwrite_existing);
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error copying directory: " << e.what() << std::endl;
    }
}

void TMVAClassification::SetMethods( TString myMethodList )
{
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
#ifdef R__HAS_TMVAGPU
    Use["DNN_GPU"]         = 1; // CUDA-accelerated DNN training.
#else
    Use["DNN_GPU"]         = 0;
#endif

#ifdef R__HAS_TMVACPU
    Use["DNN_CPU"]         = 1; // Multi-core accelerated DNN.
#else
    Use["DNN_CPU"]         = 0;
#endif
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

    // Select methods (don't look at this code - not of interest)
    if (myMethodList != "") {
        for (std::map<std::string,int>::iterator it = Use.begin(); it != Use.end(); it++) it->second = 0;

        std::vector<TString> mlist = TMVA::gTools().SplitString( myMethodList, ',' );
        for (UInt_t i=0; i<mlist.size(); i++) {
            std::string regMethod(mlist[i]);

            if (Use.find(regMethod) == Use.end()) {
                std::cout << "Method \"" << regMethod << "\" not known in TMVA under this name. Choose among the following:" << std::endl;
                for (std::map<std::string,int>::iterator it = Use.begin(); it != Use.end(); it++) std::cout << it->first << " ";
                std::cout << std::endl;
                return ;
            }
            Use[regMethod] = 1;
        }
    }
}

void TMVAClassification::LoadData()
{
    TString thedlName = "dataset";
    if (std::filesystem::exists((std::filesystem::current_path().string() + "/" + thedlName).Data()))
    {
        std::filesystem::remove_all((std::filesystem::current_path().string() + "/" + thedlName).Data());
    }
    dataloader = new TMVA::DataLoader(thedlName);
    // If you wish to modify default settings
    // (please check "src/Config.h" to see all available global options)
    //
    //    (TMVA::gConfig().GetVariablePlotting()).fTimesRMS = 8.0;
    //    (TMVA::gConfig().GetIONames()).fWeightFileDir = "myWeightDirectory";

    // Define the input variables that shall be used for the MVA training
    // note that you may also use variable expressions, such as: "3*var1/var2*abs(var3)"
    // [all types of expressions that can also be parsed by TTree::Draw( "expression" )]
    dataloader->AddVariable("EnergyOfEvent", "EnergyOfEvent", "ADC code", 'I');
    dataloader->AddVariable("XHitCounts", "XHitCounts", " ", 'I');
    dataloader->AddVariable("YHitCounts", "YHitCounts", " ", 'I');
    //dataloader->AddVariable("XYHitCounts", "XYHitCounts", " ", 'F');
    //dataloader->AddVariable("HitCountDiff", "HitCountDiff", " ", 'I');
    dataloader->AddVariable("TimeDiff", "TimeDiff", "25ns", 'I');
    dataloader->AddVariable("XStartPos", "XStartPos", "channel", 'I');
    dataloader->AddVariable("YStartPos", "YStartPos", "channel", 'I');
    dataloader->AddVariable("Ratio", "Ratio", " ", 'F');
    dataloader->AddVariable("IncidentAngle", "IncidentAngle", "degree", 'F');
    dataloader->AddVariable("XRho", "XRho", " ", 'F');
    dataloader->AddVariable("YRho", "YRho", " ", 'F');
    dataloader->AddVariable("XTrackLength", "XTrackLength", " ", 'F');
    dataloader->AddVariable("YTrackLength", "YTrackLength", " ", 'F');
    dataloader->AddVariable("dEdx", "dEdx", " ", 'F');
    //dataloader->AddVariable("XStartPosMC", "XStartPosMC", " ", 'F');
    //dataloader->AddVariable("YStartPosMC", "YStartPosMC", " ", 'F');
    //dataloader->AddVariable("ZStartPosMC", "ZStartPosMC", " ", 'F');
    //dataloader->AddVariable("KineticEnergyStartMC", "KineticEnergyStartMC", " " , 'F');

    // You can add so-called "Spectator variables", which are not used in the MVA training,
    // but will appear in the final "TestTree" produced by TMVA. This TestTree will contain the
    // input variables, the response values of all trained MVAs, and the spectator variables

    //dataloader->AddSpectator( "spec1 := var1*2",  "Spectator 1", "units", 'F' );
    //dataloader->AddSpectator( "spec2 := var1*3",  "Spectator 2", "units", 'F' );

    // global event weights per tree (see below for setting event-wise weights)
    Double_t signalWeight     = 1.0;
    Double_t backgroundWeight = 1.0;

    // You can add an arbitrary number of signal or background trees
    dataloader->AddSignalTree    ( tSignal,     signalWeight );
    dataloader->AddBackgroundTree( tBackground, backgroundWeight );

    // Set individual event weights (the variables must exist in the original TTree)
    // -  for signal    : `dataloader->SetSignalWeightExpression    ("weight1*weight2");`
    // -  for background: `dataloader->SetBackgroundWeightExpression("weight1*weight2");`
    //dataloader->SetBackgroundWeightExpression( "weight" );

    // Tell the dataloader how to use the training and testing events
    //
    // If no numbers of events are given, half of the events in the tree are used
    // for training, and the other half for testing:
    //
    //    dataloader->PrepareTrainingAndTestTree( mycut, "SplitMode=random:!V" );
    //
    // To also specify the number of testing events, use:
    //
    //    dataloader->PrepareTrainingAndTestTree( mycut,
    //         "NSigTrain=3000:NBkgTrain=3000:NSigTest=3000:NBkgTest=3000:SplitMode=Random:!V" );
    dataloader->PrepareTrainingAndTestTree( mycuts, mycutb,
                                            "nTrain_Signal=" + TString(iNSig) + ":nTrain_Background=" + TString(iNBkg) + ":SplitMode=Random:NormMode=NumEvents:!V" );
                                            //"nTrain_Signal=90000:nTest_Signal=2000:nTrain_Background=5000:nTest_Background=600:SplitMode=Random:NormMode=NumEvents:!V" );
}

void TMVAClassification::SetBackgroundNumber(Int_t nBkg)
{
    iNBkg = nBkg;
}

void TMVAClassification::SetSignalNumber(Int_t nSig)
{
    iNSig = nSig;
}

void TMVAClassification::BookMethods()
{
    // ### Book MVA methods
    //
    // Please lookup the various method configuration options in the corresponding cxx files, eg:
    // src/MethoCuts.cxx, etc, or here: http://tmva.sourceforge.net/optionRef.html
    // it is possible to preset ranges in the option string in which the cut optimisation should be done:
    // "...:CutRangeMin[2]=-1:CutRangeMax[2]=1"...", where [2] is the third input variable
 
    // Cut optimisation
    if (Use["Cuts"])
        factory->BookMethod( dataloader, TMVA::Types::kCuts, "Cuts",
                             "!H:!V:FitMethod=MC:EffSel:SampleSize=200000:VarProp=FSmart" );
 
    if (Use["CutsD"])
        factory->BookMethod( dataloader, TMVA::Types::kCuts, "CutsD",
                             "!H:!V:FitMethod=MC:EffSel:SampleSize=200000:VarProp=FSmart:VarTransform=Decorrelate" );
 
    if (Use["CutsPCA"])
        factory->BookMethod( dataloader, TMVA::Types::kCuts, "CutsPCA",
                             "!H:!V:FitMethod=MC:EffSel:SampleSize=200000:VarProp=FSmart:VarTransform=PCA" );
 
    if (Use["CutsGA"])
        factory->BookMethod( dataloader, TMVA::Types::kCuts, "CutsGA",
                             "H:!V:FitMethod=GA:CutRangeMin[0]=-10:CutRangeMax[0]=10:VarProp[1]=FMax:EffSel:Steps=30:Cycles=3:PopSize=400:SC_steps=10:SC_rate=5:SC_factor=0.95" );
 
    if (Use["CutsSA"])
        factory->BookMethod( dataloader, TMVA::Types::kCuts, "CutsSA",
                             "!H:!V:FitMethod=SA:EffSel:MaxCalls=150000:KernelTemp=IncAdaptive:InitialTemp=1e+6:MinTemp=1e-6:Eps=1e-10:UseDefaultScale" );
 
    // Likelihood ("naive Bayes estimator")
    if (Use["Likelihood"])
        factory->BookMethod( dataloader, TMVA::Types::kLikelihood, "Likelihood",
                             "H:!V:TransformOutput:PDFInterpol=Spline2:NSmoothSig[0]=20:NSmoothBkg[0]=20:NSmoothBkg[1]=10:NSmooth=1:NAvEvtPerBin=50" );
 
    // Decorrelated likelihood
    if (Use["LikelihoodD"])
        factory->BookMethod( dataloader, TMVA::Types::kLikelihood, "LikelihoodD",
                             "!H:!V:TransformOutput:PDFInterpol=Spline2:NSmoothSig[0]=20:NSmoothBkg[0]=20:NSmooth=5:NAvEvtPerBin=50:VarTransform=Decorrelate" );
 
    // PCA-transformed likelihood
    if (Use["LikelihoodPCA"])
        factory->BookMethod( dataloader, TMVA::Types::kLikelihood, "LikelihoodPCA",
                             "!H:!V:!TransformOutput:PDFInterpol=Spline2:NSmoothSig[0]=20:NSmoothBkg[0]=20:NSmooth=5:NAvEvtPerBin=50:VarTransform=PCA" );
 
    // Use a kernel density estimator to approximate the PDFs
    if (Use["LikelihoodKDE"])
        factory->BookMethod( dataloader, TMVA::Types::kLikelihood, "LikelihoodKDE",
                             "!H:!V:!TransformOutput:PDFInterpol=KDE:KDEtype=Gauss:KDEiter=Adaptive:KDEFineFactor=0.3:KDEborder=None:NAvEvtPerBin=50" );
 
    // Use a variable-dependent mix of splines and kernel density estimator
    if (Use["LikelihoodMIX"])
        factory->BookMethod( dataloader, TMVA::Types::kLikelihood, "LikelihoodMIX",
                             "!H:!V:!TransformOutput:PDFInterpolSig[0]=KDE:PDFInterpolBkg[0]=KDE:PDFInterpolSig[1]=KDE:PDFInterpolBkg[1]=KDE:PDFInterpolSig[2]=Spline2:PDFInterpolBkg[2]=Spline2:PDFInterpolSig[3]=Spline2:PDFInterpolBkg[3]=Spline2:KDEtype=Gauss:KDEiter=Nonadaptive:KDEborder=None:NAvEvtPerBin=50" );
 
    // Test the multi-dimensional probability density estimator
    // here are the options strings for the MinMax and RMS methods, respectively:
    //
    //      "!H:!V:VolumeRangeMode=MinMax:DeltaFrac=0.2:KernelEstimator=Gauss:GaussSigma=0.3" );
    //      "!H:!V:VolumeRangeMode=RMS:DeltaFrac=3:KernelEstimator=Gauss:GaussSigma=0.3" );
    if (Use["PDERS"])
        factory->BookMethod( dataloader, TMVA::Types::kPDERS, "PDERS",
                             "!H:!V:NormTree=T:VolumeRangeMode=Adaptive:KernelEstimator=Gauss:GaussSigma=0.3:NEventsMin=400:NEventsMax=600" );
 
    if (Use["PDERSD"])
        factory->BookMethod( dataloader, TMVA::Types::kPDERS, "PDERSD",
                             "!H:!V:VolumeRangeMode=Adaptive:KernelEstimator=Gauss:GaussSigma=0.3:NEventsMin=400:NEventsMax=600:VarTransform=Decorrelate" );
 
    if (Use["PDERSPCA"])
        factory->BookMethod( dataloader, TMVA::Types::kPDERS, "PDERSPCA",
                             "!H:!V:VolumeRangeMode=Adaptive:KernelEstimator=Gauss:GaussSigma=0.3:NEventsMin=400:NEventsMax=600:VarTransform=PCA" );
 
    // Multi-dimensional likelihood estimator using self-adapting phase-space binning
    if (Use["PDEFoam"])
        factory->BookMethod( dataloader, TMVA::Types::kPDEFoam, "PDEFoam",
                             "!H:!V:SigBgSeparate=F:TailCut=0.001:VolFrac=0.0666:nActiveCells=500:nSampl=2000:nBin=5:Nmin=100:Kernel=None:Compress=T" );
 
    if (Use["PDEFoamBoost"])
        factory->BookMethod( dataloader, TMVA::Types::kPDEFoam, "PDEFoamBoost",
                             "!H:!V:Boost_Num=30:Boost_Transform=linear:SigBgSeparate=F:MaxDepth=4:UseYesNoCell=T:DTLogic=MisClassificationError:FillFoamWithOrigWeights=F:TailCut=0:nActiveCells=500:nBin=20:Nmin=400:Kernel=None:Compress=T" );
 
    // K-Nearest Neighbour classifier (KNN)
    if (Use["KNN"])
        factory->BookMethod( dataloader, TMVA::Types::kKNN, "KNN",
                             "H:nkNN=20:ScaleFrac=0.8:SigmaFact=1.0:Kernel=Gaus:UseKernel=F:UseWeight=T:!Trim" );
 
    // H-Matrix (chi2-squared) method
    if (Use["HMatrix"])
        factory->BookMethod( dataloader, TMVA::Types::kHMatrix, "HMatrix", "!H:!V:VarTransform=None" );
     
    // Linear discriminant (same as Fisher discriminant)
    if (Use["LD"])
        factory->BookMethod( dataloader, TMVA::Types::kLD, "LD", "H:!V:VarTransform=None:CreateMVAPdfs:PDFInterpolMVAPdf=Spline2:NbinsMVAPdf=50:NsmoothMVAPdf=10" );
     
    // Fisher discriminant (same as LD)
    if (Use["Fisher"])
        factory->BookMethod( dataloader, TMVA::Types::kFisher, "Fisher", "H:!V:Fisher:VarTransform=None:CreateMVAPdfs:PDFInterpolMVAPdf=Spline2:NbinsMVAPdf=50:NsmoothMVAPdf=10" );
     
    // Fisher with Gauss-transformed input variables
    if (Use["FisherG"])
        factory->BookMethod( dataloader, TMVA::Types::kFisher, "FisherG", "H:!V:VarTransform=Gauss" );
     
    // Composite classifier: ensemble (tree) of boosted Fisher classifiers
    if (Use["BoostedFisher"])
        factory->BookMethod( dataloader, TMVA::Types::kFisher, "BoostedFisher",
                             "H:!V:Boost_Num=20:Boost_Transform=log:Boost_Type=AdaBoost:Boost_AdaBoostBeta=0.2:!Boost_DetailedMonitoring" );
 
    // Function discrimination analysis (FDA) -- test of various fitters - the recommended one is Minuit (or GA or SA)
    if (Use["FDA_MC"])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_MC",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=MC:SampleSize=100000:Sigma=0.1" );
 
    if (Use["FDA_GA"]) // can also use Simulated Annealing (SA) algorithm (see Cuts_SA options])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_GA",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=GA:PopSize=100:Cycles=2:Steps=5:Trim=True:SaveBestGen=1" );
 
    if (Use["FDA_SA"]) // can also use Simulated Annealing (SA) algorithm (see Cuts_SA options])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_SA",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=SA:MaxCalls=15000:KernelTemp=IncAdaptive:InitialTemp=1e+6:MinTemp=1e-6:Eps=1e-10:UseDefaultScale" );
 
    if (Use["FDA_MT"])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_MT",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=MINUIT:ErrorLevel=1:PrintLevel=-1:FitStrategy=2:UseImprove:UseMinos:SetBatch" );
 
    if (Use["FDA_GAMT"])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_GAMT",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=GA:Converger=MINUIT:ErrorLevel=1:PrintLevel=-1:FitStrategy=0:!UseImprove:!UseMinos:SetBatch:Cycles=1:PopSize=5:Steps=5:Trim" );
 
    if (Use["FDA_MCMT"])
        factory->BookMethod( dataloader, TMVA::Types::kFDA, "FDA_MCMT",
                             "H:!V:Formula=(0)+(1)*x0+(2)*x1+(3)*x2+(4)*x3:ParRanges=(-1,1);(-10,10);(-10,10);(-10,10);(-10,10):FitMethod=MC:Converger=MINUIT:ErrorLevel=1:PrintLevel=-1:FitStrategy=0:!UseImprove:!UseMinos:SetBatch:SampleSize=20" );
 
    // TMVA ANN: MLP (recommended ANN) -- all ANNs in TMVA are Multilayer Perceptrons
    if (Use["MLP"])
        factory->BookMethod( dataloader, TMVA::Types::kMLP, "MLP", "H:!V:NeuronType=tanh:VarTransform=N:NCycles=600:HiddenLayers=N+5:TestRate=5:!UseRegulator" );
     
    if (Use["MLPBFGS"])
        factory->BookMethod( dataloader, TMVA::Types::kMLP, "MLPBFGS", "H:!V:NeuronType=tanh:VarTransform=N:NCycles=600:HiddenLayers=N+5:TestRate=5:TrainingMethod=BFGS:!UseRegulator" );
     
    if (Use["MLPBNN"])
        factory->BookMethod( dataloader, TMVA::Types::kMLP, "MLPBNN", "H:!V:NeuronType=tanh:VarTransform=N:NCycles=60:HiddenLayers=N+5:TestRate=5:TrainingMethod=BFGS:UseRegulator" ); // BFGS training with bayesian regulators
     
     
    // Multi-architecture DNN implementation.
    if (Use["DNN_CPU"] or Use["DNN_GPU"]) {
        // General layout.
        TString layoutString ("Layout=TANH|128,TANH|128,TANH|128,LINEAR");
 
        // Define Training strategy. One could define multiple strategy string separated by the "|" delimiter
 
        TString trainingStrategyString = ("TrainingStrategy=LearningRate=1e-2,Momentum=0.9,"
                                          "ConvergenceSteps=20,BatchSize=100,TestRepetitions=1,"
                                          "WeightDecay=1e-4,Regularization=None,"
                                          "DropConfig=0.0+0.5+0.5+0.5");
 
        // General Options.
        TString dnnOptions ("!H:V:ErrorStrategy=CROSSENTROPY:VarTransform=N:"
                            "WeightInitialization=XAVIERUNIFORM");
        dnnOptions.Append (":"); dnnOptions.Append (layoutString);
        dnnOptions.Append (":"); dnnOptions.Append (trainingStrategyString);
 
        // Cuda implementation.
        if (Use["DNN_GPU"]) {
            TString gpuOptions = dnnOptions + ":Architecture=GPU";
            factory->BookMethod(dataloader, TMVA::Types::kDL, "DNN_GPU", gpuOptions);
        }
        // Multi-core CPU implementation.
        if (Use["DNN_CPU"]) {
            TString cpuOptions = dnnOptions + ":Architecture=CPU";
            factory->BookMethod(dataloader, TMVA::Types::kDL, "DNN_CPU", cpuOptions);
        }
    }
 
    // CF(Clermont-Ferrand)ANN
    if (Use["CFMlpANN"])
        factory->BookMethod( dataloader, TMVA::Types::kCFMlpANN, "CFMlpANN", "!H:!V:NCycles=200:HiddenLayers=N+1,N"  ); // n_cycles:#nodes:#nodes:...
     
    // Tmlp(Root)ANN
    if (Use["TMlpANN"])
        factory->BookMethod( dataloader, TMVA::Types::kTMlpANN, "TMlpANN", "!H:!V:NCycles=200:HiddenLayers=N+1,N:LearningMethod=BFGS:ValidationFraction=0.3"  ); // n_cycles:#nodes:#nodes:...
     
    // Support Vector Machine
    if (Use["SVM"])
        factory->BookMethod( dataloader, TMVA::Types::kSVM, "SVM", "Gamma=0.25:Tol=0.001:VarTransform=Norm" );
     
    // Boosted Decision Trees
    if (Use["BDTG"]) // Gradient Boost
        factory->BookMethod( dataloader, TMVA::Types::kBDT, "BDTG",
                             "!H:!V:NTrees=1000:MinNodeSize=2.5%:BoostType=Grad:Shrinkage=0.10:UseBaggedBoost:BaggedSampleFraction=0.5:nCuts=20:MaxDepth=2" );
 
    if (Use["BDT"])  // Adaptive Boost
        factory->BookMethod( dataloader, TMVA::Types::kBDT, "BDT",
                             "!H:!V:NTrees=850:MinNodeSize=2.5%:MaxDepth=3:BoostType=AdaBoost:AdaBoostBeta=0.5:UseBaggedBoost:BaggedSampleFraction=0.5:SeparationType=GiniIndex:nCuts=20" );
 
    if (Use["BDTB"]) // Bagging
        factory->BookMethod( dataloader, TMVA::Types::kBDT, "BDTB",
                             "!H:!V:NTrees=400:BoostType=Bagging:SeparationType=GiniIndex:nCuts=20" );
 
    if (Use["BDTD"]) // Decorrelation + Adaptive Boost
        factory->BookMethod( dataloader, TMVA::Types::kBDT, "BDTD",
                             "!H:!V:NTrees=400:MinNodeSize=5%:MaxDepth=3:BoostType=AdaBoost:SeparationType=GiniIndex:nCuts=20:VarTransform=Decorrelate" );
 
    if (Use["BDTF"])  // Allow Using Fisher discriminant in node splitting for (strong) linearly correlated variables
        factory->BookMethod( dataloader, TMVA::Types::kBDT, "BDTF",
                             "!H:!V:NTrees=50:MinNodeSize=2.5%:UseFisherCuts:MaxDepth=3:BoostType=AdaBoost:AdaBoostBeta=0.5:SeparationType=GiniIndex:nCuts=20" );
 
    // RuleFit -- TMVA implementation of Friedman's method
    if (Use["RuleFit"])
        factory->BookMethod( dataloader, TMVA::Types::kRuleFit, "RuleFit",
                             "H:!V:RuleFitModule=RFTMVA:Model=ModRuleLinear:MinImp=0.001:RuleMinDist=0.001:NTrees=20:fEventsMin=0.01:fEventsMax=0.5:GDTau=-1.0:GDTauPrec=0.01:GDStep=0.01:GDNSteps=10000:GDErrScale=1.02" );
 
}

void TMVAClassification::SetSignalFileName(TString signalFileName, TString treeName)
{
    if (gSystem->AccessPathName(signalFileName)) {
        std::cerr << "Error: Signal file does not exist!" << std::endl;
        return;
    }
    sSignalFileName = std::filesystem::path(signalFileName.Data()).stem().string();
    fSignal = TFile::Open(signalFileName);
    if (!fSignal) {
        std::cerr << "Error: Signal file is not opened!" << std::endl;
        return;
    }
    //tSignal = (TTree*)fSignal->Get("TreeS");
    tSignal = (TTree*)fSignal->Get(treeName);
}

void TMVAClassification::SetBackgroundFileName(TString backgroundFileName, TString treeName)
{
    if (gSystem->AccessPathName(backgroundFileName)) {
        std::cerr << "Error: Background file does not exist!" << std::endl;
        return;
    }
    sBackgroundFileName = std::filesystem::path(backgroundFileName.Data()).stem().string();
    fBackground = TFile::Open(backgroundFileName);
    if (!fBackground) {
        std::cerr << "Error: Background file is not opened!" << std::endl;
        return;
    }
    //tBackground = (TTree*)fBackground->Get("TreeB");
    tBackground = (TTree*)fBackground->Get(treeName);
    sDataFolder = static_cast<TString>(std::filesystem::path(backgroundFileName.Data()).parent_path().string() + "/");
}