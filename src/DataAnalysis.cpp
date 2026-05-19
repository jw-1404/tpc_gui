#include "DataAnalysis.h"
#include "MapExtract.h"
#include "Timer.h"
#include "Welford.h"
#include <RtypesCore.h>
#include <TMath.h>
#include <TMathBase.h>
#include <TPoint.h>
#include <TTreeReader.h>
#include <TTreeReaderValue.h>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

DataAnalysis::DataAnalysis() : iProgress(0), sMessage(""), sMessageTemp("")
{
    tEmitSignal = std::thread(&DataAnalysis::EmitSignal, this);
    // std::cout << "DataAnalysis constructor" << std::endl;
}

DataAnalysis::~DataAnalysis()
{
    abStop = true;
    if (tEmitSignal.joinable())
    {
        tEmitSignal.join(); // 等待线程自然退出
    }
    if (tFile != nullptr)
    {
        tFile->Close();
        delete tFile;
    }
}

void DataAnalysis::EmitSignal()
{
    while (!abStop)
    {
        if (sMessage != sMessageTemp)
        {
            sMessageTemp = sMessage;
            emit SignalDataAnalysis({iProgress, sMessage.c_str()});
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        if (iProgress != 0)
        {
            emit SignalDataAnalysis({iProgress, ""});
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }
}

void DataAnalysis::SetExtractDataParam(const ParamExtractData &param)
{
    bIsTriggerMode = param.pbIsTriggerMode;
    sDataFileName = param.psDataFileName;
    sDataFileNam = sDataFileName.substr(0, sDataFileName.find_last_of("."));
    sRootFileName = sDataFileNam + ".root";
    eTPCType = param.pTPCType;
    // std::cout << "DataAnalysis::SetExtractDataParam" << std::endl;
    // std::cout << "bIsTriggerMode: " << bIsTriggerMode << std::endl;
    // std::cout << "sDataFileName: " << sDataFileName << std::endl;
    // std::cout << "sDataFileNam: " << sDataFileNam << std::endl;
    // std::cout << "sRootFileName: " << sRootFileName << std::endl;
}

void DataAnalysis::SetWriteConfigParam(const ParamWriteConfig &param)
{
    bIsTimeCharge = param.pbIsTimeCharge;
    iRiseStep = param.piRiseStep;
    iCompThres = param.piCompThres;
    iTrigChanNum = param.piTrigChanNum;
    iTrigDelay = param.piTrigDelay;
    iTrigWait = param.piTrigWait;
    iDiscSampCycle = param.piDiscSampCycle;
    // std::cout << "DataAnalysis::SetWriteConfigParam" << std::endl;
    // std::cout << "bIsTimeCharge: " << bIsTimeCharge << std::endl;
    // std::cout << "iRiseStep: " << iRiseStep << std::endl;
    // std::cout << "iCompThres: " << iCompThres << std::endl;
    // std::cout << "iTrigChanNum: " << iTrigChanNum << std::endl;
    // std::cout << "iTrigDelay: " << iTrigDelay << std::endl;
    // std::cout << "iTrigWait: " << iTrigWait << std::endl;
    // std::cout << "iDiscSampCycle: " << iDiscSampCycle << std::endl;
}

void DataAnalysis::SetWriteFilterParam(const ParamWriteFilter &param)
{
    dSamplePeriod = param.pdSamplePeriod;
    dCR_R1_M = param.pdCR_R1_M;
    dCR_R2_R = param.pdCR_R2_R;
    dCR_C = param.pdCR_C;
    dRC1_M = param.pdRC1_M;
    dRC1_R = param.pdRC1_R;
    dRC1_C = param.pdRC1_C;
    dRC2_M = param.pdRC2_M;
    dRC2_R = param.pdRC2_R;
    dRC2_C = param.pdRC2_C;
    dCR_OutputBaseline = param.pdCR_OutputBaseline;
    dCR_AdjustBaseline = param.pdCR_AdjustBaseline;
    // std::cout << "DataAnalysis::SetWriteFilterParam" << std::endl;
    // std::cout << "dSamplePeriod: " << dSamplePeriod << std::endl;
    // std::cout << "dCR_R1_M: " << dCR_R1_M << std::endl;
    // std::cout << "dCR_R2_R: " << dCR_R2_R << std::endl;
    // std::cout << "dCR_C: " << dCR_C << std::endl;
    // std::cout << "dRC1_M: " << dRC1_M << std::endl;
    // std::cout << "dRC1_R: " << dRC1_R << std::endl;
    // std::cout << "dRC1_C: " << dRC1_C << std::endl;
    // std::cout << "dRC2_M: " << dRC2_M << std::endl;
    // std::cout << "dRC2_R: " << dRC2_R << std::endl;
    // std::cout << "dRC2_C: " << dRC2_C << std::endl;
    // std::cout << "dCR_OutputBaseline: " << dCR_OutputBaseline << std::endl;
    // std::cout << "dCR_AdjustBaseline: " << dCR_AdjustBaseline << std::endl;
}

void DataAnalysis::SetTPCTypes(TPCType type)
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

void DataAnalysis::Dat2Root()
{
    emit SignalDataAnalysis({0, "Converting dat to root...\n"});
    // Convert dat to root
    Timer timer;
    if (std::ifstream(sRootFileName).good())
    {
        ReadRootFile(sRootFileName);
        return;
    }
    ReadDataFile();
    if (tFile != nullptr)
    {
        tFile->Close();
        delete tFile;
        tFile = nullptr;
    }
    // std::cout << "Read Data Done." << std::endl;
    tFile = new TFile(sRootFileName.c_str(), "RECREATE");
    tTree = new TTree("tree", "tree");

    tTree->Branch("PacketSize", &u16PacketSize, "PacketSize/s");
    tTree->Branch("EventID", &u32EventID, "EventID/i");
    tTree->Branch("TriggerChannelNumber", &u8TriggerChannelNumber, "TriggerChannelNumber/b");
    tTree->Branch("ChannelIndex", &u8ChannelIndex, "ChannelIndex/b");
    tTree->Branch("ADCdata", au16ADCdata, "ADCdata[512]/s");
    tTree->Branch("CRC", &u32CRC, "CRC/i");

    tTree->Branch("EventIndex", &u32EventIndex, "EventIndex/i");
    tTree->Branch("MeanOfBaseline", &u16MeanOfBaseline, "MeanOfBaseline/s");
    tTree->Branch("SigmaOfBaseline", &dSigmaOfBaseline, "SigmaOfBaseline/D");
    tTree->Branch("PeakOfSignal", &u16PeakOfSignal, "PeakOfSignal/s");
    tTree->Branch("Peak2PeakOfSignal", &u16Peak2PeakOfSignal, "Peak2PeakOfSignal/s");
    tTree->Branch("ChargeOfEvent", &u64ChargeOfEvent, "ChargeOfEvent/l");
    tTree->Branch("IndexOfPeak", &u16IndexOfPeak, "IndexOfPeak/s");
    tTree->Branch("IndexOfHalfMax", &u16IndexOfHalfMax, "IndexOfHalfMax/s");

    u64DataBufferIndex = 0;
    u64NOfPacket = 0;
    u64NOfEvent = 0;

    auto CopyData = [&](auto &dest, size_t size) -> bool {
        if (u64DataBufferIndex + size >= ssDataFileSize)
            return false;
        std::memcpy(&dest, &vu8DataBuffer[u64DataBufferIndex], size);
        u64DataBufferIndex += size;
        return true;
    };

    uint64_t u64BitErrorNumber = 0;
    uint64_t u64PacketIncompleteNumber = 0;
    while (u64DataBufferIndex < ssDataFileSize)
    {
        u16Header = 0;
        if (!CopyData(u16Header, u8BwHEADER))
            break;
        u16Header = ntohs(u16Header);
        // std::cout << "Header: " << u16Header << std::endl;
        if (u16Header != u16HEADER)
        {
            // EmitSignal("Header not found.\n");
            // emit SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
            // "Header not found.\n"});
            sMessage = "Header not found.\n";
            iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
            u64BitErrorNumber++;
            // std::cout << "Header not found." << std::endl;
            continue;
        }

        u16PacketSize = 0;
        if (!CopyData(u16PacketSize, u8BwPACKETSIZE))
            break;
        u16PacketSize = ntohs(u16PacketSize);
        // std::cout << "PacketSize: " << u16PacketSize << std::endl;

        uint16_t u16NextHeader = 0;
        if (u64DataBufferIndex + u16PacketSize - u8BwHEADER - u8BwPACKETSIZE >= ssDataFileSize)
            break;
        std::memcpy(&u16NextHeader, &vu8DataBuffer[u64DataBufferIndex + u16PacketSize - u8BwHEADER - u8BwPACKETSIZE],
                    u8BwHEADER);
        u16NextHeader = ntohs(u16NextHeader);
        // std::cout << "NextHeader: " << u16NextHeader << std::endl;
        if (u16NextHeader != u16HEADER)
        {
            // EmitSignal("Next header not found.\n");
            // emit SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
            // "Next header not found.\n"});
            sMessage = "Next header not found.\n";
            iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
            // std::cout << "Next header not found." << std::endl;
            continue;
        }

        u8Type = 0;
        if (!CopyData(u8Type, u8BwTYPE))
            break;
        // u8Type = ntohs(u8Type);
        // std::cout << "Type: " << u8Type << std::endl;

        // Reserved one byte for future use
        u64DataBufferIndex++;

        u32EventID = 0;
        if (!CopyData(u32EventID, u8BwEVENTID))
            break;
        u32EventID = ntohl(u32EventID);
        // std::cout << "EventID: " << u32EventID << std::endl;
        if (u32EventID != u32EventIDReserved)
        {
            u32EventIDReserved = u32EventID;
            u64ChargeOfEvent = 0;
            if (u16PacketNumberSingleEvent != u8TriggerChannelNumber && u16PacketNumberSingleEvent != 0)
            {
                // EmitSignal("Event " + QString::number(u32EventIndex) + " trigger channel number error.\n");
                // emit
                // SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
                // "Event " + QString::number(u32EventIndex) + " trigger channel number error.\n"});
                iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
                sMessage = "Event " + std::to_string(u32EventIndex) + " trigger channel number error.\n";
                u64BitErrorNumber++;
                u64PacketIncompleteNumber++;
            }
            u32EventIndex++;
            u64NOfEvent++;
            // std::cout << "PacketNumberSingleEvent: " << u16PacketNumberSingleEvent << std::endl;
            u16PacketNumberSingleEvent = 1;
        }
        else
        {
            u16PacketNumberSingleEvent++;
        }

        u8TriggerChannelNumber = 0;
        if (!CopyData(u8TriggerChannelNumber, u8BwTRIGCHANUM))
            break;
        // u8TriggerChannelNumber = ntohs(u8TriggerChannelNumber);
        // std::cout << "TriggerChannelNumber: " << static_cast<int>(u8TriggerChannelNumber) << std::endl;

        u8ChannelIndex = 0;
        if (!CopyData(u8ChannelIndex, u8BwCHAINDEX))
            break;
        if (u8BwCHAINDEX != 1)
            u8ChannelIndex = ntohs(u8ChannelIndex);

        if (u8Type == u8WVTYPE)
        {
            Welford welford = Welford();
            for (int i = 0; i < ADCPOINTS; i++)
            {
                u16ADCdata = 0;
                if (!CopyData(u16ADCdata, u8BwADC))
                    break;
                u16ADCdata = ntohs(u16ADCdata);
                if ((u16ADCdata & u16HIGH4BITS) != u16ADCIDENTIFIER) // Check the first 4 bits
                {
                    // EmitSignal("ADC data error.\n");
                    // emit
                    // SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
                    // "ADC data error.\n"});
                    iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
                    sMessage = "ADC data error.\n";
                    u64BitErrorNumber++;
                    continue;
                }
                au16ADCdata[i] = u16ADCdata & u16LOW12BITS;
                // std::cout << au16ADCdata[i] << std::endl;
                welford.addDataPoint(au16ADCdata[i]);
            }
            MapExtract mapExtract;
            mapExtract.UpdateSaturatedSignal(au16ADCdata);
            if (bIsTriggerMode)
            {
                const int iSampleSize = 100;
                // 使用整数运算来避免浮点计算
                uint32_t u32SumOfStartBase = std::accumulate(au16ADCdata, au16ADCdata + iSampleSize, 0);
                uint32_t u32SumOfEndBase =
                    std::accumulate(au16ADCdata + ADCPOINTS - iSampleSize, au16ADCdata + ADCPOINTS, 0);

                // 直接使用整数除法，不需要进行浮点转换和舍入
                uint16_t u16MeanOfStartBase =
                    static_cast<uint16_t>((u32SumOfStartBase + iSampleSize / 2) / iSampleSize);
                uint16_t u16MeanOfEndBase = static_cast<uint16_t>((u32SumOfEndBase + iSampleSize / 2) / iSampleSize);

                // 找出两个平均值中的较小值
                u16MeanOfBaseline = std::min(u16MeanOfStartBase, u16MeanOfEndBase);
            }
            else
            {
                u16MeanOfBaseline = static_cast<uint16_t>(welford.mean());
            }
            dSigmaOfBaseline = welford.stddev();
            auto iterMaxElement = std::max_element(au16ADCdata, au16ADCdata + ADCPOINTS);
            u16PeakOfSignal = *iterMaxElement - u16MeanOfBaseline;
            u16Peak2PeakOfSignal = *iterMaxElement - *std::min_element(au16ADCdata, au16ADCdata + ADCPOINTS);
            FindClosestToHalfMax(au16ADCdata, ADCPOINTS, u16IndexOfPeak, u16IndexOfHalfMax, u16MeanOfBaseline);
            u64ChargeOfEvent += u16PeakOfSignal;

            u32CRC = 0;
            if (!CopyData(u32CRC, u8BwCRC))
                break;
            u32CRC = ntohl(u32CRC);
        }
        else if (u8Type == u8TQTYPE)
        {
            u16PeakOfSignal = 0;
            if (!CopyData(u16PeakOfSignal, u8BwAMPLITUDE))
                break;
            u16PeakOfSignal = ntohs(u16PeakOfSignal);
            if ((u16PeakOfSignal & u16HIGH4BITS) != u16ADCIDENTIFIER) // Check the first 4 bits
            {
                // EmitSignal("Amplitude data error.\n");
                // emit
                // SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
                // "Amplitude data error.\n"});
                iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
                sMessage = "Amplitude data error.\n";
                u64BitErrorNumber++;
                continue;
            }
            u16PeakOfSignal &= u16LOW12BITS;

            u16IndexOfHalfMax = 0;
            if (!CopyData(u16IndexOfHalfMax, u8BwHALFTIME))
                break;
            u16IndexOfHalfMax = ntohs(u16IndexOfHalfMax);
            if ((u16IndexOfHalfMax & u16HIGH4BITS) != u16ADCIDENTIFIER) // Check the first 4 bits
            {
                // EmitSignal("Half time data error.\n");
                // emit
                // SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
                // "Half time data error.\n"});
                iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
                sMessage = "Half time data error.\n";
                u64BitErrorNumber++;
                continue;
            }
            u16IndexOfHalfMax &= u16LOW12BITS;

            u16IndexOfPeak = 0;
            if (!CopyData(u16IndexOfPeak, u8BwPEAKTIME))
                break;
            u16IndexOfPeak = ntohs(u16IndexOfPeak);
            if ((u16IndexOfPeak & u16HIGH4BITS) != u16ADCIDENTIFIER) // Check the first 4 bits
            {
                // EmitSignal("Peak time data error.\n");
                // emit
                // SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
                // "Peak time data error.\n"});
                iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
                sMessage = "Peak time data error.\n";
                u64BitErrorNumber++;
                continue;
            }
            u16IndexOfPeak &= u16LOW12BITS;
            u64ChargeOfEvent += u16PeakOfSignal;

            u32CRC = 0;
            if (!CopyData(u32CRC, u8BwCRC))
                break;
            u32CRC = ntohl(u32CRC);
        }

        u16Footer = 0;
        if (!CopyData(u16Footer, u8BwFOOTER))
            break;
        u16Footer = ntohs(u16Footer);
        if (u16Footer != u16FOOTER)
        {
            // EmitSignal("Footer not found.\n");
            // emit SignalDataAnalysis({static_cast<int>(static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100),
            // "Footer not found.\n"});
            iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
            sMessage = "Footer not found.\n";
            u64BitErrorNumber++;
            continue;
        }
        u64NOfPacket++;

        tTree->Fill();
        // EmitSignal("Packet " + QString::number(u64NOfPacket) + " read.\n");
        // EmitSignal("Event " + QString::number(u64NOfEvent) + " saved.\n");
        // dProgress = static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100;
        // emit SignalDataAnalysis({static_cast<double>(u64DataBufferIndex)/ssDataFileSize*100, ""});
        iProgress = static_cast<int>(static_cast<double>(u64DataBufferIndex) / ssDataFileSize * 100);
    }
    iProgress = 100;
    emit SignalDataAnalysis({100, "Packet" + QString::number(u64NOfPacket) + " read.\n"});
    emit SignalDataAnalysis({100, "Event" + QString::number(u64NOfEvent) + " saved.\n"});
    emit SignalDataAnalysis({100, "Bit error number: " + QString::number(u64BitErrorNumber) +
                                      "\nIncomplete packet number: " + QString::number(u64PacketIncompleteNumber) +
                                      "\n"});
    tTree->Write();
    // mfsDataFile.close();
    tFile->Close();
}

void DataAnalysis::ExtractFeatures()
{
    emit SignalDataAnalysis({0, "Extracting features...\n"});
    // Extracting features
    Timer timer;

    if (!std::filesystem::exists((std::filesystem::path)sRootFileName))
    {
        // EmitSignal("Root file not found.\n");
        // emit SignalDataAnalysis({0, "Root file not found.\n"});
        iProgress = 0;
        sMessage = "Root file not found.\n";
        return;
    }

    std::string sFeatureFileName = sDataFileNam + "_feature.root";
    ReadRootFile(sRootFileName);
    SetTPCTypes(eTPCType);

    tTree->SetBranchAddress("PacketSize", &u16PacketSize);
    tTree->SetBranchAddress("EventID", &u32EventID);
    tTree->SetBranchAddress("TriggerChannelNumber", &u8TriggerChannelNumber);
    tTree->SetBranchAddress("ChannelIndex", &u8ChannelIndex);
    tTree->SetBranchAddress("ADCdata", au16ADCdata);
    tTree->SetBranchAddress("CRC", &u32CRC);

    tTree->SetBranchAddress("EventIndex", &u32EventIndex);
    tTree->SetBranchAddress("MeanOfBaseline", &u16MeanOfBaseline);
    tTree->SetBranchAddress("SigmaOfBaseline", &dSigmaOfBaseline);
    tTree->SetBranchAddress("PeakOfSignal", &u16PeakOfSignal);
    tTree->SetBranchAddress("Peak2PeakOfSignal", &u16Peak2PeakOfSignal);
    tTree->SetBranchAddress("ChargeOfEvent", &u64ChargeOfEvent);
    tTree->SetBranchAddress("IndexOfPeak", &u16IndexOfPeak);
    tTree->SetBranchAddress("IndexOfHalfMax", &u16IndexOfHalfMax);

    if (tFeatureFile != nullptr)
    {
        tFeatureFile->Close();
        delete tFeatureFile;
        tFeatureFile = nullptr;
    }
    tFeatureFile = new TFile(sFeatureFileName.c_str(), "RECREATE");

    // Check if the file was successfully opened.
    if (tFeatureFile->IsZombie())
    {
        // EmitSignal("Feature file open failed.\n");
        // emit SignalDataAnalysis({0, "Feature file open failed.\n"});
        iProgress = 0;
        sMessage = "Feature file open failed.\n";
        return;
    }

    // Statistic variable def:
    Int_t iEnergyOfEvent = 0;
    Int_t iXHitCounts = 0, iYHitCounts = 0;
    Float_t fXYHitCounts = 0;             // vector sum of iXHitCounts and iYHitCounts
    Int_t iHitCountDiff = 0;              // difference between iXHitCounts and iYHitCounts
    Int_t iTimeDiff = 0;                  // difference between the time of the first hit and the time of the last hit
    Int_t iXStartPos = 0, iYStartPos = 0; // the position of the first hit
    Float_t fRatio = 0;
    Float_t fIncidentAngle = 0;
    Float_t fXRho = 0, fYRho = 0;
    Float_t fXTrackLength = 0, fYTrackLength = 0;
    Float_t fdEdx = 0;
    Float_t fXStartPosMC = 0, fYStartPosMC = 0, fZStartPosMC = 0;
    Float_t fKineticEnergyStartMC = 0;

    Bool_t bIsSaturated = false;
    Int_t iNEventCut1 = 0;
    Int_t iNEventCut2 = 0;
    Int_t iNWindowCut = 0;
    Int_t iXTimeRange[4], iYTimeRange[4];
    // u16XTimeRange[0]: the X coordinate of min time point in x strip graph
    // u16XTimeRange[1]: the Y coordinate of min time point in x strip graph
    // u16XTimeRange[2]: the X coordinate of max time point in x strip graph
    // u16XTimeRange[3]: the Y coordinate of max time point in x strip graph
    Float_t fXRange[4], fYRange[4];
    // fXRange[0]: the minimum hit channel of x strip graph
    // fXRange[1]: the peaking time of the minimum hit channel of x strip graph
    // fXRange[2]: the maximum hit channel of x strip graph
    // fXRange[3]: the peaking time of the maximum hit channel of x strip graph
    Float_t fXMaxEnergy[2], fYMaxEnergy[2];
    // fXMaxEnergy[0]: the max energy lost value
    // fXMaxEnergy[1]: the time of max energy lost point
    Int_t iTimeRange[2];
    // u16TimeRange[0]: the minimum time of the event
    // u16TimeRange[1]: the maximum time of the event
    Float_t fXEMaxTime = 0, fYEMaxTime = 0;
    Float_t fExpectedX[2], fExpectedY[2];
    Float_t fExpectedX2[2], fExpectedY2[2];
    Float_t fExpectedXY[2];
    std::vector<TPoint> vpXTrack, vpYTrack;

    std::memset(iXTimeRange, 0, sizeof(iXTimeRange));
    std::memset(iYTimeRange, 0, sizeof(iYTimeRange));
    std::memset(fXRange, 0, sizeof(fXRange));
    std::memset(fYRange, 0, sizeof(fYRange));
    std::memset(fXMaxEnergy, 0, sizeof(fXMaxEnergy));
    std::memset(fYMaxEnergy, 0, sizeof(fYMaxEnergy));
    std::memset(iTimeRange, 0, sizeof(iTimeRange));
    std::memset(fExpectedX, 0, sizeof(fExpectedX));
    std::memset(fExpectedY, 0, sizeof(fExpectedY));
    std::memset(fExpectedX2, 0, sizeof(fExpectedX2));
    std::memset(fExpectedY2, 0, sizeof(fExpectedY2));
    std::memset(fExpectedXY, 0, sizeof(fExpectedXY));
    std::vector<TPoint>().swap(vpXTrack);
    std::vector<TPoint>().swap(vpYTrack);

    tFeatureTree = new TTree("Features", "Features");
    tFeatureTree->Branch("EnergyOfEvent", &iEnergyOfEvent, "EnergyOfEvent/I");
    tFeatureTree->Branch("XHitCounts", &iXHitCounts, "XHitCounts/I");
    tFeatureTree->Branch("YHitCounts", &iYHitCounts, "YHitCounts/I");
    tFeatureTree->Branch("XYHitCounts", &fXYHitCounts, "XYHitCounts/F");
    tFeatureTree->Branch("HitCountDiff", &iHitCountDiff, "HitCountDiff/I");
    tFeatureTree->Branch("TimeDiff", &iTimeDiff, "TimeDiff/I");
    tFeatureTree->Branch("XStartPos", &iXStartPos, "XStartPos/I");
    tFeatureTree->Branch("YStartPos", &iYStartPos, "YStartPos/I");
    tFeatureTree->Branch("Ratio", &fRatio, "Ratio/F");
    tFeatureTree->Branch("IncidentAngle", &fIncidentAngle, "IncidentAngle/F");
    tFeatureTree->Branch("XRho", &fXRho, "XRho/F");
    tFeatureTree->Branch("YRho", &fYRho, "YRho/F");
    tFeatureTree->Branch("XTrackLength", &fXTrackLength, "XTrackLength/F");
    tFeatureTree->Branch("YTrackLength", &fYTrackLength, "YTrackLength/F");
    tFeatureTree->Branch("dEdx", &fdEdx, "dEdx/F");
    tFeatureTree->Branch("XStartPosMC", &fXStartPosMC, "XStartPosMC/F");
    tFeatureTree->Branch("YStartPosMC", &fYStartPosMC, "YStartPosMC/F");
    tFeatureTree->Branch("ZStartPosMC", &fZStartPosMC, "ZStartPosMC/F");
    tFeatureTree->Branch("KineticEnergyStartMC", &fKineticEnergyStartMC, "KineticEnergyStartMC/F");

    TTree *tStat = new TTree("Statistics", "Statistics");
    tStat->Branch("WindowCut", &iNWindowCut, "WindowCut/I");
    tStat->Branch("EventNoiseCut", &iNEventCut1, "EventCut1/I");
    tStat->Branch("RemainEventCount", &iNEventCut2, "EventCut2/I");

    Long64_t lNEntries = tTree->GetEntries();
    Int_t iCurrentEvent = 0;
    emit SignalDataAnalysis({0, "Total " + QString::number(lNEntries) + " entries.\n"});
    for (Long64_t i = 0; i < lNEntries; i++)
    {
        tTree->GetEntry(i);
        iProgress = static_cast<int>(static_cast<double>(i) * 100 / lNEntries);
        if (iCurrentEvent != u32EventIndex)
        {
            // Fill the tree
            if (iCurrentEvent != 0)
            {
                if (iXHitCounts == 0 || iYHitCounts == 0)
                {
                    // EmitSignal("X or Y hit counts is zero.\n");
                    emit SignalDataAnalysis({iProgress, "X or Y hit counts is zero.\n"});
                    sSingleDimension++;
                    // sMessage = "X or Y hit counts is zero.\n";
                }
                else if (bIsSaturated)
                {
                    emit SignalDataAnalysis({iProgress, "Saturated event.\n"});
                    sSaturatedADC++;
                    // std::cout << "Saturated event: " << iCurrentEvent << std::endl;
                    // sMessage = "Saturated event.\n";
                }
                else
                {
                    iNEventCut1++;
                    CalculatePolylineLengthFromNearest(vpXTrack, fXTrackLength);
                    CalculatePolylineLengthFromNearest(vpYTrack, fYTrackLength);
                    Float_t fTrackLength = std::sqrt(fXTrackLength * fXTrackLength + fYTrackLength * fYTrackLength);
                    fdEdx = iEnergyOfEvent / fTrackLength;
                    if (iXTimeRange[1] < iYTimeRange[1])
                    {
                        iTimeRange[0] = iXTimeRange[1];
                    }
                    else
                    {
                        iTimeRange[0] = iYTimeRange[1];
                    }

                    if (iXTimeRange[3] > iYTimeRange[3])
                    {
                        iTimeRange[1] = iXTimeRange[3];
                    }
                    else
                    {
                        iTimeRange[1] = iYTimeRange[3];
                    }

                    iTimeDiff = iTimeRange[1] - iTimeRange[0];

                    if (iTimeRange[0] == iTimeRange[1])
                    {
                        fRatio = 0;
                    }
                    else if (fXMaxEnergy[0] > fYMaxEnergy[0])
                    {
                        fRatio = static_cast<Float_t>(iTimeRange[1] - fXMaxEnergy[1]) / iTimeDiff;
                    }
                    else
                    {
                        fRatio = static_cast<Float_t>(iTimeRange[1] - fYMaxEnergy[1]) / iTimeDiff;
                    }

                    iXStartPos = iXTimeRange[2];
                    iYStartPos = iYTimeRange[2];

                    fXYHitCounts = std::sqrt(iXHitCounts * iXHitCounts + iYHitCounts * iYHitCounts);

                    fIncidentAngle = TMath::ATan((fXYHitCounts * dStripSpacing) /
                                                 (static_cast<Double_t>(iTimeDiff) * dSampleCycle * dDriftVelocity)) *
                                     180 / TMath::Pi();

                    iHitCountDiff = TMath::Abs(iXHitCounts - iYHitCounts);

                    fExpectedXY[0] /= iXHitCounts;
                    fExpectedXY[1] /= iYHitCounts;
                    fExpectedX[0] /= iXHitCounts;
                    fExpectedX[1] /= iYHitCounts;
                    fExpectedY[0] /= iXHitCounts;
                    fExpectedY[1] /= iYHitCounts;
                    fExpectedX2[0] /= iXHitCounts;
                    fExpectedX2[1] /= iYHitCounts;
                    fExpectedY2[0] /= iXHitCounts;
                    fExpectedY2[1] /= iYHitCounts;

                    if ((fExpectedX2[0] - fExpectedX[0] * fExpectedX[0]) *
                            (fExpectedY2[0] - fExpectedY[0] * fExpectedY[0]) >
                        0)
                    {
                        fXRho = (fExpectedXY[0] - fExpectedX[0] * fExpectedY[0]) /
                                std::sqrt((fExpectedX2[0] - fExpectedX[0] * fExpectedX[0]) *
                                          (fExpectedY2[0] - fExpectedY[0] * fExpectedY[0]));
                    }
                    else
                    {
                        fXRho = 0;
                    }
                    if ((fExpectedX2[1] - fExpectedX[1] * fExpectedX[1]) *
                            (fExpectedY2[1] - fExpectedY[1] * fExpectedY[1]) >
                        0)
                    {
                        fYRho = (fExpectedXY[1] - fExpectedX[1] * fExpectedY[1]) /
                                std::sqrt((fExpectedX2[1] - fExpectedX[1] * fExpectedX[1]) *
                                          (fExpectedY2[1] - fExpectedY[1] * fExpectedY[1]));
                    }
                    else
                    {
                        fYRho = 0;
                    }

                    if (fXTrackLength < 2 && fYTrackLength < 2)
                    {
                        emit SignalDataAnalysis(
                            {iProgress, "Event " + QString::number(iCurrentEvent) + " track length too short.\n"});
                        sShortTrack++;
                    }
                    else if (iTimeDiff > 120)
                    {
                        emit SignalDataAnalysis(
                            {iProgress, "Event " + QString::number(iCurrentEvent) + " time diff too long.\n"});
                        sLongDriftTime++;
                    }
                    else if (std::sqrt(std::pow(iXStartPos - 28, 2) + std::pow(iYStartPos - 28, 2)) * dStripSpacing >
                             3.5e-2)
                    {
                        iNWindowCut++;
                        sOutWindow++;
                        emit SignalDataAnalysis(
                            {iProgress, "Event " + QString::number(iCurrentEvent) + " out of range.\n"});
                    }
                    else
                    {
                        iNEventCut2++;
                        sLeftEvent++;
                        tFeatureTree->Fill();
                    }
                }
            }

            // Reset the variables
            iCurrentEvent = u32EventIndex;
            iEnergyOfEvent = 0;
            iXHitCounts = 0;
            iYHitCounts = 0;
            fXYHitCounts = 0;
            iHitCountDiff = 0;
            iTimeDiff = 0;
            iXStartPos = 0;
            iYStartPos = 0;
            fRatio = 0;
            fIncidentAngle = 0;
            fXRho = 0;
            fYRho = 0;
            fXTrackLength = 0;
            fYTrackLength = 0;
            fXStartPosMC = 0;
            fYStartPosMC = 0;
            fZStartPosMC = 0;
            fKineticEnergyStartMC = 0;
            fXEMaxTime = 0;
            fYEMaxTime = 0;
            bIsSaturated = false;
            std::memset(iXTimeRange, 0, sizeof(iXTimeRange));
            std::memset(iYTimeRange, 0, sizeof(iYTimeRange));
            std::memset(fXRange, 0, sizeof(fXRange));
            std::memset(fYRange, 0, sizeof(fYRange));
            std::memset(fXMaxEnergy, 0, sizeof(fXMaxEnergy));
            std::memset(fYMaxEnergy, 0, sizeof(fYMaxEnergy));
            std::memset(iTimeRange, 0, sizeof(iTimeRange));
            std::memset(fExpectedX, 0, sizeof(fExpectedX));
            std::memset(fExpectedY, 0, sizeof(fExpectedY));
            std::memset(fExpectedX2, 0, sizeof(fExpectedX2));
            std::memset(fExpectedY2, 0, sizeof(fExpectedY2));
            std::memset(fExpectedXY, 0, sizeof(fExpectedXY));
            std::vector<TPoint>().swap(vpXTrack);
            std::vector<TPoint>().swap(vpYTrack);
        }

        iEnergyOfEvent += u16PeakOfSignal;

        if (u16Peak2PeakOfSignal + u16MeanOfBaseline >= 4095)
        {
            bIsSaturated = true;
        }
        else
        {
            // bIsSaturated = false;
        }
        if (umChannelMaps[u8ChannelIndex][0] == 'X')
        {
            vpXTrack.push_back(TPoint(std::stoi(umChannelMaps[u8ChannelIndex].substr(1)), u16IndexOfPeak));
            fExpectedX[0] += std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
            fExpectedX2[0] +=
                std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) * std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
            fExpectedY[0] += u16IndexOfPeak;
            fExpectedY2[0] += u16IndexOfPeak * u16IndexOfPeak;
            fExpectedXY[0] += std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) * u16IndexOfPeak;
            iXHitCounts++;

            if (u16IndexOfPeak < iXTimeRange[1] || iXTimeRange[1] == 0)
            {
                iXTimeRange[0] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                iXTimeRange[1] = u16IndexOfPeak;
            }
            if (u16IndexOfPeak > iXTimeRange[3])
            {
                iXTimeRange[2] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                iXTimeRange[3] = u16IndexOfPeak;
            }

            if (u16PeakOfSignal > fXMaxEnergy[0])
            {
                fXMaxEnergy[0] = u16PeakOfSignal;
                fXMaxEnergy[1] = u16IndexOfPeak;
            }

            if (std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) <= fXRange[0] || fXRange[0] == 0)
            {
                fXRange[0] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                fXRange[1] = u16IndexOfPeak;
            }
            if (std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) >= fXRange[2])
            {
                fXRange[2] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                fXRange[3] = u16IndexOfPeak;
            }
        }
        else if (umChannelMaps[u8ChannelIndex][0] == 'Y')
        {
            vpYTrack.push_back(TPoint(std::stoi(umChannelMaps[u8ChannelIndex].substr(1)), u16IndexOfPeak));
            fExpectedX[1] += std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
            fExpectedX2[1] +=
                std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) * std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
            fExpectedY[1] += u16IndexOfPeak;
            fExpectedY2[1] += u16IndexOfPeak * u16IndexOfPeak;
            fExpectedXY[1] += std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) * u16IndexOfPeak;
            iYHitCounts++;

            if (u16IndexOfPeak < iYTimeRange[1] || iYTimeRange[1] == 0)
            {
                iYTimeRange[0] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                iYTimeRange[1] = u16IndexOfPeak;
            }
            if (u16IndexOfPeak > iYTimeRange[3])
            {
                iYTimeRange[2] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                iYTimeRange[3] = u16IndexOfPeak;
            }

            if (u16PeakOfSignal > fYMaxEnergy[0])
            {
                fYMaxEnergy[0] = u16PeakOfSignal;
                fYMaxEnergy[1] = u16IndexOfPeak;
            }

            if (std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) <= fYRange[0] || fYRange[0] == 0)
            {
                fYRange[0] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                fYRange[1] = u16IndexOfPeak;
            }
            if (std::stoi(umChannelMaps[u8ChannelIndex].substr(1)) >= fYRange[2])
            {
                fYRange[2] = std::stoi(umChannelMaps[u8ChannelIndex].substr(1));
                fYRange[3] = u16IndexOfPeak;
            }
        }
        else
        {
            // emit SignalDataAnalysis({static_cast<int>(static_cast<double>(i) * 100 / lNEntries), "Channel index
            // error.\n"}); iProgress = static_cast<int>(static_cast<double>(i) * 100 / lNEntries);
            sMessage = "Channel index error.\n";
            continue;
        }
    }
    iProgress = 100;
    emit SignalDataAnalysis({100, "Total " + QString::number(iNEventCut2) + " events.\n"});
    tStat->Fill();
    tStat->Write();
    std::cout << "===================================" << std::endl;
    std::cout << "Single dimension: " << sSingleDimension << std::endl;
    std::cout << "Saturated ADC: " << sSaturatedADC << std::endl;
    std::cout << "Short track: " << sShortTrack << std::endl;
    std::cout << "Long drift time: " << sLongDriftTime << std::endl;
    std::cout << "Out window: " << sOutWindow << std::endl;
    std::cout << "Left event: " << sLeftEvent << std::endl;
    std::cout << "===================================" << std::endl;
    tFeatureTree->Write();
    tFeatureFile->Close();
}

void DataAnalysis::AntiCoincidence()
{
    emit SignalDataAnalysis({0, "Remove the background...\n"});
    // Remove the background
    Timer timer;
    if (!std::filesystem::exists((std::filesystem::path)sRootFileName))
    {
        // EmitSignal("Root file not found.\n");
        // emit SignalDataAnalysis({0, "Root file not found.\n"});
        iProgress = 0;
        sMessage = "Root file not found.\n";
        return;
    }
    std::string sRawFileName = sDataFileNam + "_raw.root";
    if (tFile != nullptr)
    {
        tFile->Close();
    }

    if (std::rename(sRootFileName.c_str(), sRawFileName.c_str()) != 0)
    {
        // EmitSignal("Rename root file failed.\n");
        // emit SignalDataAnalysis({0, "Rename root file failed.\n"});
        iProgress = 0;
        sMessage = "Rename root file failed.\n";
        return;
    }
    emit SignalDataAnalysis({100, "File renamed sucessfully from " + QString::fromStdString(sRootFileName) + " to " +
                                      QString::fromStdString(sRawFileName)});
    ReadRootFile(sRawFileName);
    SetTPCTypes(eTPCType);
    if (tAntiFile != nullptr)
    {
        tAntiFile->Close();
        delete tAntiFile;
        tAntiFile = nullptr;
    }
    tAntiFile = new TFile(sRootFileName.c_str(), "RECREATE");
    tAntiTree = tTree->CloneTree(0);

    // uint16_t lu16PacketSize;
    // uint32_t lu32EventID;
    // uint8_t lu8TriggerChannelNumber;
    // uint8_t lu8ChannelIndex;
    // uint16_t lau16ADCdata[ADCPOINTS];
    // uint32_t lu32CRC;
    // uint32_t lu32EventIndex;
    // uint16_t lu16MeanOfBaseline;
    // double ldSigmaOfBaseline;
    // uint16_t lu16PeakOfSignal;
    // uint16_t lu16Peak2PeakOfSignal;
    // uint64_t lu64ChargeOfEvent;
    // uint16_t lu16IndexOfPeak;
    // uint16_t lu16IndexOfHalfMax;
    tTree->SetBranchAddress("PacketSize", &u16PacketSize);
    tTree->SetBranchAddress("EventID", &u32EventID);
    tTree->SetBranchAddress("TriggerChannelNumber", &u8TriggerChannelNumber);
    tTree->SetBranchAddress("ChannelIndex", &u8ChannelIndex);
    tTree->SetBranchAddress("ADCdata", au16ADCdata);
    tTree->SetBranchAddress("CRC", &u32CRC);

    tTree->SetBranchAddress("EventIndex", &u32EventIndex);
    tTree->SetBranchAddress("MeanOfBaseline", &u16MeanOfBaseline);
    tTree->SetBranchAddress("SigmaOfBaseline", &dSigmaOfBaseline);
    tTree->SetBranchAddress("PeakOfSignal", &u16PeakOfSignal);
    tTree->SetBranchAddress("Peak2PeakOfSignal", &u16Peak2PeakOfSignal);
    tTree->SetBranchAddress("ChargeOfEvent", &u64ChargeOfEvent);
    tTree->SetBranchAddress("IndexOfPeak", &u16IndexOfPeak);
    tTree->SetBranchAddress("IndexOfHalfMax", &u16IndexOfHalfMax);

    std::set<uint32_t> su32AntiEventIndex;
    Long64_t lNEntries = tTree->GetEntries();
    for (Long64_t i = 0; i < lNEntries; i++)
    {
        tTree->GetEntry(i);
        // std::cout << "EventIndex: " << u32EventID << std::endl;
        if (umChannelMaps[u8ChannelIndex][0] == 'A')
        {
            su32AntiEventIndex.insert(u32EventIndex);
            emit SignalDataAnalysis({static_cast<int>(static_cast<double>(i) * 100 / lNEntries),
                                     "Finding anti event: " + QString::number(su32AntiEventIndex.size())});
        }
    }

    for (Long64_t i = 0; i < lNEntries; i++)
    {
        tTree->GetEntry(i);
        if (su32AntiEventIndex.find(u32EventIndex) == su32AntiEventIndex.end())
        {
            tAntiTree->Fill();
        }
        iProgress = static_cast<int>(static_cast<double>(i) * 100 / lNEntries);
    }
    iProgress = 100;
    sMessage = "Reject " + std::to_string(su32AntiEventIndex.size()) + " anti events.";
    // emit SignalDataAnalysis({100, "Reject " + QString::number(su32AntiEventIndex.size()) + " anti events."});

    tAntiTree->Write();
    tAntiFile->Close();
    delete tAntiFile;
    tAntiFile = nullptr;
}

void DataAnalysis::WriteConfigFile()
{
    std::string sConfigFolder = sDataFileNam + "_" + std::to_string(iRiseStep) + "_" + std::to_string(iCompThres) +
                                "_" + std::to_string(iTrigChanNum) + "_" + std::to_string(iTrigDelay) + "_" +
                                ((bIsTimeCharge) ? "TQ" : "WV");
    if (!std::filesystem::exists((std::filesystem::path)sConfigFolder))
    {
        std::filesystem::create_directory((std::filesystem::path)sConfigFolder);
    }
    else
    {
        std::filesystem::remove_all((std::filesystem::path)sConfigFolder);
        std::filesystem::create_directory((std::filesystem::path)sConfigFolder);
    }
    ExtractBaseline();
#define NOCHAR 9
    char cConfigContent[NOCHAR] = {};
    std::string sConfigFileName = "";

    // IIR Filter
    if (dSamplePeriod != 0.0)
    {
        CalIIRFilterParameter();
        sConfigFileName = sConfigFolder + "/IIRFilterConfig.dat";
        std::ofstream ofsIIRFilterConfig(sConfigFileName, std::ios::binary);
        if (!ofsIIRFilterConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing IIR filter config file failed."});
            return;
        }
        for (int i = 0; i < u8IIRFilterSize; i++)
        {
            emit SignalDataAnalysis(
                {0, "IIR filter parameter " + QString::number(i) + ": " + QString::number(au32IIRFilter[i]) + "\n"});
            // IIR Filter
            cConfigContent[0] = 0x00 + (2 * i) % 16;
            cConfigContent[1] = 0x10 + (2 * i) / 16;
            cConfigContent[2] = 0x21;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + ((uint16_t)au32IIRFilter[i] & 0x0F);
            cConfigContent[5] = 0x50 + (((uint16_t)au32IIRFilter[i] >> 4) & 0x0F);
            cConfigContent[6] = 0x60 + (((uint16_t)au32IIRFilter[i] >> 8) & 0x0F);
            cConfigContent[7] = 0x70 + (((uint16_t)au32IIRFilter[i] >> 12) & 0x0F);
            cConfigContent[8] = 0x83;
            ofsIIRFilterConfig.write(cConfigContent, NOCHAR);
            // emit SignalDataAnalysis({static_cast<int>(static_cast<double>(i) * 100 / u8IIRFilterSize), "Writing IIR
            // filter config file.\n"});
        }
        ofsIIRFilterConfig.close();
        emit SignalDataAnalysis({100, "Writing IIR filter config file done."});

        sConfigFileName = sConfigFolder + "/BaselineConfig.dat";
        std::ofstream ofsBaselineConfig(sConfigFileName, std::ios::binary);
        if (!ofsBaselineConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing baseline config file failed.\n"});
            return;
        }
        for (int i = 0; i < u8BaselineSize; i++)
        {
            emit SignalDataAnalysis(
                {0, "Baseline parameter " + QString::number(i) + ": " + QString::number(au32Baseline[i])});
            cConfigContent[0] = 0x02 + (2 * i) % 16;
            cConfigContent[1] = 0x11 + (2 * i) / 16;
            cConfigContent[2] = 0x21;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + ((uint16_t)au32Baseline[i] & 0x0F);
            cConfigContent[5] = 0x50 + (((uint16_t)au32Baseline[i] >> 4) & 0x0F);
            cConfigContent[6] = 0x60 + (((uint16_t)au32Baseline[i] >> 8) & 0x0F);
            cConfigContent[7] = 0x70 + (((uint16_t)au32Baseline[i] >> 12) & 0x0F);
            cConfigContent[8] = 0x83;
            ofsBaselineConfig.write(cConfigContent, NOCHAR);
            emit SignalDataAnalysis(
                {static_cast<int>(static_cast<double>(i) * 100 / u8BaselineSize), "Writing baseline config file.\n"});
        }
        ofsBaselineConfig.close();
        emit SignalDataAnalysis({100, "Writing baseline config file done.\n"});
    }

    // int iRiseStep = 0;
    if (iRiseStep != 0)
    {
        sConfigFileName = sConfigFolder + "/RiseStepConfig.dat";
        std::ofstream ofsRiseStepConfig(sConfigFileName, std::ios::binary);
        if (!ofsRiseStepConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing rise step config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Rise step parameter: " + QString::number(iRiseStep) + "\n"});
        // Rise Step 0x1810
        cConfigContent[0] = 0x00;
        cConfigContent[1] = 0x11;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + iRiseStep % 16;
        cConfigContent[5] = 0x50 + iRiseStep / 16;
        cConfigContent[6] = 0x60;
        cConfigContent[7] = 0x70;
        cConfigContent[8] = 0x83;
        ofsRiseStepConfig.write(cConfigContent, NOCHAR);
        ofsRiseStepConfig.close();
        emit SignalDataAnalysis({100, "Writing rise step config file done.\n"});
    }

    // int iCompThres = 0;
    if (iCompThres != 0)
    {
        for (auto &[u16ChannelIndex, adMeanSigma] : umBaseOfChannel)
        {
            sConfigFileName = sConfigFolder + "/CompThresConfig_" + std::to_string(u16ChannelIndex) + ".dat";
            std::ofstream ofsCompThresConfig(sConfigFileName, std::ios::binary);
            if (!ofsCompThresConfig.is_open())
            {
                emit SignalDataAnalysis({0, "Writing comp thres config file failed.\n"});
                return;
            }
            emit SignalDataAnalysis({0, "Comp thres parameter: " + QString::number(iCompThres) + "\n"});
            // Comp Thres 0x1808 0x180A 0x180C
            cConfigContent[0] = 0x08;
            cConfigContent[1] = 0x10;
            cConfigContent[2] = 0x28;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + u16ChannelIndex % 16;
            cConfigContent[5] = 0x50 + u16ChannelIndex / 16;
            cConfigContent[6] = 0x60;
            cConfigContent[7] = 0x70;
            cConfigContent[8] = 0x83;
            ofsCompThresConfig.write(cConfigContent, NOCHAR);

            cConfigContent[0] = 0x0B;
            cConfigContent[1] = 0x10;
            cConfigContent[2] = 0x28;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40;
            cConfigContent[5] = 0x50;
            cConfigContent[6] = 0x60;
            cConfigContent[7] = 0x70;
            cConfigContent[8] = 0x83;
            ofsCompThresConfig.write(cConfigContent, NOCHAR);

            cConfigContent[0] = 0x0A;
            cConfigContent[1] = 0x10;
            cConfigContent[2] = 0x28;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + ((uint16_t)(adMeanSigma[0] + adMeanSigma[1] * iCompThres) & 0x0F);
            cConfigContent[5] = 0x50 + (((uint16_t)(adMeanSigma[0] + adMeanSigma[1] * iCompThres) >> 4) & 0x0F);
            cConfigContent[6] = 0x60 + (((uint16_t)(adMeanSigma[0] + adMeanSigma[1] * iCompThres) >> 8) & 0x0F);
            cConfigContent[7] = 0x70 + (((uint16_t)(adMeanSigma[0] + adMeanSigma[1] * iCompThres) >> 12) & 0x0F);
            cConfigContent[8] = 0x83;
            ofsCompThresConfig.write(cConfigContent, NOCHAR);

            cConfigContent[0] = 0x0C;
            cConfigContent[1] = 0x10;
            cConfigContent[2] = 0x28;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x41;
            cConfigContent[5] = 0x50;
            cConfigContent[6] = 0x60;
            cConfigContent[7] = 0x70;
            cConfigContent[8] = 0x83;
            ofsCompThresConfig.write(cConfigContent, NOCHAR);

            ofsCompThresConfig.close();

            emit SignalDataAnalysis({static_cast<int>(static_cast<double>(u16ChannelIndex) * 100 / u8MaxChannelNumber),
                                     "Writing comp thres config file."});
        }
    }
    // int iTrigChanNum = 0;
    if (iTrigChanNum != 0)
    {
        sConfigFileName = sConfigFolder + "/TrigChanNumConfig.dat";
        std::ofstream ofsTrigChanNumConfig(sConfigFileName, std::ios::binary);
        if (!ofsTrigChanNumConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing trig chan num config file failed."});
            return;
        }
        emit SignalDataAnalysis({0, "Trig chan num parameter: " + QString::number(iTrigChanNum) + "\n"});
        // Trig Chan Num 0x1802
        cConfigContent[0] = 0x02;
        cConfigContent[1] = 0x10;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + iTrigChanNum % 16;
        cConfigContent[5] = 0x50 + iTrigChanNum / 16;
        cConfigContent[6] = 0x60;
        cConfigContent[7] = 0x70;
        cConfigContent[8] = 0x83;
        ofsTrigChanNumConfig.write(cConfigContent, NOCHAR);
        ofsTrigChanNumConfig.close();
        emit SignalDataAnalysis({100, "Writing trig chan num config file done.\n"});
    }
    // int iTrigDelay = 0;
    if (iTrigDelay != 0)
    {
        sConfigFileName = sConfigFolder + "/TrigDelayConfig.dat";
        std::ofstream ofsTrigDelayConfig(sConfigFileName, std::ios::binary);
        if (!ofsTrigDelayConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing trig delay config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Trig delay parameter: " + QString::number(iTrigDelay) + "\n"});
        // Trig Delay 0x1804
        cConfigContent[0] = 0x04;
        cConfigContent[1] = 0x10;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + ((uint16_t)(iTrigDelay)&0x0F);
        cConfigContent[5] = 0x50 + (((uint16_t)(iTrigDelay) >> 4) & 0x0F);
        cConfigContent[6] = 0x60 + (((uint16_t)(iTrigDelay) >> 8) & 0x0F);
        cConfigContent[7] = 0x70 + (((uint16_t)(iTrigDelay) >> 12) & 0x0F);
        cConfigContent[8] = 0x83;
        ofsTrigDelayConfig.write(cConfigContent, NOCHAR);
        ofsTrigDelayConfig.close();
        emit SignalDataAnalysis({100, "Writing trig delay config file done.\n"});
    }
    // int iTrigWait = 0;
    if (iTrigWait != 0)
    {
        sConfigFileName = sConfigFolder + "/TrigWaitConfig.dat";
        std::ofstream ofsTrigWaitConfig(sConfigFileName, std::ios::binary);
        if (!ofsTrigWaitConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing trig wait config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Trig wait parameter: " + QString::number(iTrigWait) + "\n"});
        // Trig Wait 0x180E
        cConfigContent[0] = 0x0E;
        cConfigContent[1] = 0x10;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + iTrigWait % 16;
        cConfigContent[5] = 0x50 + iTrigWait / 16;
        cConfigContent[6] = 0x60;
        cConfigContent[7] = 0x70;
        cConfigContent[8] = 0x83;
        ofsTrigWaitConfig.write(cConfigContent, NOCHAR);
        ofsTrigWaitConfig.close();
        emit SignalDataAnalysis({100, "Writing trig wait config file done.\n"});
    }
    // int iDiscSampCycle = 0;
    if (iDiscSampCycle != 0)
    {
        sConfigFileName = sConfigFolder + "/DiscSampCycleConfig.dat";
        std::ofstream ofsDiscSampCycleConfig(sConfigFileName, std::ios::binary);
        if (!ofsDiscSampCycleConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing disc samp cycle config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Disc samp cycle parameter: " + QString::number(iDiscSampCycle) + "\n"});
        // Disc Samp Cycle 0x1816 0x1814
        cConfigContent[0] = 0x04;
        cConfigContent[1] = 0x11;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + ((uint16_t)(iDiscSampCycle)&0x0F);
        cConfigContent[5] = 0x50 + (((uint16_t)(iDiscSampCycle) >> 4) & 0x0F);
        cConfigContent[6] = 0x60 + (((uint16_t)(iDiscSampCycle) >> 8) & 0x0F);
        cConfigContent[7] = 0x70 + (((uint16_t)(iDiscSampCycle) >> 12) & 0x0F);
        cConfigContent[8] = 0x83;
        ofsDiscSampCycleConfig.write(cConfigContent, NOCHAR);
        cConfigContent[0] = 0x06;
        cConfigContent[1] = 0x11;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40 + (((iDiscSampCycle) >> 16) & 0x0F);
        cConfigContent[5] = 0x50 + (((iDiscSampCycle) >> 20) & 0x0F);
        cConfigContent[6] = 0x60 + (((iDiscSampCycle) >> 24) & 0x0F);
        cConfigContent[7] = 0x70 + (((iDiscSampCycle) >> 28) & 0x0F);
        cConfigContent[8] = 0x83;
        ofsDiscSampCycleConfig.write(cConfigContent, NOCHAR);
        ofsDiscSampCycleConfig.close();
    }
    if (bIsTimeCharge)
    {
        sConfigFileName = sConfigFolder + "/DataFormatConfig.dat";
        std::ofstream ofsDataFormatConfig(sConfigFileName, std::ios::binary);
        if (!ofsDataFormatConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing data format config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Data format parameter: " + QString::number(bIsTimeCharge) + "\n"});
        // Data Format 0x1812
        cConfigContent[0] = 0x02;
        cConfigContent[1] = 0x11;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x41;
        cConfigContent[5] = 0x50;
        cConfigContent[6] = 0x60;
        cConfigContent[7] = 0x70;
        cConfigContent[8] = 0x83;
        ofsDataFormatConfig.write(cConfigContent, NOCHAR);
        ofsDataFormatConfig.close();
    }
    else
    {
        sConfigFileName = sConfigFolder + "/DataFormatConfig.dat";
        std::ofstream ofsDataFormatConfig(sConfigFileName, std::ios::binary);
        if (!ofsDataFormatConfig.is_open())
        {
            emit SignalDataAnalysis({0, "Writing data format config file failed.\n"});
            return;
        }
        emit SignalDataAnalysis({0, "Data format parameter: " + QString::number(bIsTimeCharge) + "\n"});
        // Data Format 0x1812
        cConfigContent[0] = 0x02;
        cConfigContent[1] = 0x11;
        cConfigContent[2] = 0x28;
        cConfigContent[3] = 0x31;
        cConfigContent[4] = 0x40;
        cConfigContent[5] = 0x50;
        cConfigContent[6] = 0x60;
        cConfigContent[7] = 0x70;
        cConfigContent[8] = 0x83;
        ofsDataFormatConfig.write(cConfigContent, NOCHAR);
        ofsDataFormatConfig.close();
    }
}

void DataAnalysis::WriteFilterFile()
{
    std::ofstream ofsFilterFile(sDataFileNam + "FilterConfig.dat", std::ios::binary);
    if (!ofsFilterFile.is_open())
    {
        emit SignalDataAnalysis({0, "Writing filter config file failed.\n"});
        return;
    }
    emit SignalDataAnalysis({0, "Writing filter config file.\n"});
    char cConfigContent[NOCHAR] = {};

    if (dSamplePeriod != 0)
    {
        for (int i = 0; i < u8IIRFilterSize; i++)
        {
            emit SignalDataAnalysis(
                {0, "IIR filter parameter " + QString::number(i) + ": " + QString::number(au32IIRFilter[i]) + "\n"});
            cConfigContent[0] = 0x00 + (2 * i) % 16;
            cConfigContent[1] = 0x10 + (2 * i) / 16;
            cConfigContent[2] = 0x21;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + ((uint16_t)au32IIRFilter[i] & 0x0F);
            cConfigContent[5] = 0x50 + (((uint16_t)au32IIRFilter[i] >> 4) & 0x0F);
            cConfigContent[6] = 0x60 + (((uint16_t)au32IIRFilter[i] >> 8) & 0x0F);
            cConfigContent[7] = 0x70 + (((uint16_t)au32IIRFilter[i] >> 12) & 0x0F);
            cConfigContent[8] = 0x83;
            ofsFilterFile.write(cConfigContent, NOCHAR);
            emit SignalDataAnalysis(
                {static_cast<int>(static_cast<double>(i) * 100 / 3), "Writing filter config file.\n"});
        }
        for (int i = 0; i < u8BaselineSize; i++)
        {
            emit SignalDataAnalysis(
                {0, "Baseline parameter " + QString::number(i) + ": " + QString::number(au32Baseline[i]) + "\n"});
            cConfigContent[0] = 0x02 + (2 * i) % 16;
            cConfigContent[1] = 0x11 + (2 * i) / 16;
            cConfigContent[2] = 0x21;
            cConfigContent[3] = 0x31;
            cConfigContent[4] = 0x40 + ((uint16_t)au32Baseline[i] & 0x0F);
            cConfigContent[5] = 0x50 + (((uint16_t)au32Baseline[i] >> 4) & 0x0F);
            cConfigContent[6] = 0x60 + (((uint16_t)au32Baseline[i] >> 8) & 0x0F);
            cConfigContent[7] = 0x70 + (((uint16_t)au32Baseline[i] >> 12) & 0x0F);
            cConfigContent[8] = 0x83;
            ofsFilterFile.write(cConfigContent, NOCHAR);
            emit SignalDataAnalysis(
                {static_cast<int>(static_cast<double>(i) * 100 / 3), "Writing filter config file.\n"});
        }
    }
    ofsFilterFile.close();
    emit SignalDataAnalysis({100, "Writing filter config file done.\n"});
}

void DataAnalysis::ReadDataFile()
{
    emit SignalDataAnalysis({0, "Reading dat file...\n"});
    // Read dat file
    ifsDataFile.open(sDataFileName, std::ios::ate | std::ios::binary);
    if (!ifsDataFile.is_open())
    {
        emit SignalDataAnalysis({0, "Reading dat file failed.\n"});
        return;
    }
    ssDataFileSize = ifsDataFile.tellg();
    ifsDataFile.seekg(0, std::ios::beg);
    emit SignalDataAnalysis({0, "File size: " + QString::number(ssDataFileSize) + " bytes.\n"});
    // std::cout << "File size: " << ssDataFileSize << " bytes." << std::endl;
    vu8DataBuffer.resize(ssDataFileSize);
    ifsDataFile.read(reinterpret_cast<char *>(vu8DataBuffer.data()), ssDataFileSize);
    ifsDataFile.close();

    emit SignalDataAnalysis({100, "Reading dat file done.\n"});
}

void DataAnalysis::ReadRootFile(std::string rootFileName)
{
    emit SignalDataAnalysis({0, "Reading root file...\n"});
    // Read root file
    if (tFile != nullptr)
    {
        tFile->Close();
        delete tFile;
        tFile = nullptr;
    }
    // if (tFile->Open(sRootFileName.c_str(), "READ") != 0)
    if ((tFile = new TFile(rootFileName.c_str(), "READ")) == nullptr)
    {
        emit SignalDataAnalysis({0, "Reading root file failed: open failed.\n"});
        return;
    }
    tTree = dynamic_cast<TTree *>(tFile->Get("tree"));
    if (tTree == nullptr)
    {
        emit SignalDataAnalysis({0, "Reading root file failed: tree null.\n"});
        return;
    }
    else
    {
        emit SignalDataAnalysis({100, QString::number(tTree->GetEntries()) + " entries read.\n"});
    }
}

void DataAnalysis::FindClosestToHalfMax(const uint16_t *au16ADCdata, size_t sDataSize, uint16_t &u16IndexOfPeak,
                                        uint16_t &u16IndexOfHalfMax, const uint16_t &u16MeanOfBaseline)
{
    // Find the peak position
    const uint16_t *iterMaxElement = std::max_element(au16ADCdata, au16ADCdata + sDataSize);
    u16IndexOfPeak = static_cast<uint16_t>(iterMaxElement - au16ADCdata);

    // Calculate halfMax
    uint16_t u16HalfMax = (*iterMaxElement + u16MeanOfBaseline) / 2;

    // Initialize the minimum difference and the corresponding index
    uint16_t u16MinDiff = 0xFFFF;
    u16IndexOfHalfMax = 0; // Ensure a default value when halfMax is not found

    // Use an index variable to track the position to avoid using std::distance in the loop
    uint16_t u16CurrentIndex = 0;
    for (const uint16_t *it = au16ADCdata; it != iterMaxElement; ++it, ++u16CurrentIndex)
    {
        uint16_t u16CurrentDiff = std::abs(static_cast<int>(*it) - static_cast<int>(u16HalfMax));
        if (u16CurrentDiff < u16MinDiff)
        {
            u16MinDiff = u16CurrentDiff;
            u16IndexOfHalfMax = u16CurrentIndex;
        }
    }
}

void DataAnalysis::ExtractBaseline()
{
    if (tTree == nullptr)
    {
        emit SignalDataAnalysis({0, "No data to extract baseline.\n"});
        return;
    }
    else
    {
        emit SignalDataAnalysis({0, "tTree entries: " + QString::number(tTree->GetEntries()) + "\n"});
    }
    umBaseOfChannel.reserve(u8MaxChannelNumber);
    TTreeReader reader(tTree);
    TTreeReaderValue<uint8_t> rChannelIndex(reader, "ChannelIndex");
    TTreeReaderValue<uint16_t> rMeanOfBaseline(reader, "MeanOfBaseline");
    TTreeReaderValue<double> rSigmaOfBaseline(reader, "SigmaOfBaseline");

    while (reader.Next())
    {
        uint8_t u8rChannelIndex = *rChannelIndex;
        uint16_t u16rMeanOfBaseline = *rMeanOfBaseline;
        double drSigmaOfBaseline = *rSigmaOfBaseline;
        if (umBaseOfChannel.find(u8rChannelIndex) == umBaseOfChannel.end())
        {
            umBaseOfChannel[u8rChannelIndex][0] = u16rMeanOfBaseline;
            umBaseOfChannel[u8rChannelIndex][1] = drSigmaOfBaseline;
            umBaseOfChannel[u8rChannelIndex][2] = 1;
        }
        else
        {
            umBaseOfChannel[u8rChannelIndex][0] += u16rMeanOfBaseline;
            umBaseOfChannel[u8rChannelIndex][1] += drSigmaOfBaseline;
            umBaseOfChannel[u8rChannelIndex][2]++;
        }
    }
    for (auto &[key, value] : umBaseOfChannel)
    {
        value[0] /= value[2];
        value[1] /= value[2];
    }
}

void DataAnalysis::CalIIRFilterCRRParameter(double parameters[3], double Ts, double R1, double R2, double C1)
{
    double b0 = R2 / (R1 + R2) * (1 + 2 / Ts * C1 * R1) / (1 + 2 / Ts * C1 * R1 * R2 / (R1 + R2));
    double b1 = R2 / (R1 + R2) * (1 - 2 / Ts * C1 * R1) / (1 + 2 / Ts * C1 * R1 * R2 / (R1 + R2));
    double a1 = -(1 - 2 / Ts * C1 * R1 * R2 / (R1 + R2)) / (1 + 2 / Ts * C1 * R1 * R2 / (R1 + R2));
    // std::cout << "b0: " << b0 << std::endl;
    // std::cout << "b1: " << b1 << std::endl;
    // std::cout << "a1: " << a1 << std::endl;
    parameters[0] = b0;
    parameters[1] = b1;
    parameters[2] = a1;
}

void DataAnalysis::CalIIRFilterCRParameter(double parameters[3], double Ts, double Magnification, double R, double C)
{
    double b0 = Magnification * 2 / Ts * R * C / (1 + 2 / Ts * R * C);
    double b1 = Magnification * 2 / Ts * R * C / (1 + 2 / Ts * R * C);
    double a1 = -(1 - 2 / Ts * R * C) / (1 + 2 / Ts * R * C);
    // std::cout << "Mag: " << Magnification << std::endl;
    // std::cout << "Ts: " << Ts << std::endl;
    // std::cout << "C: " << C << std::endl;
    // std::cout << "R: " << R << std::endl;
    // std::cout << "b0: " << b0 << std::endl;
    // std::cout << "b1: " << b1 << std::endl;
    // std::cout << "a1: " << a1 << std::endl;
    parameters[0] = b0;
    parameters[1] = b1;
    parameters[2] = a1;
}

void DataAnalysis::CalIIRFilterRCParameter(double parameters[3], double Ts, double Magnification, double R, double C)
{
    double b0 = Magnification / (1 + 2 / Ts * R * C);
    double b1 = Magnification / (1 + 2 / Ts * R * C);
    double a1 = -(1 - 2 / Ts * R * C) / (1 + 2 / Ts * R * C);
    // std::cout << "Mag: " << Magnification << std::endl;
    // std::cout << "Ts: " << Ts << std::endl;
    // std::cout << "C: " << C << std::endl;
    // std::cout << "R: " << R << std::endl;
    // std::cout << "b0: " << b0 << std::endl;
    // std::cout << "b1: " << b1 << std::endl;
    // std::cout << "a1: " << a1 << std::endl;
    parameters[0] = b0;
    parameters[1] = b1;
    parameters[2] = a1;
}

void DataAnalysis::CalIIRFilterParameter()
{
    double dIIRFilterCRRParameter[3] = {};
    double dIIRFilterRC1Parameter[3] = {};
    double dIIRFilterRC2Parameter[3] = {};
    CalIIRFilterCRRParameter(dIIRFilterCRRParameter, dSamplePeriod, dCR_R1_M, dCR_R2_R, dCR_C);
    CalIIRFilterRCParameter(dIIRFilterRC1Parameter, dSamplePeriod, dRC1_M, dRC1_R, dRC1_C);
    CalIIRFilterRCParameter(dIIRFilterRC2Parameter, dSamplePeriod, dRC2_M, dRC2_R, dRC2_C);

    uint8_t u8IIRFilterPrecision = 10;
    Decimal2binary(dIIRFilterCRRParameter[0], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[0]));
    Decimal2binary(dIIRFilterCRRParameter[1], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[1]));
    Decimal2binary(dIIRFilterCRRParameter[2], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[2]));
    Decimal2binary(dIIRFilterRC1Parameter[0], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[3]));
    Decimal2binary(dIIRFilterRC1Parameter[1], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[4]));
    Decimal2binary(dIIRFilterRC1Parameter[2], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[5]));
    Decimal2binary(dIIRFilterRC2Parameter[0], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[6]));
    Decimal2binary(dIIRFilterRC2Parameter[1], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[7]));
    Decimal2binary(dIIRFilterRC2Parameter[2], u8IIRFilterPrecision, *reinterpret_cast<int *>(&au32IIRFilter[8]));

    uint8_t u8BaselineIntegerPrecision = 12;
    uint8_t u8BaselineDecimalPrecision = 12;
    au32Baseline[0] = static_cast<uint32_t>(dCR_OutputBaseline);
    int iBaselineTemp = 0;
    const int MAX10BITS = 0b0111111111;
    double dAdjustBaseline = dCR_OutputBaseline * ((MAX10BITS - au32IIRFilter[2] + 0b1) << 3);
    Decimal2binary(dAdjustBaseline, u8BaselineIntegerPrecision, u8BaselineDecimalPrecision, iBaselineTemp);
    au32Baseline[1] = iBaselineTemp & 0xFFFF;
    au32Baseline[2] = iBaselineTemp >> 16;
}

void DataAnalysis::Decimal2binary(double decimal, int precision, int &binary)
{
    binary = 0;
    bool isNegative = false;
    if (decimal < 0)
    {
        isNegative = true;
        decimal = -decimal;
    }

    for (int i = 0; i < (precision - 1); ++i)
    {
        decimal *= 2;
        binary = binary * 2 + static_cast<int>(decimal);
        decimal -= static_cast<int>(decimal);
    }
    if (isNegative)
    {
        for (int i = 0; i < precision; ++i)
        {
            binary = binary ^ (1 << i);
        }
        binary += 1;
    }
}

void DataAnalysis::Decimal2binary(double decimal, int intPrecision, int decPrecision, int &binary)
{
    binary = 0;
    bool isNegative = false;
    if (decimal < 0)
    {
        isNegative = true;
        decimal = -decimal;
    }

    int integerPart = static_cast<int>(decimal);
    double decimalPart = decimal - integerPart;

    // int integerWidth = std::ceil(log2(integerPart+1));

    for (int j = 0; j < intPrecision; ++j)
    {
        binary += (integerPart % 2) * std::pow(2, j);
        integerPart /= 2;
    }

    for (int i = 0; i < decPrecision; ++i)
    {
        decimalPart *= 2;
        binary = binary * 2 + static_cast<int>(decimalPart);
        decimalPart -= static_cast<int>(decimalPart);
    }

    if (isNegative)
    {
        for (int i = 0; i < intPrecision + decPrecision + 1; ++i)
        {
            binary = binary ^ (1 << i);
        }
        binary += 1;
    }
}

double DataAnalysis::Distance(const TPoint &p1, const TPoint &p2)
{
    return std::sqrt(std::pow(p1.GetX() - p2.GetX(), 2) + std::pow(p1.GetY() - p2.GetY(), 2));
}

double DataAnalysis::CalculatePolylineLengthFromNearest(std::vector<TPoint> &points)
{
    if (points.empty())
        return 0.0;

    // 按 Y 值找到 Y 最大的点
    auto it = std::max_element(points.begin(), points.end(),
                               [](const TPoint &a, const TPoint &b) { return a.GetY() < b.GetY(); });
    TPoint currentPoint = *it;
    points.erase(it);

    double totalLength = 0.0;
    while (!points.empty())
    {
        // 找到距离最近的点
        auto nearestIt = std::min_element(points.begin(), points.end(), [&](const TPoint &a, const TPoint &b) {
            return Distance(currentPoint, a) < Distance(currentPoint, b);
        });
        totalLength += Distance(currentPoint, *nearestIt);
        currentPoint = *nearestIt;
        points.erase(nearestIt);
    }

    return totalLength;
}

std::vector<TPoint> DataAnalysis::CalculatePolylineLengthFromNearest(const std::vector<TPoint> &points,
                                                                     Float_t &totalLength)
{
    std::vector<TPoint> sortedPoints;
    totalLength = 0.0;

    if (points.empty())
        return sortedPoints;

    // 创建一个可修改的副本
    std::vector<TPoint> tempPoints = points;

    // 按 Y 值找到 Y 最大的点
    auto it = std::max_element(tempPoints.begin(), tempPoints.end(),
                               [](const TPoint &a, const TPoint &b) { return a.GetY() < b.GetY(); });
    TPoint currentPoint = *it;
    sortedPoints.push_back(currentPoint);
    tempPoints.erase(it);

    while (!tempPoints.empty())
    {
        // 找到距离最近的点
        auto nearestIt = std::min_element(tempPoints.begin(), tempPoints.end(), [&](const TPoint &a, const TPoint &b) {
            return Distance(currentPoint, a) < Distance(currentPoint, b);
        });
        totalLength += Distance(currentPoint, *nearestIt);
        currentPoint = *nearestIt;
        sortedPoints.push_back(currentPoint);
        tempPoints.erase(nearestIt);
    }

    return sortedPoints;
}
