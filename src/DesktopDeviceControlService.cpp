#include "DesktopDeviceControlService.h"

DesktopDeviceControlService::DesktopDeviceControlService(QObject *parent): QObject(parent) {
    worker = new DpuAcquisitionWorker();
    worker->moveToThread(&workerThread);
    QObject::connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);
    QObject::connect(worker, &DpuAcquisitionWorker::logMessage, this, [this](const QString &m){ if(onLog) onLog(m); });
    QObject::connect(worker, &DpuAcquisitionWorker::networkProgress, this, [this](int p){ if(onNetworkProgress) onNetworkProgress(p); });
    QObject::connect(worker, &DpuAcquisitionWorker::extractProgress, this, [this](int p){ if(onExtractProgress) onExtractProgress(p); });
    workerThread.start();
}
DesktopDeviceControlService::~DesktopDeviceControlService(){ workerThread.quit(); workerThread.wait(); }
void DesktopDeviceControlService::runBaseline(const BaselineRunConfig &config){ QMetaObject::invokeMethod(worker, "runBaseline", Qt::QueuedConnection, Q_ARG(BaselineRunConfig, config)); }
void DesktopDeviceControlService::runSignal(const SignalRunConfig &config){ QMetaObject::invokeMethod(worker, "runSignal", Qt::QueuedConnection, Q_ARG(SignalRunConfig, config)); }
void DesktopDeviceControlService::stop(){ QMetaObject::invokeMethod(worker, "requestStop", Qt::QueuedConnection); }
