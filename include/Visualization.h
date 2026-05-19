#pragma once

#include <RtypesCore.h>
#include <TF1.h>
#include <TFile.h>
#include <TTreeReader.h>
#include <cstdint>
#include <qobject.h>
// #include "Config.h"
#include "DataAnalysis.h"
#include "TCanvasWidget.h"

struct VisualizationSignal
{
    double dProgress;
    QString sMessage;
};

struct ParamVisualization
{
    TCanvasWidget *ptCanvasWidget;
    std::string psDataFileName;
    // bool pbIsBig;
    TPCType pTPCType;
};

struct ParamChannelWaveform
{
    uint16_t pu16ChannelIndex;
    uint16_t pu16BeginNum;
    uint16_t pu16FigureNum;
};

struct ParamEventWaveform
{
    uint64_t pu64EventIndex;
    bool pbIsAllChannel;
};

struct ParamMap
{
    double pdDistance;
};

struct ParamTrack
{
    uint64_t pu64EventIndex;
};

struct ParamSpectrum
{
    double pdLEnergyCut;
    double pdHEnergyCut;
};

struct ParamSigma
{
    bool pbMapChannel;
};

class Visualization : public QObject
{
    Q_OBJECT
  private:
    // std::string sDataFolder = "./";
    std::string sDataFileName = "";
    std::string sDataFileNam = "";
    std::string sRootFileName = "";
    std::string sAntiFileName = "";
    std::string sFigureName = "";

    TFile *tFile = nullptr;
    TFile *tAntiFile = nullptr;
    TTree *tTree = nullptr;
    TTree *tAntiTree = nullptr;
    TTreeReader *tTreeReader = nullptr;
    TCanvasWidget *tCanvasWidget = nullptr;
    TCanvas *tCanvas = nullptr;
    const uint8_t U8CHANNELNUMS = 128;

    uint64_t u64NumOfEntries = 0;
    uint32_t u64NumOfEvents = 0;
    uint64_t u64CurrentEntry = 0;

    uint8_t u8TriggerChannelNumber = 0;
    uint8_t u8ChannelIndex = 0;
#ifndef ADCPOINTS
#define ADCPOINTS 512
#endif
    uint16_t au16ADCdata[ADCPOINTS] = {};
    uint32_t u32EventIndex = 0;
    uint16_t u16MeanOfBaseline = 0;
    double dSigmaOfBaseline = 0.0;
    uint16_t u16PeakOfSignal = 0;
    uint16_t u16Peak2PeakOfSignal = 0;
    uint64_t u64ChargeOfEvent = 0;
    uint16_t u16IndexOfPeak = 0;
    uint16_t u16IndexOfHalfMax = 0;

    uint16_t u16ChannelIndex;
    uint16_t u16BeginNum;
    uint16_t u16FigureNum;
    uint64_t u64EventIndex;
    double dMapDistance;
    double dHighEnergyCut = 0.0;
    double dLowEnergyCut = 0.0;
    bool bIsAllChannel;
    bool bMapChannel = false;
    // bool bIsBig;
    TPCType eTPCType;
    double dMaxDriftTime = 0.0;

    std::unordered_map<uint8_t, double[3]> umMeanAndSigmaOfBase;

    std::unordered_map<int, std::vector<std::vector<uint16_t>>> umChannelWaves;
    std::unordered_map<int, std::vector<uint16_t>> umChannelPeak2PeakOfSignal;
    std::unordered_map<int, std::vector<uint16_t>> umChannelPeakOfSignal;
    std::unordered_map<int, std::vector<uint16_t>> umChannelMeanBaseline;

    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>> umEventChannelWaves;
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>> umEventChannelXWaves;
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>> umEventChannelYWaves;
    std::unordered_map<uint32_t, std::map<std::string, std::vector<uint16_t>>> umEventChannelAWaves;

    typedef std::pair<uint16_t, uint16_t> IntPair;
    std::unordered_map<uint32_t, std::map<std::string, IntPair>> umEventChannelXIndexOfPeak;
    std::unordered_map<uint32_t, std::map<std::string, IntPair>> umEventChannelYIndexOfPeak;

    typedef std::pair<std::pair<std::string, uint16_t>, std::pair<std::string, uint16_t>> StringIntPair;
    std::unordered_map<uint32_t, StringIntPair> umEventMap;
    std::unordered_map<uint32_t, StringIntPair> umEventMapLast;
    std::unordered_map<uint32_t, StringIntPair> umEventMapSecLast;

    std::map<uint32_t, uint32_t> mEventEnergy;

    std::unordered_map<uint8_t, std::string> umChannelMaps;

    void ReadRootFile();
    void SetTPCTypes(TPCType type);
    void SaveAntiTree();

    // static Double_t InverseLandau(Double_t *x, Double_t *par);
    static Double_t fLandau(Double_t x, const Double_t *par);
    static Double_t fGaussian(Double_t x, const Double_t *par);
    static Double_t fConvILandauGaus(Double_t *x, Double_t *par);
    static Double_t fAntiLanGau(Double_t *x, Double_t *par);

  public:
    // Visualization(ParamVisualization& param);
    Visualization();
    ~Visualization();

    void SetDrawOptions(ParamVisualization &param);
    void SetChannelWaveformParam(const ParamChannelWaveform &param);
    void SetEventWaveformParam(const ParamEventWaveform &param);
    void SetMapParam(const ParamMap &param);
    void SetTrackParam(const ParamTrack &param);
    void SetSpectrumParam(const ParamSpectrum &param);
    void SetSigmaParam(const ParamSigma &param);

    void DrawChannelWaveform();
    void DrawEventWaveform();
    void DrawTrack();
    void DrawMap();
    void DrawSpectrum();
    void DrawMeanSigma();
    void DrawDriftTime();
    void DrawTest();

    void PrintCanvas();
    void PrintCanvas(const std::string &sFigName);

  signals:
    void SignalVisualization(const VisualizationSignal &signal);
};
