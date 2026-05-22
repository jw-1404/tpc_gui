#pragma once

#include <QObject>
#include <QThread>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

#define NOCHAR 1024

struct ClientSignal
{
    int iProgress;
    QString sMessage;
};

struct ParamClient
{
    int piPort;
    std::string psIP;
};

class ClientWorker;

class Client : public QObject
{
    Q_OBJECT
  private:
    QThread workerThread;
    ClientWorker *worker = nullptr;

  public:
    Client();
    ~Client();

    void SetParameters(const ParamClient &param);
    void createSocket();
    int connectServer();
    void sendData(const char *data, int length);
    void sendFile(const char *fileName);
    void sendFolder(const char *folderName);
    std::thread sendFileAsync(const char *fileName);
    void receiveData(char *data, int64_t &length);
    void receiveFile(const std::string &fileName, const int64_t &length, const int64_t &time);
    std::thread receiveFileAsync(const std::string &fileName, const int64_t &length, const int64_t &time);
    int configDPU(const std::vector<std::string> &sendFileNameVec, const std::string &receiveFileName,
                  int64_t &receiveLength, int64_t &receiveTimeOut);
    void close();

  signals:
    void signalClient(ClientSignal);
};
