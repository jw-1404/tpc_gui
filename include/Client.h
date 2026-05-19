#pragma once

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
#include <QThread>
#include <cstdint>
#include <qobject.h>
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

class Client : public QObject
{
    Q_OBJECT
  private:
    // 1. create listening socket
    int fd;

    // 2. connect IP and port to socket
    struct sockaddr_in saddr;
    int ret;

    int64_t len;
    int iProgress;
    std::string sMessage;
    std::string sMessageTemp;

    // std::vector<uint8_t> sendBuffer;
    char sendBuffer[NOCHAR];
    char recvBuffer[NOCHAR];
    // int recvTimeOutFlag = 0;

    std::thread tEmitSignal;
    std::atomic<bool> bStop;
    void EmitSignal();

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
