#pragma once
#include "IDeviceControlService.h"
#include <QThread>

class DesktopDeviceControlService : public QObject, public IDeviceControlService {
    Q_OBJECT
public:
    explicit DesktopDeviceControlService(QObject *parent=nullptr);
    ~DesktopDeviceControlService() override;
    void runBaseline(const BaselineRunConfig &config) override;
    void runSignal(const SignalRunConfig &config) override;
    void stop() override;
private:
    QThread workerThread;
    DpuAcquisitionWorker *worker = nullptr;
};
