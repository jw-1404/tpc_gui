// MapExtract.cpp
#include "MapExtract.h"
#include "TF1.h"
#include <QMetaObject>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <numeric>
#include <string>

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

MapExtract::MapExtract(QObject *parent) : QObject(parent)
{
}

MapExtract::~MapExtract()
{
    Stop();
}

void MapExtract::Setup(const std::string &filename)
{
    sFileName = filename;
    if (!WaitUntilFileReady(sFileName, 60))
    {
        std::cerr << "File not ready: " << sFileName << std::endl;
        return;
    }
    ifs.open(sFileName, std::ios::binary);
    if (!ifs.is_open())
    {
        std::cerr << "Failed to open file: " << sFileName << std::endl;
        return;
    }
    sReadSize = 0;
    sFileSize = std::filesystem::file_size(sFileName);
    SetTPCTypes(SmallTPC);
    Start();
}

void MapExtract::Start()
{
    abStopReading = false;
    bFinished = false;
    tProducer = std::thread(&MapExtract::Producer, this);
    tConsumer = std::thread(&MapExtract::Consumer, this);
}

void MapExtract::Stop()
{
    abStopReading = true;
    {
        std::lock_guard<std::mutex> lock(mutex);
        bFinished = true;
        cvValid.notify_all();
        cvReady.notify_all();
    }
    if (tProducer.joinable())
        tProducer.join();
    if (tConsumer.joinable())
        tConsumer.join();
    if (ifs.is_open())
        ifs.close();
}

void MapExtract::Producer()
{
    while (!abStopReading)
    {
        std::unique_lock<std::mutex> lock(mutex);
        cvReady.wait(lock, [this] { return vu8Buffer.empty() || bFinished; });

        ifs.clear();
        ifs.seekg(0, std::ios::end);
        size_t currentSize = ifs.tellg();

        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        /* Signal *
        HitPoint hitPoint;
        hitPoint.sMessage =
            "Read " + std::to_string(sReadSize) + " bytes, " + std::to_string(currentSize) + " bytes in total.\n";
        emit SignalMapData(hitPoint);
        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/

        if (currentSize > sReadSize)
        {
            size_t newDataSize = currentSize - sReadSize;
            ifs.seekg(sReadSize);

            vu8Buffer.resize(newDataSize);
            ifs.read(reinterpret_cast<char *>(vu8Buffer.data()), newDataSize);
            vu8Buffer.resize(ifs.gcount());
            // sReadSize += vu8Buffer.size();

            lock.unlock();
            cvValid.notify_one();
        }
        else
        {
            lock.unlock();
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200)); // 防止 CPU 占满
    }

    std::lock_guard<std::mutex> lock(mutex);
    bFinished = true;
    cvValid.notify_one();
}

void MapExtract::Consumer()
{
    while (true)
    {
        std::unique_lock<std::mutex> lock(mutex);
        cvValid.wait(lock, [this] { return !vu8Buffer.empty() || bFinished; });

        if (!vu8Buffer.empty())
        {
            size_t processed = ProcessBlock(vu8Buffer);
            sReadSize += processed;
            vu8Buffer.clear();

            /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
            /* Signal *
            HitPoint hitPoint;
            hitPoint.sMessage = "Processing " + std::to_string(processed) + " bytes.\n";
            emit SignalMapData(hitPoint);
            /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/

            lock.unlock();
            cvReady.notify_one();
        }

        if (bFinished && vu8Buffer.empty())
            break;
    }
}

size_t MapExtract::ProcessBlock(std::vector<uint8_t> &data)
{
    size_t index = 0;
    if (data.size() > 1024 * 1024)
        emit SignalMapData(ProgressHit);
    while (index < data.size())
    {
        if (!ParsePacket(data, index, pCurrentPacket))
        {
            break; // 不完整的数据包，留给下一轮处理
        }

        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        /* Signal */
        // hitPoint.sMessage = "CurrentPacket: " + std::to_string(pCurrentPacket.u32EventID) +
        //                     " PreviousPacket: " + std::to_string(pPreviousPacket.u32EventID) + "\n";
        if (data.size() > 1024 * 1024)
        {
            ProgressHit.Progress = static_cast<int>(static_cast<double>(index) / data.size() * 100);
            emit SignalMapData(ProgressHit);
        }
        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/

        pPreviousPacket = pCurrentPacket;
        bIsFirstPacket = false;
    }
    if (data.size() > 1024 * 1024)
    {
        ProgressHit.Progress = 100;
        emit SignalMapData(ProgressHit);
        ProgressHit.Reset();
    }
    return index;
}

bool MapExtract::ParsePacket(const std::vector<uint8_t> &buffer, size_t &offset, Packet &packet)
{
    if (offset + 20 > buffer.size())
        return false;

    uint16_t header = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset]));
    if (header != u16HEADER)
    {
        ++offset;
        return true; // skip invalid header
    }
    offset += 2;

    uint16_t packetSize = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset]));
    offset += 2;

    if (offset + packetSize - 4 > buffer.size())
    {
        offset -= 4;
        return false; // 不完整包
    }

    uint8_t type = buffer[offset];
    offset += 1; // type

    offset += 1; // reserved

    uint32_t eventID = ntohl(*reinterpret_cast<const uint32_t *>(&buffer[offset]));
    packet.u32EventID = eventID;
    offset += 4;

    if (!bIsFirstPacket && packet.u32EventID != pPreviousPacket.u32EventID)
    {
        EventHit.Fill = 1;
        emit SignalMapData(EventHit);
        EventHit.Reset();
    }

    /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
    /* Signal *
    HitPoint hitPoint;
    hitPoint.sMessage = "Event ID: " + std::to_string(packet.u32EventID) + "\n";
    emit SignalMapData(hitPoint);
    *....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/

    uint8_t trigCh = buffer[offset++];
    uint8_t chIdx = buffer[offset++];

    uint16_t adc[ADCPOINTS];
    PacketHit.Reset();
    if (type == u8WVTYPE)
    {
        for (int i = 0; i < ADCPOINTS; ++i)
        {
            adc[i] = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset])) & u16LOW12BITS;
            offset += 2;
        }

        uint16_t cau16ADC[ADCPOINTS];
        std::memcpy(cau16ADC, adc, sizeof(adc));
        UpdateSaturatedSignal(cau16ADC);
        Statistics stats = CalculateStatistics(cau16ADC);

        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        /* Signal *
        HitPoint hitPoint;
        hitPoint.sMessage = "Channel: " + umChannelMaps[chIdx] + " Event ID: " + std::to_string(eventID) +
                            " PeakTime: " + std::to_string(stats.peakTime);
        emit SignalMapData(hitPoint);
        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        PacketHit.Energy = stats.amplitude;

        if (umChannelMaps[chIdx][0] == 'X')
        {
            PacketHit.XPos = std::stoi(umChannelMaps[chIdx].substr(1));
            PacketHit.XTime = stats.peakTime;
        }
        else if (umChannelMaps[chIdx][0] == 'Y')
        {
            PacketHit.YPos = std::stoi(umChannelMaps[chIdx].substr(1));
            PacketHit.YTime = stats.peakTime;
        }
        else if (umChannelMaps[chIdx][0] == 'A')
        {
            PacketHit.Anticoincidence = true;
        }
    }
    else if (type == u8TQTYPE)
    {
        uint16_t amplitude = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset])) & u16LOW12BITS;
        offset += 2;
        uint16_t halfTime = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset])) & u16LOW12BITS;
        offset += 2;
        uint16_t peakTime = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset])) & u16LOW12BITS;
        offset += 2;
        PacketHit.Energy = amplitude;
        if (umChannelMaps[chIdx][0] == 'X')
        {
            PacketHit.XPos = std::stoi(umChannelMaps[chIdx].substr(1));
            PacketHit.XTime = peakTime;
        }
        else if (umChannelMaps[chIdx][0] == 'Y')
        {
            PacketHit.YPos = std::stoi(umChannelMaps[chIdx].substr(1));
            PacketHit.YTime = peakTime;
        }
        else if (umChannelMaps[chIdx][0] == 'A')
        {
            PacketHit.Anticoincidence = true;
        }
    }
    else
    {
        offset += packetSize - 12; // skip unknown type
    }
    EventHit.Determine(PacketHit);

    offset += 4; // skip CRC
    uint16_t footer = ntohs(*reinterpret_cast<const uint16_t *>(&buffer[offset]));
    offset += 2;
    if (footer != u16FOOTER)
        return true; // 忽略无效 footer

    return true;
}
bool MapExtract::WaitUntilFileReady(const std::string &sFileName, int iTimeout)
{
    int iWaited = 0;
    while (iWaited < iTimeout)
    {
        if (std::filesystem::exists(sFileName) && std::filesystem::file_size(sFileName) > 0)
            return true;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        /* Signal *
        HitPoint hitPoint;
        hitPoint.sMessage = "Waiting for file to be ready... " + std::to_string(iWaited) + " seconds\n";
        emit SignalMapData(hitPoint);
        /*....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....*/
        iWaited += 1;
    }
    return false;
}

void MapExtract::UpdateSaturatedSignal(uint16_t (&data)[ADCPOINTS])
{
    std::array<int, 2> saturationPosition = FindSaturationPosition(data, 4096 - 1);
    if (saturationPosition[0] == -1)
        return;

    // Construct data to TGraph
    const int n = ADCPOINTS;
    int x[n], y[n];
    for (int i = 0; i < n; ++i)
    {
        x[i] = i;
        y[i] = static_cast<int>(data[i]);
    }
    // TGraph* tGraph = new TGraph(n, x, y);
    if (tSaturatedGraph)
    {
        delete tSaturatedGraph;
        tSaturatedGraph = nullptr;
    }
    tSaturatedGraph = new TGraph(n, x, y);
#ifdef SAVEFITDATA
    tSaturatedTree->Fill();
#endif

    // Define fitting function
    int x1_min = saturationPosition[0] - 6;
    int x1_max = saturationPosition[0];
    int x2_min = saturationPosition[1];
    int x2_max = saturationPosition[1] + 120;

    TF1 *fFitFront = new TF1("fFitFront", "[0]*x + [1]", x1_min, x1_max);
    TF1 *fFitTail = new TF1("fFitTail", "[0]*exp(-[1]*x) + [2]", x2_min, x2_max);

    fFitFront->SetParameters(300, 0);
    fFitTail->SetParameters(2000000, 0.025, 0);

    // gROOT->SetBatch(true);

    // Fit
    tSaturatedGraph->Fit("fFitFront", "Q", "", x1_min, x1_max);
    tSaturatedGraph->Fit("fFitTail", "Q", "", x2_min, x2_max);

    // Find intersection point
    double intersection = FindIntersection(fFitFront, fFitTail, x1_max, x2_min);

    // Update data
    for (int i = x1_max; i <= x2_min; ++i)
    {
        if (i < intersection)
        {
            y[i] = fFitFront->Eval(i);
            // data[i] = static_cast<uint16_t>(fFitFront->Eval(i));
        }
        else
        {
            y[i] = fFitTail->Eval(i);
            // data[i] = static_cast<uint16_t>(fFitTail->Eval(i));
        }
        data[i] = static_cast<uint16_t>(y[i]);
    }

    // TGraph* tGraphNew = new TGraph(n, x, y);
#ifdef SAVEFITDATA
    if (tSaturatedGraph)
    {
        delete tSaturatedGraph;
        tSaturatedGraph = nullptr;
    }
    tSaturatedGraph = new TGraph(n, x, y);
    tSaturatedTree->Fill();
#endif

    // Clean up
    delete fFitFront;
    delete fFitTail;
}

std::array<int, 2> MapExtract::FindSaturationPosition(const uint16_t (&data)[ADCPOINTS], const int threshold)
{
    std::array<int, 2> result = {-1, -1};
    for (int i = 0; i < ADCPOINTS; ++i)
    {
        if (data[i] >= threshold)
        {
            if (result[0] == -1)
                result[0] = i;
            result[1] = i;
        }
    }

    return result;
}

double MapExtract::FindIntersection(TF1 *fitFront, TF1 *fitTail, double xMin, double xMax, double tolerance)
{
    auto differenceFunc = [fitFront, fitTail](double x) { return fitFront->Eval(x) - fitTail->Eval(x); };

    double a = xMin;
    double b = xMax;
    double fa = differenceFunc(a);
    double fb = differenceFunc(b);

    if (fa * fb > 0)
    {
        // std::cerr << "No root found in the given interval." << std::endl;
        return NAN;
    }

    while ((b - a) > tolerance)
    {
        double c = (a + b) / 2.0;
        double fc = differenceFunc(c);

        if (fc == 0.0)
        {
            return c;
        }
        else if (fa * fc < 0)
        {
            b = c;
            fb = fc;
        }
        else
        {
            a = c;
            fa = fc;
        }
    }

    return (a + b) / 2.0; // 返回区间的中点作为交点
}

void MapExtract::SetTPCTypes(TPCTypes type)
{
    if (type == SmallTPC)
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
    else if (type == BigTPC)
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
    else if (type == BigCentreTPC)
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

template <size_t size> Statistics MapExtract::CalculateStatistics(const uint16_t (&data)[size])
{
    Statistics stats;
    if (size == 0)
        return stats;

    double dSum = 0.0, dSumOfSquares = 0.0;
    size_t indexMax = 0;

    for (size_t i = 0; i < size; ++i)
    {
        uint16_t value = data[i];
        dSum += value;
        dSumOfSquares += value * value;
        if (value > stats.max)
        {
            stats.max = value;
            indexMax = i;
        }
        if (value < stats.min)
        {
            stats.min = value;
        }
    }

    stats.mean = dSum / size;
    stats.sigma = std::sqrt(dSumOfSquares / size - stats.mean * stats.mean);
    stats.peak2Peak = stats.max - stats.min;
    stats.peakTime = indexMax;

    stats.subMean = stats.mean; // Default to mean if baseLength is not applicable
#define BASELINEPOINTS 50
    if (BASELINEPOINTS > 0 && BASELINEPOINTS < size)
    {
        double dMeanFirstBase = std::accumulate(data, data + BASELINEPOINTS, 0.0) / BASELINEPOINTS;
        double dMeanLastBase = std::accumulate(data + size - BASELINEPOINTS, data + size, 0.0) / BASELINEPOINTS;
        stats.subMean = (std::min)(dMeanFirstBase, dMeanLastBase);
    }

    stats.amplitude = stats.max - stats.subMean;

    double dHalfAmplitude = stats.amplitude / 2 + stats.subMean;
    for (size_t i = indexMax; i > 0; --i)
    {
        if (data[i] < dHalfAmplitude && i + 1 < size && data[i + 1] != data[i])
        {
            stats.halfTime = i + (dHalfAmplitude - data[i]) / (data[i + 1] - data[i]);
            break;
        }
    }

    // stats.startTime = FitWaveform(data, stats.subMean, stats.amplitude, stats.peakTime);
    stats.startTime = stats.peakTime;

    return stats;
}

void HitPoint::Determine(const HitPoint &hitPoint)
{
    if (hitPoint.XTime > XTime)
    {
        XPos = hitPoint.XPos;
        XTime = hitPoint.XTime;
    }
    if (hitPoint.YTime > YTime)
    {
        YPos = hitPoint.YPos;
        YTime = hitPoint.YTime;
    }
    Energy += hitPoint.Energy;
    if (hitPoint.Anticoincidence)
        Anticoincidence = true;
}

void HitPoint::Reset()
{
    Fill = 0;
    XPos = 100;
    YPos = 100;
    XTime = 0;
    YTime = 0;
    Energy = 0;
    Anticoincidence = false;
    Progress = 0;
    sMessage = "";
}
