#include "DpuAcquisitionWorker.h"
#include <chrono>
#include <thread>

namespace
{
constexpr int kDpuPort = 4660;
const std::string kDpuIp = "192.168.10.16";
}

DpuAcquisitionWorker::DpuAcquisitionWorker(QObject *parent) : QObject(parent)
{
}

void DpuAcquisitionWorker::runBaseline(BaselineRunConfig config)
{
    stopRequested = false;

    Client client;
    QObject::connect(&client, &Client::signalClient, [this](const ClientSignal &signal) {
        if (!signal.sMessage.isEmpty())
            emit logMessage(signal.sMessage);
        if (signal.iProgress != -1)
            emit networkProgress(signal.iProgress);
    });

    if (!prepareClient(client))
    {
        emit finished();
        return;
    }

    client.sendFile((config.cmdFolder + "1_reset.dat").c_str());
    std::this_thread::sleep_for(std::chrono::milliseconds(10000));
    if (shouldStop())
    {
        emit finished();
        return;
    }

    client.createSocket();
    client.connectServer();
    client.sendFile((config.cmdFolder + "2_self_trig.dat").c_str());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    client.sendFile((config.cmdFolder + "3_DDR_rst.dat").c_str());
    std::this_thread::sleep_for(std::chrono::milliseconds(5000));

    if (!config.filterFile.empty())
    {
        client.sendFile(config.filterFile.c_str());
        emit logMessage(QStringLiteral("Filter file sent."));
    }

    client.sendFile((config.cmdFolder + "4_trig_en.dat").c_str());
    client.receiveFile(config.saveFileName, config.fileSizeBytes, config.receiveTimeMinutes);
    client.sendFile((config.cmdFolder + "5_trig_dis.dat").c_str());
    client.close();

    emit finished();
}

void DpuAcquisitionWorker::runSignal(SignalRunConfig config)
{
    stopRequested = false;

    for (int i = 0; i < config.count && !shouldStop(); ++i)
    {
        emit signalIteration(i);

        std::string subFileName =
            config.saveFileName.substr(0, config.saveFileName.rfind(".dat")) + "_" + std::to_string(i) + ".dat";

        Client client;
        QObject::connect(&client, &Client::signalClient, [this](const ClientSignal &signal) {
            if (!signal.sMessage.isEmpty())
                emit logMessage(signal.sMessage);
            if (signal.iProgress != -1)
                emit networkProgress(signal.iProgress);
        });

        if (!prepareClient(client))
            break;

        client.sendFile((config.cmdFolder + "1_reset.dat").c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(20000));
        if (shouldStop())
            break;

        client.createSocket();
        client.connectServer();
        client.sendFile((config.cmdFolder + "2_hit_trig.dat").c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        client.sendFile((config.cmdFolder + "3_DDR_rst.dat").c_str());
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));

        if (!config.thresholdFolder.empty())
            client.sendFolder(config.thresholdFolder.c_str());

        MapExtract mapExtract;
        QObject::connect(&mapExtract, &MapExtract::SignalMapData, [this](const HitPoint &hitPoint) {
            if (hitPoint.Fill == 0)
            {
                emit extractProgress(hitPoint.Progress);
                return;
            }
            emit hitReady(hitPoint);
        });

        std::thread extractThread(&MapExtract::Setup, &mapExtract, subFileName);

        client.sendFile((config.cmdFolder + "4_trig_en.dat").c_str());
        client.receiveFile(subFileName, config.fileSizeBytes, config.receiveTimeMinutes);
        mapExtract.Stop();
        extractThread.join();
        client.sendFile((config.cmdFolder + "5_trig_dis.dat").c_str());
        client.close();

        emit saveCanvasRequested(QString::fromStdString(subFileName));
    }

    emit finished();
}

void DpuAcquisitionWorker::requestStop()
{
    stopRequested = true;
}

bool DpuAcquisitionWorker::prepareClient(Client &client)
{
    client.SetParameters({kDpuPort, kDpuIp});
    client.createSocket();
    return client.connectServer() == 0;
}

bool DpuAcquisitionWorker::shouldStop() const
{
    return stopRequested.load();
}
