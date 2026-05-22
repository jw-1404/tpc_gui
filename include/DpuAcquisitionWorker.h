#pragma once

#include "Client.h"
#include "MapExtract.h"
#include <QMetaType>
#include <QObject>
#include <atomic>
#include <cstdint>
#include <string>

struct BaselineRunConfig
{
    std::string cmdFolder;
    std::string filterFile;
    std::string saveFileName;
    uint64_t fileSizeBytes = 0;
    uint16_t receiveTimeMinutes = 0;
};

Q_DECLARE_METATYPE(BaselineRunConfig)

struct SignalRunConfig
{
    std::string cmdFolder;
    std::string thresholdFolder;
    std::string saveFileName;
    uint16_t count = 1;
    uint64_t fileSizeBytes = 0;
    uint16_t receiveTimeMinutes = 0;
};

Q_DECLARE_METATYPE(SignalRunConfig)

class DpuAcquisitionWorker : public QObject
{
    Q_OBJECT
  public:
    explicit DpuAcquisitionWorker(QObject *parent = nullptr);

  public slots:
    void runBaseline(BaselineRunConfig config);
    void runSignal(SignalRunConfig config);
    void requestStop();

  signals:
    void logMessage(QString message);
    void networkProgress(int progress);
    void extractProgress(int progress);
    void hitReady(HitPoint hitPoint);
    void signalIteration(int index);
    void saveCanvasRequested(QString datFileName);
    void finished();

  private:
    std::atomic<bool> stopRequested = false;

    bool prepareClient(Client &client);
    bool shouldStop() const;
};
