#pragma once
#include "DpuAcquisitionWorker.h"
#include <functional>

class IDeviceControlService {
public:
    virtual ~IDeviceControlService() = default;
    virtual void runBaseline(const BaselineRunConfig &config) = 0;
    virtual void runSignal(const SignalRunConfig &config) = 0;
    virtual void stop() = 0;

    std::function<void(const QString &)> onLog;
    std::function<void(int)> onNetworkProgress;
    std::function<void(int)> onExtractProgress;
};
