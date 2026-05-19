#include "Client.h"
#include <chrono>
#include <cstdint>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iostream>
#include <processthreadsapi.h>
#include <qtmetamacros.h>
#include <thread>
#include <vector>
#include <winsock2.h>

Client::Client() : iProgress(0), sMessage(""), sMessageTemp("")
{
    tEmitSignal = std::thread(&Client::EmitSignal, this);
}

Client::~Client()
{
    bStop = true;
    if (tEmitSignal.joinable())
    {
        tEmitSignal.join(); // 等待线程自然退出
    }
    close();
}

void Client::EmitSignal()
{
    while (!bStop)
    {
        // do emitting or sleeping
        if (sMessage != sMessageTemp)
        {
            sMessageTemp = sMessage;
            emit signalClient({iProgress, sMessage.c_str()});
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        if (iProgress != 0)
        {
            emit signalClient({iProgress, ""});
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
    }
}

void Client::SetParameters(const ParamClient &param)
{
    // std::cout << "IP: " << param.psIP << std::endl;
    // std::cout << "Port: " << param.piPort << std::endl;
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0)
    {
        std::cerr << "WSAStartup failed: " << result << std::endl;
        emit signalClient({iProgress, "WSAStartup failed: " + QString::number(result)});
        // sMessage = "WSAStartup failed: " + std::to_string(result);
        // exit(EXIT_FAILURE);
        return;
    }
    saddr.sin_family = AF_INET;
    inet_pton(AF_INET, param.psIP.c_str(), &saddr.sin_addr.s_addr); // server IP
    saddr.sin_port = htons(param.piPort);

    // createSocket();
    // connectServer();
}

void Client::createSocket()
{
    // 1. create socket
    fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == INVALID_SOCKET)
    {
        std::cerr << "socket failed: " << WSAGetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "socket failed: " + QString::number(WSAGetLastError())});
        // sMessage = "socket failed: " + std::to_string(WSAGetLastError());
        return;
    }
    //printf("Create socket sucessfully!");
    //emit signalClient({iProgress, "Create socket sucessfully!"});
    // sMessage = "Create socket sucessfully!";

    // by yong: bind to specific ip
    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(0);   // 0 = let Windows choose local port

    int ret = inet_pton(AF_INET, "192.168.10.1", &localAddr.sin_addr);
    if (ret != 1)
    {
        emit signalClient({iProgress, "invalid local IP: 192.168.10.1"});
        closesocket(fd);
        fd = INVALID_SOCKET;
        return;
    }

    // bind client socket to specified local Ethernet IP
    if (bind(fd, reinterpret_cast<sockaddr*>(&localAddr), sizeof(localAddr)) == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        emit signalClient({iProgress, "bind failed: " + QString::number(err)});
        closesocket(fd);
        fd = INVALID_SOCKET;
        return;
    }

    emit signalClient({iProgress, "Create and bind socket successfully"});
}

int Client::connectServer()
{
    // 2. bind IP and port to socket
    ret = ::connect(fd, (struct sockaddr *)&saddr, sizeof(saddr));
    if (ret == SOCKET_ERROR)
    {
        std::cerr << "connect failed: " << WSAGetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "connect failed: " + QString::number(WSAGetLastError())});
        // sMessage = "connect failed: " + std::to_string(WSAGetLastError());
        return 1;
    }
    // printf("Socket connect sucessfully!\n");
    emit signalClient({iProgress, "Socket connect sucessfully!"});
    // sMessage = "Socket connect sucessfully!";
    return 0;
}

void Client::sendData(const char *data, int length)
{
    ret = send(fd, data, length, 0);
    if (ret == SOCKET_ERROR)
    {
        std::cerr << "send failed: " << WSAGetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "send failed: " + QString::number(WSAGetLastError())});
        // sMessage = "send failed: " + std::to_string(WSAGetLastError());
        return;
    }
    // printf("Send data %s!\n", data);
    emit signalClient({iProgress, "Send data: " + QString::fromLocal8Bit(data)});
    // sMessage = ("Send data: " + QString::fromLocal8Bit(data)).toStdString();
}

void Client::sendFile(const char *fileName)
{
    // struct SockInfo* info = (struct SockInfo*) arg;
    std::ifstream ifs(fileName, std::ios::binary);
    if (!ifs)
    {
        std::cerr << "open failed: " << GetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "open failed: " + QString::number(GetLastError())});
        // sMessage = "open failed: " + std::to_string(GetLastError());
        return;
    }
    memset(sendBuffer, 0, sizeof(sendBuffer));
    // ifs.read(info->sendBuffer, sizeof(info->sendBuffer));
    // send(fd, (uint8_t*)info->sendBuffer, sizeof(info->sendBuffer), 0);

    while (ifs.read(sendBuffer, sizeof(sendBuffer)).gcount() > 0)
    {
        ret = send(fd, sendBuffer, static_cast<int>(ifs.gcount()), 0);
        if (ret == SOCKET_ERROR)
        {
            std::cerr << "send failed: " << WSAGetLastError() << std::endl;
            // exit(EXIT_FAILURE);
            emit signalClient({iProgress, "send failed: " + QString::number(WSAGetLastError())});
            // sMessage = "send failed: " + std::to_string(WSAGetLastError());
            return;
        }
    }
    ifs.close();
    // printf("File %s sent!\n", fileName);
    emit signalClient({iProgress, "File " + QString::fromStdString(fileName) + " sent!"});
    // sMessage = "File " + std::string(fileName) + " sent!";
}

std::thread Client::sendFileAsync(const char *fileName)
{
    return std::thread([=] { sendFile(fileName); });
}

void Client::sendFolder(const char *folderName)
{
    std::vector<std::string> sendFileNameVec;
    for (const auto &entry : std::filesystem::directory_iterator(folderName))
    {
        if (entry.is_regular_file() && entry.path().extension() == ".dat")
        {
            sendFileNameVec.push_back(entry.path().string());
        }
    }
    int i = 0;
    for (const auto &fileName : sendFileNameVec)
    {
        sendFileAsync(fileName.c_str()).join();
        // Sleep(5);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        emit signalClient({static_cast<int>(static_cast<double>(i) / sendFileNameVec.size() * 100),
                           "Send file: " + QString::fromStdString(fileName)});
        // iProgress = static_cast<int>(static_cast<double>(i)/sendFileNameVec.size()*100);
        // sMessage = "Send file: " + fileName;
    }
}

void Client::receiveData(char *data, int64_t &length)
{
    // char buf[1024];
    len = recv(fd, data, static_cast<int>(length), 0);
    if (len == SOCKET_ERROR)
    {
        std::cerr << "recv failed: " << WSAGetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "recv failed: " + QString::number(WSAGetLastError())});
        // sMessage = "recv failed: " + std::to_string(WSAGetLastError());
        return;
    }
    else if (len == 0)
    {
        // printf("server disconnected\n");
        emit signalClient({iProgress, "Server disconnected!"});
        // sMessage = "Server disconnected!";
        // exit(EXIT_FAILURE);
        // emit signalClient({iProgress, "Server disconnected!"});
        // sMessage = "Server disconnected!";
        return;
    }
    else
    {
        // printf("From server %lld byte: %s\n", len, data);
        // emit signalClient({iProgress, ""});
        // send(cfd, buf, len, 0);
    }
    // data = buf;
}

void Client::receiveFile(const std::string &fileName, const int64_t &length, const int64_t &time)
{
    // 设置接收超时时间
    // struct timeval recvTimeOut;
    // recvTimeOut.tv_sec = 30;
    // recvTimeOut.tv_usec = 0;
    // std::cout << "Start receive file: " << fileName << std::endl;
    emit signalClient({iProgress, "Receive time: " + QString::number(time) + " minutes"});
    // sMessage = "Receive time: " + std::to_string(time) + " minutes";
    // sMessage = "Receive size: " + std::to_string(length) + " bytes";
    emit signalClient({iProgress, "Receive size: " + QString::number(length) + " bytes"});
    DWORD recvTimeOut = static_cast<DWORD>(30); // 1 minute
    // 设置套接字选项，SO_RCVTIMEO 选项用于设置接收超时。
    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (char *)&recvTimeOut, sizeof(recvTimeOut)) == SOCKET_ERROR)
    {
        std::cerr << "setsockopt failed: " << WSAGetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "setsockopt failed: " + QString::number(WSAGetLastError())});
        // sMessage = "setsockopt failed: " + std::to_string(WSAGetLastError());
        return;
    }
    // struct SockInfo* info = (struct SockInfo*) arg;
    std::ofstream ofs(fileName, std::ios::binary | std::ios::app);
    if (!ofs)
    {
        std::cerr << "Open failed: " << GetLastError() << std::endl;
        // exit(EXIT_FAILURE);
        emit signalClient({iProgress, "Open failed: " + QString::number(GetLastError())});
        // sMessage = "Open failed: " + std::to_string(GetLastError());
        return;
    }
    int64_t remLen = length;
    int64_t recvLen = 0;
    memset(recvBuffer, 0, sizeof(recvBuffer));
    auto startTime = std::chrono::steady_clock::now();     // Record start time
    auto endTime = startTime + std::chrono::minutes(time); // Calculate end time
    iProgress = 0;
    emit signalClient({iProgress, "Start receive file: " + QString::fromStdString(fileName)});
    // sMessage = "Start receive file: " + fileName;

    while (remLen > 0 || std::chrono::steady_clock::now() < endTime)
    {
        // recvTimeOutFlag = 0;
        int64_t n = recv(fd, recvBuffer, sizeof(recvBuffer), 0);
        if (n < 0)
        {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                // printf("Receive time out!");
                emit signalClient({iProgress, "Receive time out!"});
                // sMessage = "Receive time out!";
                // if (endTime > std::chrono::steady_clock::now())
                //{
                //     time = std::chrono::duration_cast<std::chrono::minutes>(endTime -
                //     std::chrono::steady_clock::now()).count();
                // }
                // else
                //{
                //     length = remLen;
                // }
                // recvTimeOutFlag = std::chrono::duration_cast<std::chrono::minutes>(endTime -
                // std::chrono::steady_clock::now()).count();
                break;
            }
            else
            {
                // fprintf(stderr, "Recv: %s (%d)\n", strerror(errno), errno);
                // emit signalClient({iProgress, "Recv: " + QString::fromLocal8Bit(strerror(errno)) + " (" +
                // QString::number(errno) + ")\n"});
                continue;
            }
        }
        else if (n == 0)
        // if (n == 0)
        {
            // printf("server disconnected\n");
            emit signalClient({iProgress, "Server disconnected!"});
            // sMessage = "Server disconnected!";
            // exit(EXIT_FAILURE);
            return;
        }
        else
        {
            ofs.write(recvBuffer, n);
            remLen -= n;
            recvLen += n;
            // emit signalRecvContent(QString::fromLocal8Bit(recvBuffer));
            // emit signalClient({-1, ""});
            // printf("received %l\n", n);
            // std::cout << "\rReceived " << n << std::flush;
        }
        if (remLen > 0)
        {
            // std::cout << "\rSize Receive progress: " << (length-remLen)/(double)(length)*100. << "%: " <<
            // (double)recvLen/(1024*1024) << " MB / " << (double)length/(1024*1024) << " MB " << std::flush;
            iProgress = (length - remLen) / (double)(length) * 100;
            // emit progressChanged(iProgress);
            // emit signalClient({iProgress, "Size Receive progress: " +
            // QString::number((length-remLen)/(double)(length)*100) + "%: " +
            // QString::number((double)recvLen/(1024*1024)) + " MB / " + QString::number((double)length/(1024*1024)) + "
            // MB "});
            sMessage = "Size Receive progress: " + std::to_string((length - remLen) / (double)(length) * 100) +
                       "%: " + std::to_string((double)recvLen / (1024 * 1024)) + " MB / " +
                       std::to_string((double)length / (1024 * 1024)) + " MB ";
        }
        else
        {
            double spentTime = static_cast<double>((std::chrono::steady_clock::now() - startTime).count());
            double totalTime = static_cast<double>((endTime - startTime).count());
            // std::cout << "\rTime Receive progress: " << static_cast<double>((std::chrono::steady_clock::now() -
            // startTime).count()) / (double)(endTime - startTime).count() * 100. << "%: " <<
            // (double)recvLen/(1024*1024) << "MB";// << std::flush; std::cout << "\rTime Receive progress: " <<
            // spentTime / totalTime * 100. << "%: " << spentTime/(1e9) << " s / " << totalTime/(1e9) << " s: " <<
            // (double)recvLen/(1024*1024) << "MB \t" << std::flush;// << std::flush;
            iProgress = spentTime / static_cast<double>(totalTime) * 100;
            // emit progressChanged(iProgress);
            // emit signalClient({iProgress, "Time Receive progress: " + QString::number(spentTime / totalTime * 100) +
            // "%: " + QString::number(spentTime/(1e9)) + " s / " + QString::number(totalTime/(1e9)) + " s: " +
            // QString::number((double)recvLen/(1024*1024)) + "MB "});
            sMessage = "Time Receive progress: " + std::to_string(spentTime / totalTime * 100) +
                       "%: " + std::to_string(spentTime / (1e9)) + " s / " + std::to_string(totalTime / (1e9)) +
                       " s: " + std::to_string((double)recvLen / (1024 * 1024)) + "MB ";
        }
        // std::cout.flush();
    }
    iProgress = 100;
    // emit progressChanged(iProgress);
    emit signalClient({iProgress, "Receive file: " + QString::fromStdString(fileName) + " completed!"});
    // sMessage = "Receive file: " + fileName + " completed!";
    // std::cout << std::endl;
    ofs.close();
    // if (recvTimeOutFlag == 0)
    //{
    //     printf("File %s received!\n", fileName.c_str());
    // }
}

std::thread Client::receiveFileAsync(const std::string &fileName, const int64_t &length, const int64_t &time)
{
    return std::thread([=] { receiveFile(fileName, length, time); });
}

int Client::configDPU(const std::vector<std::string> &sendFileNameVec, const std::string &receiveFileName,
                      int64_t &receiveLength, int64_t &receiveTimeOut)
{
    std::cout << "Current thread ID: " << std::this_thread::get_id() << std::endl;
    std::cout << "SendFileName: " << sendFileNameVec[0] << std::endl;
    sendFile(sendFileNameVec[0].c_str());
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[1] << std::endl;
    sendFile(sendFileNameVec[1].c_str());
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[2] << std::endl;
    sendFile(sendFileNameVec[2].c_str());
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[3] << std::endl;
    sendFile(sendFileNameVec[3].c_str());
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[4] << std::endl;
    sendFile(sendFileNameVec[4].c_str());
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[5] << std::endl;
    sendFile(sendFileNameVec[5].c_str());
    Sleep(500);

    for (int i = 6; i < (sendFileNameVec.size() - 2); i++)
    {
        std::cout << "SendFileName: " << sendFileNameVec[i] << std::endl;
        sendFile(sendFileNameVec[i].c_str());
        Sleep(500);
    }

    std::cout << "ReceiveFileName: " << receiveFileName << std::endl;
    std::thread receive1 = receiveFileAsync(receiveFileName, receiveLength, receiveTimeOut);
    Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[sendFileNameVec.size() - 2] << std::endl;
    sendFile(sendFileNameVec[sendFileNameVec.size() - 2].c_str());
    receive1.join();
    Sleep(500);

    // std::cout << "ReceiveFileName: " << receiveFileName << std::endl;
    // receiveFile(receiveFileName, receiveLength, receiveTimeOut);
    // Sleep(500);

    std::cout << "SendFileName: " << sendFileNameVec[sendFileNameVec.size() - 1] << std::endl;
    Sleep(500);
    sendFile(sendFileNameVec[sendFileNameVec.size() - 1].c_str());

    return 0;
    // if (recvTimeOutFlag != 0)
    //{
    //     return recvTimeOutFlag;
    // }
    // else
    //{
    //     return 0;
    // }
}

// void Client::communicate()
//{
//     int number = 1;
//     // 3. communicate
//     while (1)
//     {
//         // send
//         char buf[1024];
//         sprintf(buf, "hello, server, %d... \n", number++);
//         send(fd, buf, strlen(buf)+1, 0);
//
//         // reveive
//         memset(buf, 0, sizeof(buf));
//         len = recv(fd, buf, sizeof(buf), 0);
//         if (len == -1)
//         {
//             perror("recv");
//             exit(EXIT_FAILURE);
//         }
//         else if (len == 0)
//         {
//             printf("server disconnected\n");
//             break;
//         }
//         else
//         {
//             printf("recv: %s\n", buf);
//             //send(cfd, buf, len, 0);
//         }
//         sleep(1);
//     }
// }

void Client::close()
{
    closesocket(fd);
    WSACleanup();
}
