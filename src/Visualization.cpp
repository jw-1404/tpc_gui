#include "Visualization.h"
#include "TROOT.h"
// #include <filesystem>
#include "DataAnalysis.h"
#include "TCanvasWidget.h"
#include <Math/Functor.h>
#include <Math/Integrator.h>
#include <RtypesCore.h>
#include <TAxis.h>
#include <TBranchProxyDirector.h>
#include <TCanvas.h>
#include <TF1.h>
#include <TF1Convolution.h>
#include <TF2.h>
#include <TGraph.h>
#include <TGraphErrors.h>
#include <TH1.h>
#include <TH2.h>
#include <TLatex.h>
#include <TMarker.h>
#include <TMath.h>
#include <TMultiGraph.h>
#include <TPad.h>
#include <TPaveText.h>
#include <TStyle.h>
#include <TTreeReader.h>
#include <TTreeReaderArray.h>
#include <TTreeReaderUtils.h>
#include <TTreeReaderValue.h>
#include <TVirtualFitter.h> // Include the header file for TVirtualFitter
#include <algorithm>
#include <cstdint>
#include <qtmetamacros.h>
#include <set>
#include <stdexcept>

Visualization::Visualization()
{
}

Visualization::~Visualization()
{
    // if (tCanvasWidget != nullptr)
    //{
    //     delete tCanvasWidget;
    //     tCanvasWidget = nullptr;
    // }
    // if (tCanvas != nullptr)
    //{
    //     delete tCanvas;
    //     tCanvas = nullptr;
    // }
    // if (tTreeReader != nullptr)
    //{
    //     delete tTreeReader;
    //     tTreeReader = nullptr;
    // }
    // if (tTree != nullptr)
    //{
    //     delete tTree;
    //     tTree = nullptr;
    // }
    if (tFile != nullptr)
    {
        tFile->Close();
        delete tFile;
        tFile = nullptr;
    }
}

void Visualization::SetDrawOptions(ParamVisualization &paramVisualization)
{
    tCanvasWidget = paramVisualization.ptCanvasWidget;
    // tCanvas = new TCanvas("c1", "c1", 0, 0, tCanvasWidget->width(), tCanvasWidget->height());
    eTPCType = paramVisualization.pTPCType;
    sDataFileName = paramVisualization.psDataFileName;
    sDataFileNam = sDataFileName.substr(0, sDataFileName.find_last_of("."));
    sRootFileName = sDataFileNam + ".root";
    // sAntiFileName = sDataFileNam + "_anti.root";
    std::cout << sRootFileName << std::endl;
    tCanvasWidget->GetCanvas()->Clear();
    ReadRootFile();
    SetTPCTypes(eTPCType);
    // if (!std::filesystem::exists(sAntiFileName))
    //{
    //     //std::cout << "No antiTree in root file." << std::endl;
    //     SaveAntiTree();
    // }
    // sRootFileName = sAntiFileName;
    // ReadRootFile();
    // ReadRootFile("antiTree");
}

void Visualization::ReadRootFile()
{
    emit SignalVisualization({0, "Reading root file...\n"});
    std::cout << "Reading root file..." << std::endl;
    if (tFile == nullptr)
    {
        tFile = new TFile(sRootFileName.c_str(), "READ");
        // tFile->Close();
        // delete tFile;
        // tFile = nullptr;
        // std::cout << "Close root file." << std::endl;
    }
    tTree = dynamic_cast<TTree *>(tFile->Get("tree"));
    if (tTree == nullptr)
    {
        emit SignalVisualization({0, "Failed to get tree.\n"});
        std::cout << "Failed to get tree." << std::endl;
        return;
    }
    else
    {
        u64NumOfEntries = tTree->GetEntries();
        // emit SignalVisualization({ 0, "Number of entries: " + QString::number(u64NumOfEntries) });
        std::cout << "Number of entries: " << u64NumOfEntries << std::endl;
    }
    tTreeReader = new TTreeReader(tTree);
    std::cout << "Reading root file finished." << std::endl;
}

void Visualization::SaveAntiTree()
{
    if (tAntiFile != nullptr)
    {
        tAntiFile->Close();
        // delete tAntiFile;
        // tAntiFile = nullptr;
    }
    tAntiFile = new TFile(sAntiFileName.c_str(), "RECREATE");
    tAntiTree = tTree->CloneTree(0);

    uint16_t lu16PacketSize;
    uint32_t lu32EventID;
    uint8_t lu8TriggerChannelNumber;
    uint8_t lu8ChannelIndex;
    uint16_t lau16ADCdata[ADCPOINTS];
    uint32_t lu32CRC;
    uint32_t lu32EventIndex;
    uint16_t lu16MeanOfBaseline;
    double ldSigmaOfBaseline;
    uint16_t lu16PeakOfSignal;
    uint16_t lu16Peak2PeakOfSignal;
    uint64_t lu64ChargeOfEvent;
    uint16_t lu16IndexOfPeak;
    uint16_t lu16IndexOfHalfMax;
    tTree->SetBranchAddress("PacketSize", &lu16PacketSize);
    tTree->SetBranchAddress("EventID", &lu32EventID);
    tTree->SetBranchAddress("TriggerChannelNumber", &lu8TriggerChannelNumber);
    tTree->SetBranchAddress("ChannelIndex", &lu8ChannelIndex);
    tTree->SetBranchAddress("ADCdata", lau16ADCdata);
    tTree->SetBranchAddress("CRC", &lu32CRC);

    tTree->SetBranchAddress("EventIndex", &lu32EventIndex);
    tTree->SetBranchAddress("MeanOfBaseline", &lu16MeanOfBaseline);
    tTree->SetBranchAddress("SigmaOfBaseline", &ldSigmaOfBaseline);
    tTree->SetBranchAddress("PeakOfSignal", &lu16PeakOfSignal);
    tTree->SetBranchAddress("Peak2PeakOfSignal", &lu16Peak2PeakOfSignal);
    tTree->SetBranchAddress("ChargeOfEvent", &lu64ChargeOfEvent);
    tTree->SetBranchAddress("IndexOfPeak", &lu16IndexOfPeak);
    tTree->SetBranchAddress("IndexOfHalfMax", &lu16IndexOfHalfMax);

    std::set<uint32_t> su32AntiEventIndex;
    Long64_t lNEntries = tTree->GetEntries();
    for (Long64_t i = 0; i < lNEntries; i++)
    {
        tTree->GetEntry(i);
        if (umChannelMaps[lu8ChannelIndex][0] == 'A')
        {
            su32AntiEventIndex.insert(lu32EventIndex);
        }
    }

    for (Long64_t i = 0; i < lNEntries; i++)
    {
        tTree->GetEntry(i);
        if (su32AntiEventIndex.find(lu32EventIndex) == su32AntiEventIndex.end())
        {
            tAntiTree->Fill();
        }
    }

    tAntiTree->Write();
    tAntiFile->Close();
    // delete tAntiFile;
    // tAntiFile = nullptr;
}

void Visualization::SetTPCTypes(TPCType type)
{
    if (type == kSmallTPC)
    {
        umChannelMaps = {
            {0, "Y55"},   {1, "X55"},   {2, "Y53"},   {3, "X53"},   {4, "Y57"},   {5, "X57"},   {6, "Y59"},
            {7, "X59"},   {8, "Y47"},   {9, "X47"},   {10, "Y45"},  {11, "X45"},  {12, "Y49"},  {13, "X49"},
            {14, "Y51"},  {15, "X51"},  {16, "Y39"},  {17, "X39"},  {18, "Y37"},  {19, "X37"},  {20, "Y41"},
            {21, "X41"},  {22, "Y43"},  {23, "X43"},  {24, "Y31"},  {25, "X31"},  {26, "Y29"},  {27, "X29"},
            {28, "Y33"},  {29, "X33"},  {30, "Y35"},  {31, "X35"},  {32, "Y21"},  {33, "X21"},  {34, "Y23"},
            {35, "X23"},  {36, "Y27"},  {37, "X27"},  {38, "Y25"},  {39, "X25"},  {40, "Y19"},  {41, "X19"},
            {42, "Y09"},  {43, "X09"},  {44, "Y17"},  {45, "X17"},  {46, "Y15"},  {47, "X15"},  {48, "Y05"},
            {49, "X05"},  {50, "Y07"},  {51, "X07"},  {52, "Y13"},  {53, "X13"},  {54, "Y11"},  {55, "X11"},
            {56, "Y01"},  {57, "X01"},  {58, "Y03"},  {59, "X03"},  {60, "A2"},   {61, "A0"},   {62, "A3"},
            {63, "A1"},   {64, "Y56"},  {65, "X56"},  {66, "Y52"},  {67, "X58"},  {68, "Y58"},  {69, "Y54"},
            {70, "A4"},   {71, "A6"},   {72, "A7"},   {73, "Y48"},  {74, "X48"},  {75, "A5"},   {76, "X52"},
            {77, "X50"},  {78, "Y50"},  {79, "X54"},  {80, "Y38"},  {81, "X38"},  {82, "Y40"},  {83, "X44"},
            {84, "Y44"},  {85, "Y42"},  {86, "X46"},  {87, "Y46"},  {88, "Y32"},  {89, "Y34"},  {90, "X34"},
            {91, "X32"},  {92, "X40"},  {93, "X36"},  {94, "Y36"},  {95, "X42"},  {96, "Y26"},  {97, "X26"},
            {98, "Y22"},  {99, "X28"},  {100, "Y28"}, {101, "Y24"}, {102, "X30"}, {103, "Y30"}, {104, "Y20"},
            {105, "Y16"}, {106, "X16"}, {107, "X20"}, {108, "X22"}, {109, "X18"}, {110, "Y18"}, {111, "X24"},
            {112, "Y06"}, {113, "X06"}, {114, "X08"}, {115, "Y12"}, {116, "X12"}, {117, "Y10"}, {118, "X14"},
            {119, "Y14"}, {120, "Y00"}, {121, "X02"}, {122, "Y02"}, {123, "X00"}, {124, "Y08"}, {125, "X04"},
            {126, "Y04"}, {127, "X10"}};
    }
    else if (type == kBigTPC)
    {
        umChannelMaps = {
            {0, "Y04"},   {1, "X04"},   {2, "Y06"},   {3, "X06"},   {4, "Y03"},   {5, "X03"},   {6, "Y01"},
            {7, "X01"},   {8, "A03"},   {9, "A02"},   {10, "Y28"},  {11, "A08"},  {12, "Y11"},  {13, "X11"},
            {14, "Y09"},  {15, "X09"},  {16, "Y35"},  {17, "X34"},  {18, "Y36"},  {19, "X36"},  {20, "Y33"},
            {21, "X32"},  {22, "Y30"},  {23, "X29"},  {24, "A11"},  {25, "X42"},  {26, "Y55"},  {27, "X55"},
            {28, "Y40"},  {29, "X39"},  {30, "Y38"},  {31, "X37"},  {32, "Y47"},  {33, "X47"},  {34, "Y50"},
            {35, "X50"},  {36, "Y54"},  {37, "X54"},  {38, "Y52"},  {39, "X52"},  {40, "Y45"},  {41, "X45"},
            {42, "Y22"},  {43, "X22"},  {44, "Y44"},  {45, "X44"},  {46, "A13"},  {47, "A12"},  {48, "Y19"},
            {49, "X19"},  {50, "Y21"},  {51, "X21"},  {52, "Y27"},  {53, "X27"},  {54, "Y24"},  {55, "X24"},
            {56, "Y14"},  {57, "X14"},  {58, "Y17"},  {59, "X17"},  {60, "Y13"},  {61, "X13"},  {62, "A05"},
            {63, "A04"},  {64, "Y05"},  {65, "X05"},  {66, "Y08"},  {67, "X02"},  {68, "Y02"},  {69, "Y07"},
            {70, "X00"},  {71, "Y00"},  {72, "A01"},  {73, "Y12"},  {74, "X12"},  {75, "A00"},  {76, "X08"},
            {77, "X10"},  {78, "Y10"},  {79, "X07"},  {80, "Y34"},  {81, "X35"},  {82, "Y32"},  {83, "X30"},
            {84, "Y29"},  {85, "Y31"},  {86, "X28"},  {87, "A09"},  {88, "Y41"},  {89, "Y39"},  {90, "X40"},
            {91, "X41"},  {92, "X33"},  {93, "X38"},  {94, "Y37"},  {95, "X31"},  {96, "Y53"},  {97, "X53"},
            {98, "Y49"},  {99, "A14"},  {100, "A15"}, {101, "Y51"}, {102, "A10"}, {103, "Y42"}, {104, "Y48"},
            {105, "Y43"}, {106, "X43"}, {107, "X48"}, {108, "X49"}, {109, "X46"}, {110, "Y46"}, {111, "X51"},
            {112, "Y20"}, {113, "X20"}, {114, "X23"}, {115, "Y26"}, {116, "X26"}, {117, "Y25"}, {118, "A06"},
            {119, "A07"}, {120, "Y15"}, {121, "X16"}, {122, "Y16"}, {123, "X15"}, {124, "Y23"}, {125, "X18"},
            {126, "Y18"}, {127, "X25"}};
    }
    else if (type == kBigCentreTPC)
    {
        umChannelMaps = {
            {0, "X62"},   {1, "X58"},   {2, "X63"},   {3, "X57"},   {4, "X61"},   {5, "X59"},   {6, "X60"},
            {7, "A6"},    {8, "X66"},   {9, "X54"},   {10, "X67"},  {11, "X53"},  {12, "X65"},  {13, "X55"},
            {14, "X64"},  {15, "X56"},  {16, "X70"},  {17, "X50"},  {18, "X71"},  {19, "X49"},  {20, "X69"},
            {21, "X51"},  {22, "X68"},  {23, "X52"},  {24, "X74"},  {25, "X46"},  {26, "X75"},  {27, "X45"},
            {28, "X73"},  {29, "X47"},  {30, "X72"},  {31, "X48"},  {32, "X79"},  {33, "X41"},  {34, "X78"},
            {35, "X42"},  {36, "X76"},  {37, "X44"},  {38, "X77"},  {39, "X43"},  {40, "X80"},  {41, "X40"},
            {42, "X85"},  {43, "X35"},  {44, "X81"},  {45, "X39"},  {46, "X82"},  {47, "X38"},  {48, "X87"},
            {49, "X33"},  {50, "X86"},  {51, "X34"},  {52, "X83"},  {53, "X37"},  {54, "X84"},  {55, "X36"},
            {56, "X89"},  {57, "X31"},  {58, "X88"},  {59, "X32"},  {60, ""},     {61, "Y30"},  {62, ""},
            {63, "X30"},  {64, "Y62"},  {65, "Y59"},  {66, "Y64"},  {67, ""},     {68, "Y61"},  {69, "Y63"},
            {70, ""},     {71, "A3"},   {72, "Y60"},  {73, "Y66"},  {74, "Y55"},  {75, "A12"},  {76, "Y57"},
            {77, "Y56"},  {78, "Y65"},  {79, "Y58"},  {80, "Y71"},  {81, "Y50"},  {82, "Y70"},  {83, "Y53"},
            {84, "Y68"},  {85, "Y69"},  {86, "Y54"},  {87, "Y67"},  {88, "Y74"},  {89, "Y73"},  {90, "Y48"},
            {91, "Y47"},  {92, "Y51"},  {93, "Y49"},  {94, "Y72"},  {95, "Y52"},  {96, "Y77"},  {97, "Y44"},
            {98, "Y79"},  {99, "Y45"},  {100, "Y76"}, {101, "Y78"}, {102, "Y46"}, {103, "Y75"}, {104, "Y80"},
            {105, "Y82"}, {106, "Y39"}, {107, "Y41"}, {108, "Y42"}, {109, "Y40"}, {110, "Y81"}, {111, "Y43"},
            {112, "Y87"}, {113, "Y34"}, {114, "Y35"}, {115, "Y84"}, {116, "Y37"}, {117, "Y85"}, {118, "Y38"},
            {119, "Y83"}, {120, "A11"}, {121, "Y32"}, {122, "Y89"}, {123, "Y31"}, {124, "Y86"}, {125, "Y33"},
            {126, "Y88"}, {127, "Y36"}};
    }
}

void Visualization::SetChannelWaveformParam(const ParamChannelWaveform &paramChannelWaveform)
{
    u16ChannelIndex = paramChannelWaveform.pu16ChannelIndex;
    u16BeginNum = paramChannelWaveform.pu16BeginNum;
    u16FigureNum = paramChannelWaveform.pu16FigureNum;
}

void Visualization::SetEventWaveformParam(const ParamEventWaveform &paramEventWaveform)
{
    u64EventIndex = paramEventWaveform.pu64EventIndex;
    bIsAllChannel = paramEventWaveform.pbIsAllChannel;
}

void Visualization::SetMapParam(const ParamMap &paramMap)
{
    dMapDistance = paramMap.pdDistance;
}

void Visualization::SetTrackParam(const ParamTrack &paramTrack)
{
    u64EventIndex = paramTrack.pu64EventIndex;
}

void Visualization::SetSpectrumParam(const ParamSpectrum &paramSpectrum)
{
    dLowEnergyCut = paramSpectrum.pdLEnergyCut;
    dHighEnergyCut = paramSpectrum.pdHEnergyCut;
}

void Visualization::SetSigmaParam(const ParamSigma &paramSigma)
{
    bMapChannel = paramSigma.pbMapChannel;
}

void Visualization::DrawChannelWaveform()
{
    if (u16ChannelIndex >= U8CHANNELNUMS)
    {
        emit SignalVisualization({0, "Channel index is out of range.\n"});
        return;
    }
    if (u16BeginNum >= u64NumOfEntries)
    {
        emit SignalVisualization({0, "Begin number is out of range.\n"});
        return;
    }
    if (u16FigureNum == 0)
    {
        emit SignalVisualization({0, "Figure number is zero.\n"});
        return;
    }
    if (umChannelWaves.empty())
    {
        std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
        std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
        std::map<uint32_t, uint32_t>().swap(mEventEnergy);

        tTreeReader->Restart();
        // TTreeReaderValue<uint16_t*> raADCdata(*tTreeReader, "ADCdata[1024]");
        TTreeReaderArray<uint16_t> raADCdata(*tTreeReader, "ADCdata");
        TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");
        TTreeReaderValue<uint16_t> rPeakOfSignal(*tTreeReader, "PeakOfSignal");
        TTreeReaderValue<uint16_t> rPeak2PeakOfSignal(*tTreeReader, "Peak2PeakOfSignal");
        TTreeReaderValue<uint16_t> rMeanOfBaseline(*tTreeReader, "MeanOfBaseline");

        umChannelWaves.reserve(U8CHANNELNUMS);
        umChannelPeak2PeakOfSignal.reserve(U8CHANNELNUMS);
        umChannelPeakOfSignal.reserve(U8CHANNELNUMS);
        umChannelMeanBaseline.reserve(U8CHANNELNUMS);

        u64CurrentEntry = 0;
        while (tTreeReader->Next())
        {
            // std::cout << "Channel index: " << *rChannelIndex << " ADC data: " << raADCdata.At(1) << std::endl;
            umChannelWaves[*rChannelIndex].push_back(std::vector<uint16_t>(raADCdata.begin(), raADCdata.end()));
            umChannelPeak2PeakOfSignal[*rChannelIndex].push_back(*rPeak2PeakOfSignal);
            umChannelPeakOfSignal[*rChannelIndex].push_back(*rPeakOfSignal);
            umChannelMeanBaseline[*rChannelIndex].push_back(*rMeanOfBaseline);
            u64CurrentEntry++;
            emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
        }
        emit SignalVisualization({100, "Reading channel waveform finished.\n"});
    }

    if (umChannelWaves[u16ChannelIndex].size() < (u16BeginNum + u16FigureNum))
    {
        emit SignalVisualization({0, "Channel index is out of range.\n"});
        return;
    }

    tCanvasWidget->GetCanvas()->cd();
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();

    // tCanvas->cd();
    TMultiGraph *tMultiGraph = new TMultiGraph();
    tMultiGraph->SetName("CWMG");

    TGraph *tGraph[ADCPOINTS];
    TLatex *tLatex = new TLatex();

    double dMax = 0.0;
    double dMin = 2000.0;

    for (int i = u16BeginNum; i < std::min(static_cast<uint16_t>(u16BeginNum + u16FigureNum),
                                           static_cast<uint16_t>(umChannelWaves[u16ChannelIndex].size()));
         i++)
    {
        tGraph[i - u16BeginNum] = new TGraph(ADCPOINTS);
        for (int j = 0; j < ADCPOINTS; j++)
        {
            tGraph[i - u16BeginNum]->SetPoint(j, static_cast<double>(j) * 0.025,
                                              static_cast<double>(umChannelWaves[u16ChannelIndex][i][j]) / 2048.0 *
                                                  1000.0);
            // std::cout << "Channel index: " << u16ChannelIndex << " Begin number: " << i << " ADC data: " <<
            // umChannelWaves[u16ChannelIndex][i][j] << std::endl;
        }
        if (TMath::MaxElement(ADCPOINTS, tGraph[i - u16BeginNum]->GetY()) > dMax)
        {
            dMax = TMath::MaxElement(ADCPOINTS, tGraph[i - u16BeginNum]->GetY());
        }
        if (TMath::MinElement(ADCPOINTS, tGraph[i - u16BeginNum]->GetY()) < dMin)
        {
            dMin = TMath::MinElement(ADCPOINTS, tGraph[i - u16BeginNum]->GetY());
        }

        tLatex->SetText(
            (ADCPOINTS - 1) * 0.025,
            static_cast<double>(umChannelMeanBaseline[u16ChannelIndex][i] + umChannelPeakOfSignal[u16ChannelIndex][i]) /
                2048.0 * 1000.0,
            Form("Peak to peak: %4.2f mV",
                 static_cast<double>(umChannelPeak2PeakOfSignal[u16ChannelIndex][i]) / 2048.0 * 1000.0));
        tLatex->SetTextSize(0.025);
        tLatex->SetTextAlign(31);
        tGraph[i - u16BeginNum]->SetLineWidth(1);
        tGraph[i - u16BeginNum]->SetTitle(Form("%d", i));

        tMultiGraph->Add(tGraph[i - u16BeginNum]);
    }
    tMultiGraph->GetXaxis()->SetLimits(0, ADCPOINTS * 0.025);
    tMultiGraph->SetMaximum(dMax);
    tMultiGraph->SetMinimum(dMin);
    tMultiGraph->SetTitle(Form("Channel %d Signal; Time [us]; Amplitude [mV]", u16ChannelIndex));
    tMultiGraph->GetXaxis()->CenterTitle();
    tMultiGraph->GetYaxis()->CenterTitle();

    if (u16FigureNum == 1)
    {
        tMultiGraph->Draw("AL PMC PLC");
        tLatex->Draw();
    }
    else if (u16FigureNum > 1)
    {
        tMultiGraph->Draw("AL FB PLC PMC 3D");
    }
    else
    {
        emit SignalVisualization({0, "Figure number is invalid.\n"});
        return;
    }

    // tTree->Draw("au16ADCdata[pParamChannelWaveform.pu16ChannelIndex]", "u32EventIndex ==
    // pParamChannelWaveform.pu16BeginNum", "l");
    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_Channel" + std::to_string(u16ChannelIndex) + "_Begin" + std::to_string(u16BeginNum) +
                  "_Figure" + std::to_string(u16FigureNum) + ".png";
}

void Visualization::DrawEventWaveform()
{
    if (umEventChannelWaves.empty())
    {
        std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
        std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
        std::map<uint32_t, uint32_t>().swap(mEventEnergy);

        tTreeReader->Restart();
        // TTreeReaderValue<uint16_t*> raADCdata(*tTreeReader, "ADCdata[1024]");
        TTreeReaderArray<uint16_t> raADCdata(*tTreeReader, "ADCdata");
        TTreeReaderValue<uint32_t> rEventIndex(*tTreeReader, "EventIndex");
        TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");

        u64CurrentEntry = 0;
        while (tTreeReader->Next())
        {
            umEventChannelWaves[*rEventIndex][umChannelMaps[*rChannelIndex]] =
                std::vector<uint16_t>(raADCdata.begin(), raADCdata.end());
            // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << " Channel name: "
            // << umChannelMaps[*rChannelIndex] << std::endl;
            if (umChannelMaps[*rChannelIndex][0] == 'X')
            {
                umEventChannelXWaves[*rEventIndex][umChannelMaps[*rChannelIndex]] =
                    std::vector<uint16_t>(raADCdata.begin(), raADCdata.end());
            }
            else if (umChannelMaps[*rChannelIndex][0] == 'Y')
            {
                umEventChannelYWaves[*rEventIndex][umChannelMaps[*rChannelIndex]] =
                    std::vector<uint16_t>(raADCdata.begin(), raADCdata.end());
                // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << " Channel
                // name: " << umChannelMaps[*rChannelIndex] << std::endl;
            }
            else if (umChannelMaps[*rChannelIndex][0] == 'A')
            {
                umEventChannelAWaves[*rEventIndex][umChannelMaps[*rChannelIndex]] =
                    std::vector<uint16_t>(raADCdata.begin(), raADCdata.end());
            }
            else
            {
                // std::cerr << "Warning: Channel name is not valid!" << std::endl;
            }
            u64CurrentEntry++;
            emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
        }
        emit SignalVisualization({100, "Reading event waveform finished.\n"});
    }

    if (umEventChannelWaves[u64EventIndex].empty())
    {
        emit SignalVisualization({0, "Event index is out of range.\n"});
        return;
    }

    tCanvasWidget->GetCanvas()->cd();
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();
    // tCanvas->cd();

    double dMax = 0.0;
    double dMin = 2000.0;

    if (bIsAllChannel)
    {
        tCanvasWidget->GetCanvas()->cd(0);
        tCanvasWidget->GetCanvas()->Clear();
        TPad *tPadA = new TPad("tPadA", "tPadA", 0.0, 0.0, 0.5, 1.0, 0, 0);
        tPadA->Draw();
        TPad *tPadF = new TPad("tPadF", "tPadF", 0.5, 0.0, 1.0, 1.0, 0, 0);
        tPadF->Draw();

        TMultiGraph *tMultiGraphA = new TMultiGraph();
        TGraph *tGraphA[ADCPOINTS];

        dMax = 0.0;
        dMin = 2000.0;
        for (const auto &item : umEventChannelAWaves[u64EventIndex])
        {
            tGraphA[std::stoi(item.first.substr(1))] = new TGraph(ADCPOINTS);
            for (int i = 0; i < ADCPOINTS; i++)
            {
                tGraphA[std::stoi(item.first.substr(1))]->SetPoint(
                    i, static_cast<double>(i) * 0.025, static_cast<double>(item.second[i]) / 2048.0 * 1000.0);
            }
            if (TMath::MaxElement(ADCPOINTS, tGraphA[std::stoi(item.first.substr(1))]->GetY()) > dMax)
            {
                dMax = TMath::MaxElement(ADCPOINTS, tGraphA[std::stoi(item.first.substr(1))]->GetY());
            }
            if (TMath::MinElement(ADCPOINTS, tGraphA[std::stoi(item.first.substr(1))]->GetY()) < dMin)
            {
                dMin = TMath::MinElement(ADCPOINTS, tGraphA[std::stoi(item.first.substr(1))]->GetY());
            }
            tGraphA[std::stoi(item.first.substr(1))]->SetLineWidth(1);
            tGraphA[std::stoi(item.first.substr(1))]->SetTitle(item.first.c_str());

            tMultiGraphA->Add(tGraphA[std::stoi(item.first.substr(1))]);
        }
        tMultiGraphA->SetTitle(Form("Event %d Y Signal; Time [us]; Amplitude [mV]", u64EventIndex));
        tMultiGraphA->GetXaxis()->CenterTitle();
        tMultiGraphA->GetYaxis()->CenterTitle();
        tMultiGraphA->GetXaxis()->SetLimits(0, 1024 * 0.025);
        tMultiGraphA->SetMaximum(dMax);
        tMultiGraphA->SetMinimum(dMin);
        tPadA->cd();
        tMultiGraphA->Draw("AL FB PLC PMC 3D");
        // tCanvas->cd(0);
        TMultiGraph *tMultiGraph = new TMultiGraph();
        tMultiGraph->SetName("EWMG");
        TGraph *tGraph[ADCPOINTS];

        for (const auto &item : umEventChannelWaves[u64EventIndex])
        {
            tGraph[std::stoi(item.first.substr(1))] = new TGraph(ADCPOINTS);
            for (int i = 0; i < ADCPOINTS; i++)
            {
                tGraph[std::stoi(item.first.substr(1))]->SetPoint(
                    i, static_cast<double>(i) * 0.025, static_cast<double>(item.second[i]) / 2048.0 * 1000.0);
            }
            if (TMath::MaxElement(ADCPOINTS, tGraph[std::stoi(item.first.substr(1))]->GetY()) > dMax)
            {
                dMax = TMath::MaxElement(ADCPOINTS, tGraph[std::stoi(item.first.substr(1))]->GetY());
            }
            if (TMath::MinElement(ADCPOINTS, tGraph[std::stoi(item.first.substr(1))]->GetY()) < dMin)
            {
                dMin = TMath::MinElement(ADCPOINTS, tGraph[std::stoi(item.first.substr(1))]->GetY());
            }
            tGraph[std::stoi(item.first.substr(1))]->SetLineWidth(1);
            tGraph[std::stoi(item.first.substr(1))]->SetTitle(item.first.c_str());

            tMultiGraph->Add(tGraph[std::stoi(item.first.substr(1))]);
        }
        tMultiGraph->SetTitle(Form("Event %d Signal; Time [us]; Amplitude [mV]", u64EventIndex));
        tMultiGraph->GetXaxis()->CenterTitle();
        tMultiGraph->GetYaxis()->CenterTitle();
        tMultiGraph->GetXaxis()->SetLimits(0, 1024 * 0.025);
        tMultiGraph->SetMaximum(dMax);
        tMultiGraph->SetMinimum(dMin);
        tPadF->cd();
        tMultiGraph->Draw("AL FB PLC PMC 3D");
    }
    else
    {
        tCanvasWidget->GetCanvas()->cd(0);
        tCanvasWidget->GetCanvas()->Clear();
        // tCanvas->cd(0);
        // tCanvas->cd(0);
        TPad *tPadX = new TPad("tPadX", "tPadX", 0.0, 0.0, 0.5, 1.0, 0, 0);
        tPadX->Draw();
        TPad *tPadY = new TPad("tPadY", "tPadY", 0.5, 0.0, 1.0, 1.0, 0, 0);
        tPadY->Draw();

        TMultiGraph *tMultiGraphX = new TMultiGraph();
        TGraph *tGraphX[ADCPOINTS];

        dMax = 0.0;
        dMin = 2000.0;
        for (const auto &item : umEventChannelXWaves[u64EventIndex])
        {
            tGraphX[std::stoi(item.first.substr(1))] = new TGraph(ADCPOINTS);
            for (int i = 0; i < ADCPOINTS; i++)
            {
                tGraphX[std::stoi(item.first.substr(1))]->SetPoint(
                    i, static_cast<double>(i) * 0.025, static_cast<double>(item.second[i]) / 2048.0 * 1000.0);
            }
            if (TMath::MaxElement(ADCPOINTS, tGraphX[std::stoi(item.first.substr(1))]->GetY()) > dMax)
            {
                dMax = TMath::MaxElement(ADCPOINTS, tGraphX[std::stoi(item.first.substr(1))]->GetY());
            }
            if (TMath::MinElement(ADCPOINTS, tGraphX[std::stoi(item.first.substr(1))]->GetY()) < dMin)
            {
                dMin = TMath::MinElement(ADCPOINTS, tGraphX[std::stoi(item.first.substr(1))]->GetY());
            }
            tGraphX[std::stoi(item.first.substr(1))]->SetLineWidth(1);
            tGraphX[std::stoi(item.first.substr(1))]->SetTitle(item.first.c_str());

            tMultiGraphX->Add(tGraphX[std::stoi(item.first.substr(1))]);
        }
        tMultiGraphX->SetTitle(Form("Event %d X Signal; Time [us]; Amplitude [mV]", u64EventIndex));
        tMultiGraphX->GetXaxis()->CenterTitle();
        tMultiGraphX->GetYaxis()->CenterTitle();
        tMultiGraphX->GetXaxis()->SetLimits(0, 1024 * 0.025);
        tMultiGraphX->SetMaximum(dMax);
        tMultiGraphX->SetMinimum(dMin);
        tPadX->cd();
        tMultiGraphX->Draw("AL FB PLC PMC 3D");

        TMultiGraph *tMultiGraphY = new TMultiGraph();
        TGraph *tGraphY[ADCPOINTS];

        dMax = 0.0;
        dMin = 2000.0;
        for (const auto &item : umEventChannelYWaves[u64EventIndex])
        {
            tGraphY[std::stoi(item.first.substr(1))] = new TGraph(ADCPOINTS);
            for (int i = 0; i < ADCPOINTS; i++)
            {
                tGraphY[std::stoi(item.first.substr(1))]->SetPoint(
                    i, static_cast<double>(i) * 0.025, static_cast<double>(item.second[i]) / 2048.0 * 1000.0);
            }
            if (TMath::MaxElement(ADCPOINTS, tGraphY[std::stoi(item.first.substr(1))]->GetY()) > dMax)
            {
                dMax = TMath::MaxElement(ADCPOINTS, tGraphY[std::stoi(item.first.substr(1))]->GetY());
            }
            if (TMath::MinElement(ADCPOINTS, tGraphY[std::stoi(item.first.substr(1))]->GetY()) < dMin)
            {
                dMin = TMath::MinElement(ADCPOINTS, tGraphY[std::stoi(item.first.substr(1))]->GetY());
            }
            tGraphY[std::stoi(item.first.substr(1))]->SetLineWidth(1);
            tGraphY[std::stoi(item.first.substr(1))]->SetTitle(item.first.c_str());

            tMultiGraphY->Add(tGraphY[std::stoi(item.first.substr(1))]);
        }
        tMultiGraphY->SetTitle(Form("Event %d Y Signal; Time [us]; Amplitude [mV]", u64EventIndex));
        tMultiGraphY->GetXaxis()->CenterTitle();
        tMultiGraphY->GetYaxis()->CenterTitle();
        tMultiGraphY->GetXaxis()->SetLimits(0, 1024 * 0.025);
        tMultiGraphY->SetMaximum(dMax);
        tMultiGraphY->SetMinimum(dMin);
        tPadY->cd();
        tMultiGraphY->Draw("AL FB PLC PMC 3D");
    }

    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_Event" + std::to_string(u64EventIndex) + "_AllChannel.png";
}

void Visualization::DrawTrack()
{
    if (umEventChannelXIndexOfPeak.empty() || umEventChannelYIndexOfPeak.empty())
    {
        std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
        std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
        std::map<uint32_t, uint32_t>().swap(mEventEnergy);

        tTreeReader->Restart();
        TTreeReaderValue<uint32_t> rEventIndex(*tTreeReader, "EventIndex");
        TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");
        // TTreeReaderValue<uint16_t> rIndexOfHalfMax(*tTreeReader, "IndexOfHalfMax");
        TTreeReaderValue<uint16_t> rIndexOfHalfMax(*tTreeReader, "IndexOfPeak");
        TTreeReaderValue<uint16_t> rPeakOfSignal(*tTreeReader, "PeakOfSignal");

        u64CurrentEntry = 0;
        while (tTreeReader->Next())
        {
            if (umChannelMaps[*rChannelIndex][0] == 'X')
            {
                umEventChannelXIndexOfPeak[*rEventIndex][umChannelMaps[*rChannelIndex]].first = *rIndexOfHalfMax;
                umEventChannelXIndexOfPeak[*rEventIndex][umChannelMaps[*rChannelIndex]].second = *rPeakOfSignal;
            }
            else if (umChannelMaps[*rChannelIndex][0] == 'Y')
            {
                umEventChannelYIndexOfPeak[*rEventIndex][umChannelMaps[*rChannelIndex]].first = *rIndexOfHalfMax;
                umEventChannelYIndexOfPeak[*rEventIndex][umChannelMaps[*rChannelIndex]].second = *rPeakOfSignal;
            }
            else
            {
                emit SignalVisualization({-1, "Channel name is not valid.\n"});
                // std::cerr << "Warning: Channel name is not valid!" << std::endl;
            }
            // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << " Channel name: "
            // << umChannelMaps[*rChannelIndex] << " Index of half max: " << *rIndexOfHalfMax << " Peak of signal: " <<
            // *rPeakOfSignal << std::endl;
            u64CurrentEntry++;
            emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
        }
        emit SignalVisualization({100, "Reading track finished.\n"});
    }

    if (umEventChannelXIndexOfPeak[u64EventIndex].empty() || umEventChannelYIndexOfPeak[u64EventIndex].empty())
    {
        emit SignalVisualization({-1, "Current channel is empty"});
        return;
    }

    tCanvasWidget->GetCanvas()->cd();
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();
    tCanvasWidget->CanvasPartition(2, 1, 0.05, 0.05, 0.15, 0.15);
    TPad *tPad[2][1];
    tPad[0][0] = tCanvasWidget->GetPad(0, 0);
    tPad[1][0] = tCanvasWidget->GetPad(1, 0);
    tPad[0][0]->Draw();
    tPad[1][0]->Draw();

    tCanvasWidget->GetCanvas()->cd();
    tPad[0][0]->cd();
    TGraph *tGraphX = new TGraph();
    uint16_t u16MinIndex = 1024;
    uint16_t u16MaxIndex = 0;
    for (const auto &item : umEventChannelXIndexOfPeak[u64EventIndex])
    {
        tGraphX->AddPoint(std::stoi(item.first.substr(1)), item.second.first);
        if (item.second.first < u16MinIndex)
        {
            u16MinIndex = item.second.first;
        }
        if (item.second.first > u16MaxIndex)
        {
            u16MaxIndex = item.second.first;
        }
    }
    tGraphX->GetXaxis()->SetTitleSize(0.05);
    tGraphX->GetYaxis()->SetTitleSize(0.05);
    tGraphX->GetXaxis()->SetLabelSize(0.05);
    tGraphX->GetYaxis()->SetLabelSize(0.05);
    tGraphX->GetXaxis()->CenterTitle();
    tGraphX->GetYaxis()->CenterTitle();
    tGraphX->GetYaxis()->SetTitleOffset(0.9);
    tGraphX->SetMarkerStyle(1);
    tGraphX->SetMarkerSize(1);
    tGraphX->SetTitle("X Track; Channel Index; Index of Half Max");
    if (umEventChannelXIndexOfPeak[u64EventIndex].empty())
    {
        TH1F *oldTH1F = (TH1F *)gROOT->FindObject("h");
        if (oldTH1F != nullptr)
        {
            delete oldTH1F;
        }
        TH1F *h = new TH1F("h", "X Track; Channel Index; Index of Half Max", 60, 0, 60);
        h->SetStats(0);
        h->GetXaxis()->CenterTitle();
        h->Draw();
    }
    else
    {
        tGraphX->Draw("ALP");
    }
    for (const auto &item : umEventChannelXIndexOfPeak[u64EventIndex])
    {
        double x = std::stod(item.first.substr(1));
        double y = item.second.first;
        TMarker *tMarker = new TMarker(x, y, 20);
        TLatex *tLatex = new TLatex(x, y, Form("%4.1f", item.second.second / 2048.0 * 1000.0));
        tLatex->SetTextSize(0.05);
        tLatex->SetTextAlign(31);
        tMarker->SetMarkerColor(kRed);
        tMarker->SetMarkerSize(item.second.second / 1000.0);
        // tMarker->SetMarkerSize(std::sqrt(item.second.second)/10.0);
        tMarker->Draw("PMC");
        tLatex->Draw();
    }

    tCanvasWidget->GetCanvas()->cd();
    tPad[1][0]->cd();
    TGraph *tGraphY = new TGraph();
    for (const auto &item : umEventChannelYIndexOfPeak[u64EventIndex])
    {
        tGraphY->AddPoint(std::stoi(item.first.substr(1)), item.second.first);
        if (item.second.first < u16MinIndex)
        {
            u16MinIndex = item.second.first;
        }
        if (item.second.first > u16MaxIndex)
        {
            u16MaxIndex = item.second.first;
        }
    }
    tGraphY->GetXaxis()->SetTitleSize(0.05);
    tGraphY->GetYaxis()->SetTitleSize(0.05);
    tGraphY->GetXaxis()->SetLabelSize(0.05);
    tGraphY->GetYaxis()->SetLabelSize(0.05);
    tGraphY->GetXaxis()->CenterTitle();
    tGraphY->GetYaxis()->CenterTitle();
    tGraphY->SetMarkerStyle(1);
    tGraphY->SetMarkerSize(1);
    tGraphY->SetTitle("Y Track; Channel Index; Index of Half Max");
    if (umEventChannelYIndexOfPeak[u64EventIndex].empty())
    {
        TH1F *oldTH1F = (TH1F *)gROOT->FindObject("h");
        if (oldTH1F != nullptr)
        {
            delete oldTH1F;
        }
        TH1F *h = new TH1F("h", "Y Track; Channel Index; Index of Half Max", 60, 0, 60);
        h->SetStats(0);
        h->GetXaxis()->CenterTitle();
        h->Draw();
    }
    else
    {
        tGraphY->Draw("ALP");
    }
    for (const auto &item : umEventChannelYIndexOfPeak[u64EventIndex])
    {
        double x = std::stod(item.first.substr(1));
        double y = item.second.first;
        TMarker *tMarker = new TMarker(x, y, 20);
        TLatex *tLatex = new TLatex(x, y, Form("%4.1f", item.second.second / 2048.0 * 1000.0));
        tLatex->SetTextSize(0.05);
        tLatex->SetTextAlign(31);
        tMarker->SetMarkerColor(kRed);
        tMarker->SetMarkerSize(item.second.second / 1000.0);
        // tMarker->SetMarkerSize(std:sqrt(item.second.second) / 10.0);
        tMarker->Draw("PMC");
        tLatex->Draw();
    }
    // tGraphX->GetXaxis()->SetRangeUser(-0.5, 60.5);
    // tGraphY->GetXaxis()->SetRangeUser(-0.5, 60.5);
    // tGraphX->SetMaximum(1024);
    // tGraphY->SetMaximum(1024);
    // tGraphX->SetMinimum(0);
    // tGraphY->SetMinimum(0);
    tGraphX->SetMaximum(u16MaxIndex + 10);
    tGraphY->SetMaximum(u16MaxIndex + 10);
    tGraphX->SetMinimum(u16MinIndex - 10);
    tGraphY->SetMinimum(u16MinIndex - 10);

    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_Event" + std::to_string(u64EventIndex) + "_Track.png";
}

void Visualization::DrawMap()
{
    if (umEventMap.empty())
    {
        u64NumOfEvents = 0;
        std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
        std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
        std::map<uint32_t, uint32_t>().swap(mEventEnergy);

        tTreeReader->Restart();
        TTreeReaderValue<uint32_t> rEventIndex(*tTreeReader, "EventIndex");
        TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");
        // TTreeReaderValue<uint16_t> rIndexOfHalfMax(*tTreeReader, "IndexOfHalfMax");
        TTreeReaderValue<uint16_t> rIndexOfHalfMax(*tTreeReader, "IndexOfPeak");

        u64CurrentEntry = 0;
        while (tTreeReader->Next())
        {
            // std::cout << "Event index: " << *rEventIndex << " Channel index: " << umChannelMaps[*rChannelIndex] << "
            // Index of half max: " << static_cast<int>(*rIndexOfHalfMax) << std::endl;
            if (umEventMapLast.find(*rEventIndex) == umEventMapLast.end() ||
                umEventMapSecLast.find(*rEventIndex) == umEventMapSecLast.end())
            {
                if (umChannelMaps[*rChannelIndex][0] == 'X')
                {
                    // umEventMap[*rEventIndex].first = std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    umEventMapLast[*rEventIndex].first =
                        std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    umEventMapSecLast[*rEventIndex].first =
                        std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << " Channel
                    // name: " << umChannelMaps[*rChannelIndex] << " Index of half max: " << *rIndexOfHalfMax <<
                    // std::endl; emit SignalVisualization({ 0, (std::string("Channel X ") +
                    // umChannelMaps[*rChannelIndex]).c_str() });
                }
                else if (umChannelMaps[*rChannelIndex][0] == 'Y')
                {
                    // umEventMap[*rEventIndex].second = std::make_pair(umChannelMaps[*rChannelIndex],
                    // *rIndexOfHalfMax);
                    umEventMapLast[*rEventIndex].second =
                        std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    umEventMapSecLast[*rEventIndex].second =
                        std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << " Channel
                    // name: " << umChannelMaps[*rChannelIndex] << " Index of half max: " << *rIndexOfHalfMax <<
                    // std::endl; emit SignalVisualization({ 0, (std::string("Channel Y ") +
                    // umChannelMaps[*rChannelIndex]).c_str() });
                }
                else
                {
                    // std::cerr << "Warning: Channel name is not valid!" << std::endl;
                    emit SignalVisualization({-1, "Channel name is not valid.\n"});
                }
                u64NumOfEvents++;
            }
            else
            {
                if (umChannelMaps[*rChannelIndex][0] == 'X')
                {
                    if (umEventMapLast[*rEventIndex].first.second < *rIndexOfHalfMax)
                    {
                        // umEventMap[*rEventIndex].first = std::make_pair(umChannelMaps[*rChannelIndex],
                        // *rIndexOfHalfMax);
                        umEventMapSecLast[*rEventIndex].first = umEventMapLast[*rEventIndex].first;
                        umEventMapLast[*rEventIndex].first =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                        // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << "
                        // Channel name: " << umChannelMaps[*rChannelIndex] << " Index of half max: " <<
                        // *rIndexOfHalfMax << std::endl;
                    }
                    else if (umEventMapSecLast[*rEventIndex].first.second < *rIndexOfHalfMax)
                    {
                        umEventMapSecLast[*rEventIndex].first =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    }
                    else if (umEventMapLast[*rEventIndex].first.second == umEventMapSecLast[*rEventIndex].first.second)
                    {
                        umEventMapSecLast[*rEventIndex].first =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    }
                }
                else if (umChannelMaps[*rChannelIndex][0] == 'Y')
                {
                    if (umEventMapLast[*rEventIndex].second.second < *rIndexOfHalfMax)
                    {
                        // umEventMap[*rEventIndex].second = std::make_pair(umChannelMaps[*rChannelIndex],
                        // *rIndexOfHalfMax);
                        umEventMapSecLast[*rEventIndex].second = umEventMapLast[*rEventIndex].second;
                        umEventMapLast[*rEventIndex].second =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                        // std::cout << "Event index: " << *rEventIndex << " Channel index: " << *rChannelIndex << "
                        // Channel name: " << umChannelMaps[*rChannelIndex] << " Index of half max: " <<
                        // *rIndexOfHalfMax << std::endl;
                    }
                    else if (umEventMapSecLast[*rEventIndex].second.second < *rIndexOfHalfMax)
                    {
                        umEventMapSecLast[*rEventIndex].second =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    }
                    else if (umEventMapLast[*rEventIndex].second.second ==
                             umEventMapSecLast[*rEventIndex].second.second)
                    {
                        umEventMapSecLast[*rEventIndex].second =
                            std::make_pair(umChannelMaps[*rChannelIndex], *rIndexOfHalfMax);
                    }
                }
                else
                {
                    // std::cerr << "Warning: Channel name is not valid!" << std::endl;
                    // emit SignalVisualization({ 0, "Channel name is not valid.\n" });
                }
            }
            u64CurrentEntry++;
            emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
        }
        emit SignalVisualization({100, "Reading map finished.\n"});
    }
    std::cout << "Number of events: " << u64NumOfEvents << std::endl;

    // double dStripInterval = 2.667;
    if (dMaxDriftTime != 0)
    {
        double dFieldCageHeight = 56.0;
        double dDriftSpeed = dFieldCageHeight / 1000.0 / dMaxDriftTime;
        double dExtendHeight = dMapDistance / 1000.0 / dDriftSpeed / 25e-9;
        std::cout << "Drift speed: " << dDriftSpeed << " m/s" << std::endl;
        std::cout << "Extend height: " << dExtendHeight << " time points" << std::endl;
        int iEY = static_cast<int>(dExtendHeight);

        // std::cout << "Number of events: " << u64NumOfEvents << std::endl;
        for (int i = 0; i < 2 * umEventMapLast.size(); i++)
        {
            try
            {
                if (umEventMapLast.find(i) == umEventMapLast.end() ||
                    umEventMapSecLast.find(i) == umEventMapSecLast.end())
                {
                    throw std::out_of_range("Event index is out of range.");
                }
                // std::cout << "Position 1" << std::endl;
                int iXX = std::stoi(umEventMapLast[i].first.first.substr(1)) -
                          std::stoi(umEventMapSecLast[i].first.first.substr(1));
                // std::cout << "Position 2" << std::endl;
                int iXY = umEventMapLast[i].first.second - umEventMapSecLast[i].first.second;
                // std::cout << "Position 3" << std::endl;
                int iYX = std::stoi(umEventMapLast[i].second.first.substr(1)) -
                          std::stoi(umEventMapSecLast[i].second.first.substr(1));
                // std::cout << "Position 4" << std::endl;
                int iYY = umEventMapLast[i].second.second - umEventMapSecLast[i].second.second;
                // std::cout << "Position 5" << std::endl;
                if (iXY == 0 || iYY == 0)
                {
                    throw std::runtime_error("Division by zero");
                }
                int iX =
                    static_cast<int>(static_cast<double>(iEY) * static_cast<double>(iXX) / static_cast<double>(iXY)) +
                    std::stoi(umEventMapLast[i].first.first.substr(1));
                // std::cout << "Position 6" << std::endl;
                int iY =
                    static_cast<int>(static_cast<double>(iEY) * static_cast<double>(iYX) / static_cast<double>(iYY)) +
                    std::stoi(umEventMapLast[i].second.first.substr(1));
                // std::cout << "Position 7" << std::endl;
                umEventMap[i].first = std::make_pair("X" + std::to_string(iX), umEventMapLast[i].first.second);
                // std::cout << "Position 8" << std::endl;
                umEventMap[i].second = std::make_pair("Y" + std::to_string(iY), umEventMapLast[i].second.second);
                // std::cout << "Number of events: " << u64NumOfEvents << std::endl;
            }
            catch (const std::runtime_error &e)
            {
                umEventMap[i].first = umEventMapLast[i].first;
                umEventMap[i].second = umEventMapLast[i].second;
            }
            catch (const std::out_of_range &e)
            {
                continue;
            }
        }
    }
    else
    {
        umEventMap = umEventMapLast;
        std::cout << "Drift time is zero." << std::endl;
    }
    std::cout << "Number of events: " << u64NumOfEvents << std::endl;
    std::cout << "Event Map Last Number: " << umEventMapLast.size() << std::endl;

    tCanvasWidget->GetCanvas()->cd();
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetRightMargin(0.15);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();
    // tCanvas->cd();

    TH2I *oldH2 = (TH2I *)gROOT->FindObject("h2");
    if (oldH2 != nullptr)
    {
        delete oldH2;
    }
    TH2I *h2 = nullptr;
    if (h2 != nullptr)
    {
        h2 = nullptr;
    }
    if (eTPCType == kBigTPC)
    {
        h2 = new TH2I("h2", "Event Map; X Channel; Y Channel", 56, 0, 56, 56, 0, 56);
    }
    else if (eTPCType == kBigCentreTPC)
    {
        h2 = new TH2I("h2", "Event Map; X Channel; Y Channel", 60, 30, 90, 60, 30, 90);
    }
    else if (eTPCType == kSmallTPC)
    {
        h2 = new TH2I("h2", "Event Map; X Channel; Y Channel", 60, 0, 60, 60, 0, 60);
    }
    h2->SetStats(0);
    h2->GetXaxis()->CenterTitle();
    h2->GetYaxis()->CenterTitle();
    h2->SetTitle((std::to_string(u64NumOfEvents) + " Events Hit Map").c_str());
    h2->GetXaxis()->SetTitle("X Channel");
    h2->GetYaxis()->SetTitle("Y Channel");

    for (const auto &item : umEventMap)
    {
        if ((item.second.first.first != "" && item.second.second.first != ""))
        // if ((item.second.first.first != "" && item.second.second.first != "") && (item.second.first.second ==
        // item.second.second.second))
        {
            h2->Fill(std::stoi(item.second.first.first.substr(1)), std::stoi(item.second.second.first.substr(1)));
            // std::cout << "Event index: " << item.first << " X channel: " << item.second.first.first << " Y channel: "
            // << item.second.second.first << " Index of half Max: " << item.second.first.second << ", " <<
            // item.second.second.second << std::endl;
        }
    }
    for (int i = 1; i <= h2->GetNbinsX(); ++i)
    {
        for (int j = 1; j <= h2->GetNbinsY(); ++j)
        {
            Int_t bin = h2->GetBin(i, j);
        }
    }

    // TObject* tObj = tFile->Get("h2");
    // if (tObj)
    //{
    //     tFile->Delete("h2;*");
    // }

    gStyle = new TStyle();
    gStyle->SetPalette(kRainBow);
    h2->SetStats(kTRUE);
    // h2->Smooth(5, "k5b");
    tCanvasWidget->GetCanvas()->SetRealAspectRatio();
    h2->Draw("COLZ");
    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_Map.png";
}

void Visualization::DrawSpectrum()
{
    if (mEventEnergy.empty())
    {
        std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
        std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
        std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
        std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
        std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
        std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
        std::map<uint32_t, uint32_t>().swap(mEventEnergy);

        tTreeReader->Restart();
        TTreeReaderValue<uint32_t> rEventIndex(*tTreeReader, "EventIndex");
        TTreeReaderValue<uint16_t> rPeakOfSignal(*tTreeReader, "PeakOfSignal");

        u64CurrentEntry = 0;
        while (tTreeReader->Next())
        {
            if (mEventEnergy.find(*rEventIndex) != mEventEnergy.end())
            {
                mEventEnergy[*rEventIndex] += *rPeakOfSignal;
            }
            else
            {
                mEventEnergy[*rEventIndex] = *rPeakOfSignal;
            }
            u64CurrentEntry++;
            emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
        }
        emit SignalVisualization({100, "Reading spectrum finished.\n"});
    }
    auto uMaxEnergy = std::max_element(mEventEnergy.begin(), mEventEnergy.end(),
                                       [](const std::pair<uint32_t, uint32_t> &p1,
                                          const std::pair<uint32_t, uint32_t> &p2) { return p1.second < p2.second; })
                          ->second;
    auto uMinEnergy = std::min_element(mEventEnergy.begin(), mEventEnergy.end(),
                                       [](const std::pair<uint32_t, uint32_t> &p1,
                                          const std::pair<uint32_t, uint32_t> &p2) { return p1.second < p2.second; })
                          ->second;
    if (dHighEnergyCut != 0.0)
    {
        uMaxEnergy = dHighEnergyCut;
    }
    if (dLowEnergyCut != 0.0)
    {
        uMinEnergy = dLowEnergyCut;
    }

    TH1F *oldTH1F = (TH1F *)gROOT->FindObject("h1");
    if (oldTH1F != nullptr)
    {
        delete oldTH1F;
    }
    // TH1D *h1 = new TH1D("h1", "Spectrum; Energy [ADC code]; Counts", 1024, 0, 128 * 4096);
    TH1D *h1 = new TH1D("h1", "Spectrum; Energy [ADC code]; Counts", (uMaxEnergy - uMinEnergy - 1) / 100, uMinEnergy,
                        uMaxEnergy);

    h1->SetStats(0);
    h1->GetXaxis()->CenterTitle();
    h1->GetXaxis()->SetTitleSize(0.04);
    h1->GetXaxis()->SetLabelSize(0.04);
    h1->GetYaxis()->CenterTitle();
    h1->GetYaxis()->SetTitleSize(0.04);
    h1->GetYaxis()->SetLabelSize(0.04);

    // h1->SetFillColor(38);
    h1->SetLineColor(38);
    h1->SetLineWidth(2);
    h1->SetMarkerStyle(20);
    h1->SetMarkerColor(38);
    h1->SetMarkerSize(1.5);

    for (const auto &item : mEventEnergy)
    {
        double energy = item.second;
        if (dLowEnergyCut != 0.0 && energy < dLowEnergyCut)
            continue;
        if (dHighEnergyCut != 0.0 && energy > dHighEnergyCut)
            continue;
        h1->Fill(item.second);
    }

    // TF1 *f1 = new TF1("f1", fAntiLanGau, uMinEnergy, uMaxEnergy, 4);
    TF1 *f1 =
        new TF1("f1", "[0]*TMath::Landau(2*[1] - x, [1], [2]) * TMath::Gaus(x, [3], [4])", uMinEnergy, uMaxEnergy);
    f1->SetNpx(uMaxEnergy - uMinEnergy);
    // TF1 *f1 = new TF1("f1", fConvILandauGaus, uMinEnergy, uMaxEnergy, 6);
    // TF1 *f1 = new TF1("f1", "landau", uMinEnergy, uMaxEnergy, 3);

    double initialLandauMPV = (static_cast<double>(uMaxEnergy) + static_cast<double>(uMinEnergy)) / 2;
    double initialLandauSigma = (static_cast<double>(uMaxEnergy) - static_cast<double>(uMinEnergy)) / 10;
    // f1->SetParameters(1000, 8000, 580000, 400);
    // f1->SetParameters( 85, 390, 804713, 25 );
    f1->SetParameter(0, h1->GetMaximum());
    f1->SetParameter(1, initialLandauMPV);
    f1->SetParameter(2, initialLandauSigma);
    f1->SetParameter(3, initialLandauMPV);
    f1->SetParameter(4, initialLandauSigma);

    // f1->SetParLimits(0, 0, 100);     // Amplitude of Landau
    // f1->SetParLimits(1, uMinEnergy, uMaxEnergy); // MPV of Landau
    // f1->SetParLimits(2, 0.001, 500);     // Sigma of Landau
    // f1->SetParLimits(3, uMinEnergy, uMaxEnergy);     // MPV of Gaussian
    // f1->SetParLimits(4, 0.001, 500); // Sigma of Gaussian
    // f1->SetParLimits(5, 0.001, 500);     // Sigma of Gaussian

    f1->SetLineColor(kRed);

    int iFitStatus = h1->Fit(f1, "R");

    if (iFitStatus != 0)
    {
        emit SignalVisualization({-1, ("Fitting failed." + std::to_string(iFitStatus)).c_str()});
    }

    // Retrieve fit parameters and their uncertainties
    double p0 = f1->GetParameter(0);
    double p0Error = f1->GetParError(0);
    double p1 = f1->GetParameter(1);
    double p1Error = f1->GetParError(1);
    double p2 = f1->GetParameter(2);
    double p2Error = f1->GetParError(2);
    double p3 = f1->GetParameter(3);
    double p3Error = f1->GetParError(3);
    double p4 = f1->GetParameter(4);
    double p4Error = f1->GetParError(4);

    // Calculate energy resolution
    double mpv = p3;
    double FWHM = p4 * 2.35482;
    double energyResolution = FWHM / mpv * 100;

    // Create TPaveText with fit parameters and energy resolution
    TPaveText *pt = new TPaveText(0.6, 0.6, 0.9, 0.9, "brNDC");
    pt->SetFillColor(0);
    pt->AddText(("Energy Resolution: " + std::to_string(energyResolution) + "%").c_str());
    pt->AddText(("p0 = " + std::to_string(p0) + " +/- " + std::to_string(p0Error)).c_str());
    pt->AddText(("p1 = " + std::to_string(p1) + " +/- " + std::to_string(p1Error)).c_str());
    pt->AddText(("p2 = " + std::to_string(p2) + " +/- " + std::to_string(p2Error)).c_str());
    pt->AddText(("p3 = " + std::to_string(p3) + " +/- " + std::to_string(p3Error)).c_str());
    pt->AddText(("p4 = " + std::to_string(p4) + " +/- " + std::to_string(p4Error)).c_str());

    tCanvasWidget->GetCanvas()->cd();
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();

    h1->Draw();
    f1->Draw("SAME");
    pt->Draw();
    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_Spectrum.png";
}

void Visualization::DrawMeanSigma()
{
    std::unordered_map<uint8_t, double[3]>().swap(umMeanAndSigmaOfBase);
    std::unordered_map<int, std::vector<std::vector<uint16_t>>>().swap(umChannelWaves);
    std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeak2PeakOfSignal);
    std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelPeakOfSignal);
    std::unordered_map<int, std::vector<uint16_t>>().swap(umChannelMeanBaseline);
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelWaves);
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelXWaves);
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelYWaves);
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>>().swap(umEventChannelAWaves);
    std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelXIndexOfPeak);
    std::unordered_map<uint32_t, std::map<std::string, IntPair>>().swap(umEventChannelYIndexOfPeak);
    std::unordered_map<uint32_t, StringIntPair>().swap(umEventMap);
    std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapLast);
    std::unordered_map<uint32_t, StringIntPair>().swap(umEventMapSecLast);
    std::map<uint32_t, uint32_t>().swap(mEventEnergy);

    tTreeReader->Restart();
    TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");
    TTreeReaderValue<uint16_t> rMeanOfBaseline(*tTreeReader, "MeanOfBaseline");
    TTreeReaderValue<double> rSigmaOfBaseline(*tTreeReader, "SigmaOfBaseline");

    umMeanAndSigmaOfBase.reserve(U8CHANNELNUMS);
    u64CurrentEntry = 0;
    while (tTreeReader->Next())
    {
        umMeanAndSigmaOfBase[*rChannelIndex][0] += *rMeanOfBaseline;
        umMeanAndSigmaOfBase[*rChannelIndex][1] +=
            (*rSigmaOfBaseline) * (*rSigmaOfBaseline) * (ADCPOINTS - 1) / ADCPOINTS;
        /*umMeanAndSigmaOfBase[*rChannelIndex][1] += (*rSigmaOfBaseline) * (*rSigmaOfBaseline) * (ADCPOINTS - 1);*/
        /*umMeanAndSigmaOfBase[*rChannelIndex][1] += (*rSigmaOfBaseline);*/
        umMeanAndSigmaOfBase[*rChannelIndex][2] += 1;
        u64CurrentEntry++;
        emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
    }
    emit SignalVisualization({100, "Reading mean and sigma finished.\n"});
    if (umMeanAndSigmaOfBase.empty())
    {
        emit SignalVisualization({0, "Mean and sigma is empty.\n"});
        return;
    }

    tCanvasWidget->GetCanvas()->cd(0);
    tCanvasWidget->GetCanvas()->Clear();
    tCanvasWidget->GetCanvas()->SetBorderMode(0);
    tCanvasWidget->GetCanvas()->SetFillColor(0);
    tCanvasWidget->GetCanvas()->SetGrid();

    if (bMapChannel)
    {
        TPad *tPad1 = new TPad("tPadM", "tPadM", 0.0, 0.0, 0.25, 1.0, 0, 0);
        tPad1->Draw();
        TPad *tPad2 = new TPad("tPadX", "tPadX", 0.25, 0.0, 0.5, 1.0, 0, 0);
        tPad2->Draw();
        TPad *tPad3 = new TPad("tPadY", "tPadY", 0.5, 0.0, 0.75, 1.0, 0, 0);
        tPad3->Draw();
        TPad *tPad4 = new TPad("tPadA", "tPadA", 0.75, 0.0, 1.0, 1.0, 0, 0);
        tPad4->Draw();

        tPad1->cd();
        TGraphErrors *tGraphMean = new TGraphErrors();
        int pointIndex = 0;
        for (auto &item : umMeanAndSigmaOfBase)
        {
            item.second[0] = item.second[0] / item.second[2];
            tGraphMean->SetPoint(pointIndex, item.first, item.second[0]);
            // tGraphMean->SetPointError(pointIndex, 0,
            //                           std::sqrt(item.second[1] * ADCPOINTS / (ADCPOINTS - 1)) / item.second[2]);
            pointIndex++;
        }
        tTreeReader->Restart();
        while (tTreeReader->Next())
        {
            umMeanAndSigmaOfBase[*rChannelIndex][1] += (*rMeanOfBaseline - umMeanAndSigmaOfBase[*rChannelIndex][0]) *
                                                       (*rMeanOfBaseline - umMeanAndSigmaOfBase[*rChannelIndex][0]);
        }
        tGraphMean->SetMarkerStyle(27);
        tGraphMean->SetMarkerSize(1);
        tGraphMean->SetTitle("Mean and Standard Deviation of Baseline for Each Channel");
        tGraphMean->GetXaxis()->SetTitle("Channel Index");
        tGraphMean->GetXaxis()->CenterTitle();
        tGraphMean->GetYaxis()->SetTitle("Value");
        tGraphMean->GetYaxis()->CenterTitle();
        tGraphMean->Draw("AP pmc plc");

        TGraph *tXGraphSigma = new TGraph();
        TGraph *tYGraphSigma = new TGraph();
        TGraph *tAGraphSigma = new TGraph();
        double dMaxSigma = 0;
        double dMinSigma = 1e+308;
        int iXPointIndex = 0, iYPointIndex = 0, iAPointIndex = 0;
        for (const auto &item : umMeanAndSigmaOfBase)
        {
            int iChannelIndex = 0;
            double dValue = 0.0;
            try
            {
                iChannelIndex = std::stoi(umChannelMaps[item.first].substr(1));
                /*dValue = std::sqrt(item.second[1] / (item.second[2] * ADCPOINTS - 1));*/
                dValue = std::sqrt(ADCPOINTS * item.second[1] / (item.second[2] * ADCPOINTS - 1));
                /*dValue = item.second[1] / item.second[2];*/
            }
            catch (const std::exception &e)
            {
                std::cerr << "Empty Channel Index: " << e.what() << std::endl;
                continue;
            }
            if (umChannelMaps[item.first].substr(0, 1) == "X")
            {
                tXGraphSigma->SetPoint(iXPointIndex, iChannelIndex, dValue);
                iXPointIndex++;
            }
            else if (umChannelMaps[item.first].substr(0, 1) == "Y")
            {
                tYGraphSigma->SetPoint(iYPointIndex, iChannelIndex, dValue);
                iYPointIndex++;
            }
            else if (umChannelMaps[item.first].substr(0, 1) == "A")
            {
                tAGraphSigma->SetPoint(iAPointIndex, iChannelIndex, dValue);
                // std::cout << "X: " << iChannelIndex << " Y: " << dValue << std::endl;
                iAPointIndex++;
            }
            if (dValue > dMaxSigma)
            {
                dMaxSigma = dValue;
            }
            if (dValue < dMinSigma)
            {
                dMinSigma = dValue;
            }
        }
        int iXMaxChannel = tXGraphSigma->GetXaxis()->GetXmax();
        int iXMinChannel = tXGraphSigma->GetXaxis()->GetXmin();
        int iYMaxChannel = tYGraphSigma->GetXaxis()->GetXmax();
        int iYMinChannel = tYGraphSigma->GetXaxis()->GetXmin();
        int iAMaxChannel = tAGraphSigma->GetXaxis()->GetXmax();
        int iAMinChannel = tAGraphSigma->GetXaxis()->GetXmin();
        if (gROOT->FindObject("hx"))
            delete gROOT->FindObject("hx");
        if (gROOT->FindObject("hy"))
            delete gROOT->FindObject("hy");
        if (gROOT->FindObject("ha"))
            delete gROOT->FindObject("ha");
        TH1F *tXHSigma = new TH1F("hx", "", iXMaxChannel + 1 - iXMinChannel, iXMinChannel, iXMaxChannel + 1);
        TH1F *tYHSigma = new TH1F("hy", "", iYMaxChannel + 1 - iYMinChannel, iYMinChannel, iYMaxChannel + 1);
        TH1F *tAHSigma = new TH1F("ha", "", iAMaxChannel + 1 - iAMinChannel, iAMinChannel, iAMaxChannel + 1);
        // std::cout << "XMinChannel: " << iXMinChannel << std::endl;
        // std::cout << "XMaxChannel: " << iXMaxChannel << std::endl;
        // std::cout << "YMinChannel: " << iYMinChannel << std::endl;
        // std::cout << "YMaxChannel: " << iYMaxChannel << std::endl;
        // std::cout << "AMinChannel: " << iAMinChannel << std::endl;
        // std::cout << "AMaxChannel: " << iAMaxChannel << std::endl;
        for (int i = 0; i < tXGraphSigma->GetN(); i++)
        {
            double x, y;
            tXGraphSigma->GetPoint(i, x, y);
            // std::cout << " ********************* " << std::endl;
            // std::cout << "X: " << x << " Y: " << y << std::endl;
            tXHSigma->SetBinContent(x - iXMinChannel + 1, y);
            tYGraphSigma->GetPoint(i, x, y);
            // std::cout << "X: " << x << " Y: " << y << std::endl;
            // std::cout << " ********************* " << std::endl;
            tYHSigma->SetBinContent(x - iYMinChannel + 1, y);
        }
        for (int i = 0; i < tAGraphSigma->GetN(); i++)
        {
            double x, y;
            tAGraphSigma->GetPoint(i, x, y);
            // std::cout << " ********************* " << std::endl;
            // std::cout << "X: " << x << " Y: " << y << std::endl;
            tAHSigma->SetBinContent(x - iAMinChannel + 1, y);
        }
        tPad2->cd();
        // tXGraphSigma->SetMarkerStyle(1);
        // tXGraphSigma->SetMarkerSize(1);
        // tXGraphSigma->SetFillColor(38);
        // tXGraphSigma->SetTitle("Standard Deviation of Baseline for X Channel");
        // tXGraphSigma->GetXaxis()->SetTitle("Channel Index");
        // tXGraphSigma->GetXaxis()->CenterTitle();
        // tXGraphSigma->GetYaxis()->SetTitle("Value");
        // tXGraphSigma->GetYaxis()->CenterTitle();
        // tXGraphSigma->SetMinimum(dMinSigma);
        // tXGraphSigma->SetMaximum(dMaxSigma * 1.05);
        // tXGraphSigma->Draw("AB pmc plc");
        tXHSigma->SetFillColor(38);
        tXHSigma->SetTitle("Standard Deviation of Baseline for X Channel");
        tXHSigma->GetXaxis()->SetTitle("Channel Index");
        tXHSigma->GetXaxis()->CenterTitle();
        tXHSigma->GetYaxis()->SetTitle("Value");
        tXHSigma->GetYaxis()->CenterTitle();
        // tXHSigma->GetXaxis()->SetRangeUser(iMinChannel - 1, iMaxChannel + 2);
        tXHSigma->SetMinimum(dMinSigma * 0.85);
        tXHSigma->SetMaximum(dMaxSigma * 1.05);
        tXHSigma->SetStats(kFALSE);
        tXHSigma->Draw("B");
        tPad2->Modified();
        tPad2->Update();

        tPad3->cd();
        // tYGraphSigma->SetMarkerStyle(1);
        // tYGraphSigma->SetMarkerSize(1);
        // tYGraphSigma->SetFillColor(38);
        // tYGraphSigma->SetTitle("Standard Deviation of Baseline for Y Channel");
        // tYGraphSigma->GetXaxis()->SetTitle("Channel Index");
        // tYGraphSigma->GetXaxis()->CenterTitle();
        // tYGraphSigma->GetYaxis()->SetTitle("Value");
        // tYGraphSigma->GetYaxis()->CenterTitle();
        // tYGraphSigma->SetMinimum(dMinSigma);
        // tYGraphSigma->SetMaximum(dMaxSigma * 1.05);
        // tYGraphSigma->Draw("AB pmc plc");
        tYHSigma->SetFillColor(38);
        tYHSigma->SetTitle("Standard Deviation of Baseline for Y Channel");
        tYHSigma->GetXaxis()->SetTitle("Channel Index");
        tYHSigma->GetXaxis()->CenterTitle();
        tYHSigma->GetYaxis()->SetTitle("Value");
        tYHSigma->GetYaxis()->CenterTitle();
        // tYHSigma->GetXaxis()->SetRange(-1, iMaxChannel - iMinChannel + 2);
        tYHSigma->SetMinimum(dMinSigma * 0.85);
        tYHSigma->SetMaximum(dMaxSigma * 1.05);
        tYHSigma->SetStats(kFALSE);
        tYHSigma->Draw("B");
        tPad3->Update();
        tPad3->Modified();
        // tYGraphSigma->GetYaxis()->SetLabelOffset(999); // 隐藏左侧 Y 轴刻度
        // tYGraphSigma->GetYaxis()->SetTitleOffset(1.5);

        tPad4->cd();
        // tYGraphSigma->SetMarkerStyle(1);
        // tYGraphSigma->SetMarkerSize(1);
        // tYGraphSigma->SetFillColor(38);
        // tYGraphSigma->SetTitle("Standard Deviation of Baseline for Y Channel");
        // tYGraphSigma->GetXaxis()->SetTitle("Channel Index");
        // tYGraphSigma->GetXaxis()->CenterTitle();
        // tYGraphSigma->GetYaxis()->SetTitle("Value");
        // tYGraphSigma->GetYaxis()->CenterTitle();
        // tYGraphSigma->SetMinimum(dMinSigma);
        // tYGraphSigma->SetMaximum(dMaxSigma * 1.05);
        // tYGraphSigma->Draw("AB pmc plc");
        tAHSigma->SetFillColor(38);
        tAHSigma->SetTitle("Standard Deviation of Baseline for A Channel");
        tAHSigma->GetXaxis()->SetTitle("Channel Index");
        tAHSigma->GetXaxis()->CenterTitle();
        tAHSigma->GetYaxis()->SetTitle("Value");
        tAHSigma->GetYaxis()->CenterTitle();
        // tYHSigma->GetXaxis()->SetRange(-1, iMaxChannel - iMinChannel + 2);
        tAHSigma->SetMinimum(dMinSigma * 0.85);
        tAHSigma->SetMaximum(dMaxSigma * 1.05);
        tAHSigma->SetStats(kFALSE);
        tAHSigma->Draw("B");
        tPad4->Update();
        tPad4->Modified();
    }
    else
    {
        TPad *tPad1 = new TPad("tPadM", "tPadM", 0.0, 0.0, 0.5, 1.0, 0, 0);
        tPad1->Draw();
        TPad *tPad2 = new TPad("tPadS", "tPadS", 0.5, 0.0, 1.0, 1.0, 0, 0);
        tPad2->Draw();

        tPad1->cd();
        TGraphErrors *tGraphMean = new TGraphErrors();
        int pointIndex = 0;
        for (auto &item : umMeanAndSigmaOfBase)
        {
            item.second[0] = item.second[0] / item.second[2];
            tGraphMean->SetPoint(pointIndex, item.first, item.second[0]);
            // tGraphMean->SetPointError(pointIndex, 0,
            //                           std::sqrt(item.second[1] * ADCPOINTS / (ADCPOINTS - 1)) / item.second[2]);
            pointIndex++;
        }
        tTreeReader->Restart();
        while (tTreeReader->Next())
        {
            umMeanAndSigmaOfBase[*rChannelIndex][1] += (*rMeanOfBaseline - umMeanAndSigmaOfBase[*rChannelIndex][0]) *
                                                       (*rMeanOfBaseline - umMeanAndSigmaOfBase[*rChannelIndex][0]);
        }
        tGraphMean->SetMarkerStyle(27);
        tGraphMean->SetMarkerSize(1);
        tGraphMean->SetTitle("Mean and Standard Deviation of Baseline for Each Channel");
        tGraphMean->GetXaxis()->SetTitle("Channel Index");
        tGraphMean->GetXaxis()->CenterTitle();
        tGraphMean->GetYaxis()->SetTitle("Value");
        tGraphMean->GetYaxis()->CenterTitle();
        tGraphMean->Draw("AP pmc plc");
        tPad1->Update();

        tPad2->cd();
        TGraph *tGraphSigma = new TGraph();
        pointIndex = 0;
        for (const auto &item : umMeanAndSigmaOfBase)
        {
            tGraphSigma->SetPoint(pointIndex, item.first,
                                  std::sqrt(ADCPOINTS * item.second[1] / (item.second[2] * ADCPOINTS - 1)));
            pointIndex++;
        }
        tGraphSigma->SetMarkerStyle(1);
        tGraphSigma->SetMarkerSize(1);
        tGraphSigma->SetFillColor(38);
        tGraphSigma->SetTitle("Standard Deviation of Baseline for Each Channel");
        tGraphSigma->GetXaxis()->SetTitle("Channel Index");
        tGraphSigma->GetXaxis()->CenterTitle();
        tGraphSigma->GetYaxis()->SetTitle("Value");
        tGraphSigma->GetYaxis()->CenterTitle();
        tGraphSigma->Draw("AB pmc plc");
        tPad2->Update();
    }

    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_MeanSigma.png";
}

void Visualization::DrawDriftTime()
{
    tTreeReader->Restart();
    TTreeReaderValue<uint32_t> rEventIndex(*tTreeReader, "EventIndex");
    // TTreeReaderValue<uint8_t> rChannelIndex(*tTreeReader, "ChannelIndex");
    TTreeReaderValue<uint16_t> rIndexOfRiseTime(*tTreeReader, "IndexOfPeak");

    std::map<uint32_t, std::pair<uint16_t, uint16_t>> mDriftTime;

    u64CurrentEntry = 0;
    while (tTreeReader->Next())
    {
        if (mDriftTime.find(*rEventIndex) == mDriftTime.end())
        {
            mDriftTime[*rEventIndex] = std::make_pair(*rIndexOfRiseTime, *rIndexOfRiseTime);
        }
        else
        {
            mDriftTime[*rEventIndex].first = std::max(mDriftTime[*rEventIndex].first, *rIndexOfRiseTime);
            mDriftTime[*rEventIndex].second = std::min(mDriftTime[*rEventIndex].second, *rIndexOfRiseTime);
        }
        // std::cout << "Drift time: " << *rIndexOfRiseTime << std::endl;
        u64CurrentEntry++;
        emit SignalVisualization({static_cast<double>(u64CurrentEntry) * 100 / u64NumOfEntries, ""});
    }
    emit SignalVisualization({100, "Reading drift time finished.\n"});
    TH1F *oldTH1F = (TH1F *)gROOT->FindObject("h1");
    if (oldTH1F != nullptr)
    {
        delete oldTH1F;
    }
    TH1F *h1 = new TH1F("h1", "Drift Time Distribution; Drift Time [us]; Counts", 1023, 0, 1024.0 * 0.025);

    for (const auto &item : mDriftTime)
    {
        if (item.second.first - item.second.second != 0)
            h1->Fill((static_cast<float>(item.second.first) - static_cast<float>(item.second.second)) * 0.025);
        // if (item.second.first - item.second.second == 0)
        //{
        //     std::cout << "Event index: " << item.first << " Drift time: " << item.second.first - item.second.second
        //     << std::endl;
        // }
    }
    // h1->Fill(*rIndexOfRiseTime);
    // std::cout << "Max: " << h1->GetMaximumBin()*0.025 << std::endl;
    dMaxDriftTime = h1->GetMaximumBin() * 25e-9;
    h1->Draw();
    tCanvasWidget->GetCanvas()->Update();
    sFigureName = sDataFileNam + "_DriftTime.png";
}

void Visualization::DrawTest()
{
    tCanvasWidget->GetCanvas()->cd();

    TPad *p1 = new TPad("p1", "p1", 0.0, 0.0, 0.5, 1.0, 0, 0, 0);
    // p1->SetRightMargin(0);
    p1->Draw();

    TPad *p2 = new TPad("p2", "p2", 0.5, 0.0, 1.0, 1.0, 0, 0, 0);
    p2->Draw();
    TMultiGraph *tMultiGraphX = new TMultiGraph();
    TGraph *tGraph[60];
    for (int i = 0; i < 60; i++)
    {
        tGraph[i] = new TGraph(100);
        for (int j = 0; j < 100; j++)
        {
            tGraph[i]->SetPoint(j, static_cast<double>(j) * 0.025, static_cast<double>(i) / 2048.0 * 1000.0);
        }
        tGraph[i]->SetLineWidth(1);
        tGraph[i]->SetTitle(std::to_string(i).c_str());
        tMultiGraphX->Add(tGraph[i]);
    }
    tMultiGraphX->SetTitle("Event X Signals; Time [us]; Amplitude [mV]");
    tMultiGraphX->GetYaxis()->CenterTitle();
    tMultiGraphX->GetXaxis()->CenterTitle();
    tMultiGraphX->GetYaxis()->SetTitleOffset(2.2);
    p1->cd();
    tMultiGraphX->Draw("a fb l pmc plc 3d");

    TH2F *oldH2F = (TH2F *)gROOT->FindObject("h1");
    if (oldH2F != nullptr)
    {
        delete oldH2F;
    }
    TH2F *h2 = new TH2F("h1", "Test", 60, -5, 5, 60, -5, 5);
    TF2 *xyg = new TF2("xyg", "xygaus", -5, 5, -5, 5);
    xyg->SetParameters(1, 0, 2, 0, 2);
    h2->FillRandom("xyg");
    h2->GetXaxis()->CenterTitle();
    h2->GetYaxis()->CenterTitle();
    p2->cd();
    h2->Draw();

    tCanvasWidget->GetCanvas()->Update();
}

void Visualization::PrintCanvas()
{
    tCanvas = new TCanvas("c1", "c1", tCanvasWidget->width(), tCanvasWidget->height());
    tCanvas->cd();
    tCanvasWidget->GetCanvas()->DrawClonePad();
    tCanvas->SaveAs(sFigureName.c_str());
}

void Visualization::PrintCanvas(const std::string &sFigName)
{
    tCanvas = new TCanvas("c1", "c1", tCanvasWidget->width(), tCanvasWidget->height());
    tCanvas->cd();
    tCanvasWidget->GetCanvas()->DrawClonePad();
    tCanvas->SaveAs(sFigName.c_str());
}

Double_t Visualization::fLandau(Double_t x, const Double_t *par)
{
    // Calculate the value of the Landau function
    // par[0] = amplitude
    // par[1] = MPV (Most Probable Value)
    // par[2] = sigma
    return par[0] * TMath::Landau(par[1] - x, par[1], par[2], true);
}

Double_t Visualization::fGaussian(Double_t x, const Double_t *par)
{
    // Calculate the value of the Gaussian function
    // par[0] = amplitude
    // par[1] = mean
    // par[2] = sigma
    return par[0] * exp(-0.5 * ((x - par[1]) / par[2]) * ((x - par[1]) / par[2])) / (par[2] * sqrt(2 * TMath::Pi()));
}

Double_t Visualization::fConvILandauGaus(Double_t *x, Double_t *par)
{
    // Landau parameters
    const Double_t parL[3] = {par[0], par[1], par[2]};

    // Gaussian parameters
    const Double_t parG[3] = {par[3], par[4], par[5]};

    // Integration limits
    Double_t lowerLimit = x[0] - 10 * parG[2];
    Double_t upperLimit = x[0] + 10 * parG[2];

    // Integrate the product of the Landau and Gaussian functions
    ROOT::Math::IntegratorOneDim integrator;
    auto integrand = [&](double t) -> double {
        double landauVal = fLandau(t, parL);
        double gaussVal = fGaussian(x[0] - t, parG);
        return landauVal * gaussVal;
    };

    ROOT::Math::Functor1D wf(integrand);

    integrator.SetFunction(wf);
    double result = integrator.Integral(lowerLimit, upperLimit);

    return result;
};

// Function to calculate the convolution of a Landau and a Gaussian distribution
Double_t Visualization::fAntiLanGau(Double_t *x, Double_t *par)
{
    // Numerical constants
    const Double_t invsq2pi = 0.3989422804014; // (2 pi)^(-1/2)
    const Double_t mpshift = -0.22278298;      // Landau maximum location shift

    // Control constants
    const Double_t np = 200.0; // number of convolution steps
    const Double_t sc = 5.0;   // convolution extends to +-sc Gaussian sigmas

    // Variables
    Double_t sum = 0.0;
    Double_t mpc = par[1] - mpshift * par[0]; // MP shift correction
    Double_t x0 = 2 * mpc - x[0];             // Flip operation
    Double_t xlow = x0 - sc * par[3];         // Range of convolution integral
    Double_t xupp = x0 + sc * par[3];
    Double_t step = (xupp - xlow) / np;

    // Convolution integral of Landau and Gaussian by sum
    for (Double_t i = 1.0; i <= np / 2; i++)
    {
        Double_t xx = xlow + (i - 0.5) * step;
        Double_t fland = TMath::Landau(xx, mpc, par[0]) / par[0];
        sum += fland * TMath::Gaus(x0, xx, par[3]);

        xx = xupp - (i - 0.5) * step;
        fland = TMath::Landau(xx, mpc, par[0]) / par[0];
        sum += fland * TMath::Gaus(x0, xx, par[3]);
    }

    return par[2] * step * sum * invsq2pi / par[3];
};
