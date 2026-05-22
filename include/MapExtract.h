#pragma once

#include "TGraph.h"
#include <QMetaType>
#include <QObject>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifndef ADCPOINTS
#define ADCPOINTS 512
#endif

enum TPCTypes
{
    SmallTPC = 0,
    BigTPC = 1,
    BigCentreTPC = 2
};

struct HitPoint
{
    uint8_t Fill = 0;
    uint16_t XPos = 100;
    uint16_t XTime = 0;
    uint16_t YPos = 100;
    uint16_t YTime = 0;
    uint64_t Energy = 0;
    bool Anticoincidence = false;
    int8_t Progress = 0;
    std::string sMessage = "";

    void Reset();
    void Determine(const HitPoint &hitPoint);
};

Q_DECLARE_METATYPE(HitPoint)

struct Packet
{
    uint8_t u8Type = 0;
    uint32_t u32EventID = 0;
    uint8_t u8TrigChaNum = 0;
    uint8_t u8ChannelIndex = 0;
    uint16_t au16ADC[ADCPOINTS] = {};
    uint16_t u16Amplitude = 0;
    uint16_t u16HalfTime = 0;
    uint16_t u16PeakTime = 0;
};

struct Statistics
{
    double mean = 0;
    double sigma = 0;
    double amplitude = 0;
    double startTime = 0;
    double halfTime = 0;
    double peakTime = 0;
    uint16_t peak2Peak = 0;
    double subMean = 0;
    uint16_t min = UINT16_MAX;
    uint16_t max = 0;
};

class MapExtract : public QObject
{
    Q_OBJECT
  public:
    explicit MapExtract(QObject *parent = nullptr);
    ~MapExtract();

    void Setup(const std::string &filename);
    void Start();
    void Stop();
    void UpdateSaturatedSignal(uint16_t (&data)[ADCPOINTS]);

  signals:
    void SignalMapData(const HitPoint &hitPoint);

  private:
    void Producer();
    void Consumer();
    size_t ProcessBlock(std::vector<uint8_t> &data);
    bool ParsePacket(const std::vector<uint8_t> &buffer, size_t &offset, Packet &packet);
    double FindIntersection(TF1 *fitFront, TF1 *fitTail, double xMin, double xMax, double tolerance = 1e-6);
    void SetTPCTypes(TPCTypes type);
    std::array<int, 2> FindSaturationPosition(const uint16_t (&data)[ADCPOINTS], const int threshold);
    template <size_t size> Statistics CalculateStatistics(const uint16_t (&data)[size]);
    bool WaitUntilFileReady(const std::string &sFileName, int iTimeout = 100);

    const uint16_t u16HEADER = 0x55AA;
    const uint16_t u16FOOTER = 0x5AA5;
    const uint8_t u8WVTYPE = 0x40;
    const uint8_t u8TQTYPE = 0x80;
    const uint16_t u16LOW12BITS = 0x0FFF;
    const uint16_t u16HIGH4BITS = 0xF000;
    const uint16_t u16ADCIDENTIFIER = 0xA000;

    std::ifstream ifs;
    std::string sFileName;

    std::vector<uint8_t> vu8Buffer;
    std::vector<uint8_t> vu8Residual;

    std::mutex mutex;
    std::condition_variable cvReady, cvValid;
    std::thread tProducer, tConsumer;
    bool bBufferInUse = false;

    std::atomic<bool> abStopReading = false;
    std::atomic<bool> bFinished = false;

    bool bIsFirstPacket = true;
    Packet pCurrentPacket, pPreviousPacket;

    TGraph *tSaturatedGraph = nullptr;

    std::unordered_map<uint8_t, std::string> umChannelMaps;

    size_t sReadSize = 0;
    size_t sFileSize = 0;

    HitPoint PacketHit, EventHit, ProgressHit;
};
