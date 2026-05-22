#include "Client.h"
#include <QHostAddress>
#include <QTcpSocket>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>

namespace
{
constexpr int kConnectTimeoutMs = 5000;
constexpr int kIoTimeoutMs = 30000;
const QHostAddress kLocalBindAddress(QStringLiteral("192.168.10.1"));
}

class ClientWorker : public QObject
{
  public:
    explicit ClientWorker(Client *owner) : owner(owner) {}
    ~ClientWorker() override { close(); }

    void setParameters(const ParamClient &param)
    {
        assertThread();
        serverAddress = QHostAddress(QString::fromStdString(param.psIP));
        serverPort = static_cast<quint16>(param.piPort);
        if (serverAddress.isNull())
        {
            postSignal({0, "invalid server IP: " + QString::fromStdString(param.psIP)});
        }
    }

    void createSocket()
    {
        assertThread();
        close();
        ensureSocket();

        if (!socket->bind(kLocalBindAddress, 0))
        {
            postSignal({0, "bind failed: " + socket->errorString()});
            close();
            return;
        }

        postSignal({0, "Create and bind socket successfully"});
    }

    int connectServer()
    {
        assertThread();
        ensureSocket();

        socket->connectToHost(serverAddress, serverPort);
        if (!socket->waitForConnected(kConnectTimeoutMs))
        {
            postSignal({0, "connect failed: " + socket->errorString()});
            return 1;
        }

        postSignal({0, "Socket connect sucessfully!"});
        return 0;
    }

    void sendData(const QByteArray &data)
    {
        assertThread();
        if (!isConnected())
        {
            postSignal({0, "send failed: socket is not connected"});
            return;
        }

        if (!writeAll(data.constData(), data.size()))
        {
            postSignal({0, "send failed: " + socketErrorString()});
            return;
        }

        postSignal({0, "Send data: " + QString::fromLocal8Bit(data)});
    }

    void sendFile(const QString &fileName)
    {
        assertThread();
        if (!isConnected())
        {
            postSignal({0, "send failed: socket is not connected"});
            return;
        }

        std::ifstream ifs(fileName.toStdString(), std::ios::binary);
        if (!ifs)
        {
            postSignal({0, "open failed: " + fileName});
            return;
        }

        char sendBuffer[NOCHAR];
        while (ifs.read(sendBuffer, sizeof(sendBuffer)).gcount() > 0)
        {
            if (!writeAll(sendBuffer, ifs.gcount()))
            {
                postSignal({0, "send failed: " + socketErrorString()});
                return;
            }
        }
        postSignal({0, "File " + fileName + " sent!"});
    }

    void sendFolder(const QString &folderName)
    {
        assertThread();
        std::vector<std::string> sendFileNameVec;
        for (const auto &entry : std::filesystem::directory_iterator(folderName.toStdString()))
        {
            if (entry.is_regular_file() && entry.path().extension() == ".dat")
            {
                sendFileNameVec.push_back(entry.path().string());
            }
        }

        for (size_t i = 0; i < sendFileNameVec.size(); ++i)
        {
            sendFile(QString::fromStdString(sendFileNameVec[i]));
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            int progress = sendFileNameVec.empty() ? 100 : static_cast<int>(static_cast<double>(i + 1) / sendFileNameVec.size() * 100);
            postSignal({progress, "Send file: " + QString::fromStdString(sendFileNameVec[i])});
        }
    }

    QByteArray receiveData(qint64 length)
    {
        assertThread();
        QByteArray data;
        if (!isConnected())
        {
            postSignal({0, "recv failed: socket is not connected"});
            return data;
        }

        if (!socket->bytesAvailable() && !socket->waitForReadyRead(kIoTimeoutMs))
        {
            postSignal({0, "recv failed: " + socket->errorString()});
            return data;
        }

        data = socket->read(length);
        if (data.isEmpty())
        {
            postSignal({0, "Server disconnected!"});
        }
        return data;
    }

    void receiveFile(const QString &fileName, int64_t length, int64_t time)
    {
        assertThread();
        postSignal({0, "Receive time: " + QString::number(time) + " minutes"});
        postSignal({0, "Receive size: " + QString::number(length) + " bytes"});

        std::ofstream ofs(fileName.toStdString(), std::ios::binary | std::ios::app);
        if (!ofs)
        {
            postSignal({0, "Open failed: " + fileName});
            return;
        }

        int64_t remLen = length;
        int64_t recvLen = 0;
        char recvBuffer[NOCHAR];
        auto startTime = std::chrono::steady_clock::now();
        auto endTime = startTime + std::chrono::minutes(time);
        postSignal({0, "Start receive file: " + fileName});

        while (remLen > 0 || std::chrono::steady_clock::now() < endTime)
        {
            if (!isConnected())
            {
                postSignal({0, "Server disconnected!"});
                return;
            }

            if (!socket->bytesAvailable() && !socket->waitForReadyRead(kIoTimeoutMs))
            {
                postSignal({0, "Receive time out!"});
                break;
            }

            qint64 n = socket->read(recvBuffer, sizeof(recvBuffer));
            if (n < 0)
            {
                postSignal({0, "recv failed: " + socket->errorString()});
                continue;
            }
            if (n == 0)
            {
                postSignal({0, "Server disconnected!"});
                return;
            }

            ofs.write(recvBuffer, n);
            remLen -= n;
            recvLen += n;

            if (length > 0 && remLen > 0)
            {
                int progress = static_cast<int>((length - remLen) / static_cast<double>(length) * 100);
                postSignal({progress, "Size Receive progress: " + QString::number(progress) + "%: " +
                                      QString::number(static_cast<double>(recvLen) / (1024 * 1024)) + " MB / " +
                                      QString::number(static_cast<double>(length) / (1024 * 1024)) + " MB "});
            }
            else if (time > 0)
            {
                double spentTime = static_cast<double>((std::chrono::steady_clock::now() - startTime).count());
                double totalTime = static_cast<double>((endTime - startTime).count());
                int progress = static_cast<int>(spentTime / totalTime * 100);
                postSignal({progress, "Time Receive progress: " + QString::number(progress) + "%: " +
                                      QString::number(spentTime / 1e9) + " s / " + QString::number(totalTime / 1e9) +
                                      " s: " + QString::number(static_cast<double>(recvLen) / (1024 * 1024)) + "MB "});
            }
        }
        postSignal({100, "Receive file: " + fileName + " completed!"});
    }

    int configDPU(const std::vector<std::string> &sendFileNameVec, const QString &receiveFileName, int64_t receiveLength,
                  int64_t receiveTimeOut)
    {
        assertThread();
        for (int i = 0; i < 6; ++i)
        {
            sendFile(QString::fromStdString(sendFileNameVec[i]));
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        for (int i = 6; i < (sendFileNameVec.size() - 2); i++)
        {
            sendFile(QString::fromStdString(sendFileNameVec[i]));
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }

        sendFile(QString::fromStdString(sendFileNameVec[sendFileNameVec.size() - 2]));
        receiveFile(receiveFileName, receiveLength, receiveTimeOut);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        sendFile(QString::fromStdString(sendFileNameVec[sendFileNameVec.size() - 1]));
        return 0;
    }

    void close()
    {
        assertThread();
        if (socket == nullptr)
        {
            return;
        }
        socket->disconnectFromHost();
        if (socket->state() != QAbstractSocket::UnconnectedState)
        {
            socket->waitForDisconnected(1000);
        }
        delete socket;
        socket = nullptr;
    }

  private:
    Client *owner = nullptr;
    QTcpSocket *socket = nullptr;
    QHostAddress serverAddress;
    quint16 serverPort = 0;

    void assertThread() const
    {
        Q_ASSERT(thread() == QThread::currentThread());
        if (socket != nullptr)
        {
            Q_ASSERT(socket->thread() == QThread::currentThread());
        }
    }

    void ensureSocket()
    {
        if (socket == nullptr)
        {
            socket = new QTcpSocket();
        }
    }

    bool isConnected() const
    {
        return socket != nullptr && socket->state() == QAbstractSocket::ConnectedState;
    }

    QString socketErrorString() const
    {
        return socket != nullptr ? socket->errorString() : QStringLiteral("socket is not initialized");
    }

    bool writeAll(const char *data, qint64 length)
    {
        if (!isConnected())
        {
            return false;
        }

        qint64 sent = 0;
        while (sent < length)
        {
            qint64 written = socket->write(data + sent, length - sent);
            if (written <= 0 || !socket->waitForBytesWritten(kIoTimeoutMs))
            {
                return false;
            }
            sent += written;
        }
        return true;
    }

    void postSignal(const ClientSignal &signal)
    {
        emit owner->signalClient(signal);
    }
};

template <typename Func>
static auto runOnWorker(ClientWorker *worker, Func &&func)
{
    using ReturnType = decltype(func());
    if constexpr (std::is_void_v<ReturnType>)
    {
        QMetaObject::invokeMethod(worker, [&]() { func(); }, Qt::BlockingQueuedConnection);
    }
    else
    {
        ReturnType result{};
        QMetaObject::invokeMethod(worker, [&]() { result = func(); }, Qt::BlockingQueuedConnection);
        return result;
    }
}

Client::Client()
{
    worker = new ClientWorker(this);
    worker->moveToThread(&workerThread);
    QObject::connect(&workerThread, &QThread::finished, worker, &QObject::deleteLater);
    workerThread.start();
}

Client::~Client()
{
    close();
    workerThread.quit();
    workerThread.wait();
    worker = nullptr;
}

void Client::SetParameters(const ParamClient &param)
{
    runOnWorker(worker, [&]() { worker->setParameters(param); });
}

void Client::createSocket()
{
    runOnWorker(worker, [&]() { worker->createSocket(); });
}

int Client::connectServer()
{
    return runOnWorker(worker, [&]() { return worker->connectServer(); });
}

void Client::sendData(const char *data, int length)
{
    QByteArray bytes(data, length);
    runOnWorker(worker, [&]() { worker->sendData(bytes); });
}

void Client::sendFile(const char *fileName)
{
    QString path = QString::fromLocal8Bit(fileName);
    runOnWorker(worker, [&]() { worker->sendFile(path); });
}

void Client::sendFolder(const char *folderName)
{
    QString path = QString::fromLocal8Bit(folderName);
    runOnWorker(worker, [&]() { worker->sendFolder(path); });
}

std::thread Client::sendFileAsync(const char *fileName)
{
    std::string path(fileName);
    return std::thread([this, path] { sendFile(path.c_str()); });
}

void Client::receiveData(char *data, int64_t &length)
{
    QByteArray bytes = runOnWorker(worker, [&]() { return worker->receiveData(static_cast<qint64>(length)); });
    length = bytes.size();
    if (!bytes.isEmpty())
    {
        std::memcpy(data, bytes.constData(), bytes.size());
    }
}

void Client::receiveFile(const std::string &fileName, const int64_t &length, const int64_t &time)
{
    QString path = QString::fromStdString(fileName);
    runOnWorker(worker, [&]() { worker->receiveFile(path, length, time); });
}

std::thread Client::receiveFileAsync(const std::string &fileName, const int64_t &length, const int64_t &time)
{
    return std::thread([this, fileName, length, time] { receiveFile(fileName, length, time); });
}

int Client::configDPU(const std::vector<std::string> &sendFileNameVec, const std::string &receiveFileName,
                      int64_t &receiveLength, int64_t &receiveTimeOut)
{
    QString receivePath = QString::fromStdString(receiveFileName);
    return runOnWorker(worker, [&]() { return worker->configDPU(sendFileNameVec, receivePath, receiveLength, receiveTimeOut); });
}

void Client::close()
{
    if (workerThread.isRunning() && worker != nullptr)
    {
        runOnWorker(worker, [&]() { worker->close(); });
    }
}
