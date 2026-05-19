#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>
// #include "Config.h"
#include "qobject.h"

#include "TFile.h"
#include "TPoint.h"
#include "TTree.h"

#if defined(_WIN32) || defined(_WIN64)
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

enum TPCType
{
    kSmallTPC = 0,
    kBigTPC = 1,
    kBigCentreTPC = 2
};

struct DataAnalysisSignal
{
    int iProgress;
    QString sMessage;
};

struct ParamExtractData
{
    bool pbIsTriggerMode;
    std::string psDataFileName;
    // bool pbIsBig;
    TPCType pTPCType;
};

struct ParamWriteConfig
{
    bool pbIsTimeCharge;
    int piRiseStep;
    int piCompThres;
    int piTrigChanNum;
    int piTrigDelay;
    int piTrigWait;
    int piDiscSampCycle;
};

struct ParamWriteFilter
{
    double pdSamplePeriod;
    double pdCR_R1_M;
    double pdCR_R2_R;
    double pdCR_C;
    double pdRC1_M;
    double pdRC1_R;
    double pdRC1_C;
    double pdRC2_M;
    double pdRC2_R;
    double pdRC2_C;
    double pdCR_OutputBaseline;
    double pdCR_AdjustBaseline;
};

class DataAnalysis : public QObject
{
    Q_OBJECT
  public:
    DataAnalysis();
    ~DataAnalysis();

    void SetExtractDataParam(const ParamExtractData &param);
    void SetWriteConfigParam(const ParamWriteConfig &param);
    void SetWriteFilterParam(const ParamWriteFilter &param);

    void Dat2Root();
    void ExtractFeatures();
    void SetTPCTypes(TPCType type);
    void AntiCoincidence();
    void WriteConfigFile();
    void WriteFilterFile();

  signals:
    void SignalDataAnalysis(const DataAnalysisSignal &signal);
    // void SignalDataAnalysis(double dProgress);

  private:
    void ReadDataFile();
    void ReadRootFile(std::string rootFileName);
    void FindClosestToHalfMax(const uint16_t *au16ADCdata, size_t sDataSize, uint16_t &u16IndexOfPeak,
                              uint16_t &u16IndexOfHalfMax, const uint16_t &u16MeanOfBaseline);
    void ExtractBaseline();
    void CalIIRFilterCRRParameter(double parameters[3], double Ts, double R1, double R2, double C1);
    void CalIIRFilterCRParameter(double parameters[3], double Ts, double Magnification, double R, double C);
    void CalIIRFilterRCParameter(double parameters[3], double Ts, double Magnification, double R, double C);
    void CalIIRFilterParameter();

    void Decimal2binary(double decimal, int precision, int &binary);
    void Decimal2binary(double decimal, int intPrecision, int decPrecision, int &binary);

    double Distance(const TPoint &p1, const TPoint &p2);
    double CalculatePolylineLengthFromNearest(std::vector<TPoint> &points);
    std::vector<TPoint> CalculatePolylineLengthFromNearest(const std::vector<TPoint> &points, Float_t &totalLength);

    const uint16_t u16HEADER = 0x55AA;
    const uint16_t u16FOOTER = 0x5AA5;
    const uint8_t u8WVTYPE = 0x40;
    const uint8_t u8TQTYPE = 0x80;
    const uint16_t u16LOW12BITS = 0x0FFF;
    const uint16_t u16HIGH4BITS = 0xF000;
    const uint16_t u16ADCIDENTIFIER = 0xA000;
    // const uint8_t u8LOW4BIT = 0x0F;
    const uint8_t u8MaxChannelNumber = 128;

    const uint8_t u8bwHEADER = 16;
    const uint8_t u8bwFOOTER = 16;
    const uint8_t u8bwPACKETSIZE = 16;
    const uint8_t u8bwTYPE = 8;
    const uint8_t u8bwEVENTID = 32;
    const uint8_t u8bwTRIGCHANUM = 8;
    const uint8_t u8bwCHAINDEX = 8;
    const uint8_t u8bwADC = 12;
    const uint8_t u8bwAMPLITUDE = 12;
    const uint8_t u8bwHALFTIME = 12;
    const uint8_t u8bwPEAKTIME = 12;
    const uint8_t u8bwCRC = 32;

    const uint8_t u8BwHEADER = (u8bwHEADER + 7) / 8;
    const uint8_t u8BwFOOTER = (u8bwFOOTER + 7) / 8;
    const uint8_t u8BwPACKETSIZE = (u8bwPACKETSIZE + 7) / 8;
    const uint8_t u8BwTYPE = (u8bwTYPE + 7) / 8;
    const uint8_t u8BwEVENTID = (u8bwEVENTID + 7) / 8;
    const uint8_t u8BwTRIGCHANUM = (u8bwTRIGCHANUM + 7) / 8;
    const uint8_t u8BwCHAINDEX = (u8bwCHAINDEX + 7) / 8;
    const uint8_t u8BwADC = (u8bwADC + 7) / 8;
    const uint8_t u8BwAMPLITUDE = (u8bwAMPLITUDE + 7) / 8;
    const uint8_t u8BwHALFTIME = (u8bwHALFTIME + 7) / 8;
    const uint8_t u8BwPEAKTIME = (u8bwPEAKTIME + 7) / 8;
    const uint8_t u8BwCRC = (u8bwCRC + 7) / 8;

    int iProgress;
    std::string sMessage;
    std::string sMessageTemp;
    std::thread tEmitSignal;
    std::atomic<bool> abStop;
    void EmitSignal();

    std::ifstream ifsDataFile = {};
    std::streamsize ssDataFileSize = 0;
    std::vector<uint8_t> vu8DataBuffer = {};
    uint64_t u64DataBufferIndex = 0;

    TFile *tFile = nullptr;
    TFile *tAntiFile = nullptr;
    TFile *tFeatureFile = nullptr;
    TTree *tTree = nullptr;
    TTree *tAntiTree = nullptr;
    TTree *tFeatureTree = nullptr;

    uint64_t u64NOfPacket = 0;
    uint64_t u64NOfEvent = 0;

    uint16_t u16Header = 0;
    uint16_t u16Footer = 0;
    uint16_t u16PacketSize = 0;
    uint8_t u8Type = 0;
    uint16_t u16PacketNumberSingleEvent = 0;
    uint32_t u32EventID = 0;
    uint32_t u32EventIndex = 0;
    uint32_t u32EventIDReserved = 0;
    uint8_t u8TriggerChannelNumber = 0;
    uint8_t u8ChannelIndex = 0;
    uint16_t u16ADCdata = 0;
#define ADCPOINTS 512
    uint16_t au16ADCdata[ADCPOINTS] = {};
    // std::vector<uint16_t> vu16ADCdata = {};
    uint32_t u32CRC = 0;

    uint16_t u16MeanOfBaseline = 0;
    double dSigmaOfBaseline = 0.0;
    uint16_t u16PeakOfSignal = 0;
    uint16_t u16Peak2PeakOfSignal = 0;
    uint64_t u64ChargeOfEvent = 0;
    uint16_t u16IndexOfPeak = 0;
    uint16_t u16IndexOfHalfMax = 0;

    double dStripSpacing = 2.6667e-3;
    double dSampleCycle = 25.0e-9;
    double dDriftVelocity = 2.5e4;

    std::unordered_map<uint16_t, std::array<double, 3>> umBaseOfChannel = {};
    std::unordered_map<uint8_t, std::string> umChannelMaps;

    bool bIsTriggerMode = false;
    std::string sDataFileName = "";
    std::string sDataFileNam = "";
    std::string sRootFileName = "";

    size_t sSingleDimension = 0;
    size_t sSaturatedADC = 0;
    size_t sShortTrack = 0;
    size_t sLongDriftTime = 0;
    size_t sOutWindow = 0;
    size_t sLeftEvent = 0;

    bool bIsTimeCharge = false;
    // bool bIsBig = false;
    TPCType eTPCType = TPCType::kSmallTPC;
    int iRiseStep = 0;
    int iCompThres = 0;
    int iTrigChanNum = 0;
    int iTrigDelay = 0;
    int iTrigWait = 0;
    int iDiscSampCycle = 0;

    double dSamplePeriod = 0.0;
    double dCR_R1_M = 0.0;
    double dCR_R2_R = 0.0;
    double dCR_C = 0.0;
    double dRC1_M = 0.0;
    double dRC1_R = 0.0;
    double dRC1_C = 0.0;
    double dRC2_M = 0.0;
    double dRC2_R = 0.0;
    double dRC2_C = 0.0;
    double dCR_OutputBaseline = 0.0;
    double dCR_AdjustBaseline = 0.0;

    uint32_t au32IIRFilter[9] = {};
    uint8_t u8IIRFilterSize = 9;
    uint32_t au32Baseline[3] = {};
    uint8_t u8BaselineSize = 3;
};
