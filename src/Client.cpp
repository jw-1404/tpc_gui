#include "Client.h"
#include <boost/asio.hpp>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <thread>

using boost::asio::ip::tcp;
namespace { constexpr int kIoTimeoutMs = 30000; }

class Client::Impl {
public:
    boost::asio::io_context io;
    tcp::socket socket{io};
    tcp::endpoint endpoint;
    bool configured = false;
};

Client::Client() : impl(new Impl) {}
Client::~Client() { close(); delete impl; }

void Client::SetParameters(const ParamClient &param){
    boost::system::error_code ec;
    auto addr = boost::asio::ip::make_address(param.psIP, ec);
    if(ec){ emit signalClient({0, "invalid server IP: " + QString::fromStdString(param.psIP)}); return; }
    impl->endpoint = tcp::endpoint(addr, static_cast<unsigned short>(param.piPort));
    impl->configured = true;
}

void Client::createSocket(){
    boost::system::error_code ec;
    if(impl->socket.is_open()) impl->socket.close(ec);
    impl->socket = tcp::socket(impl->io);
    emit signalClient({0, "Create socket successfully"});
}

int Client::connectServer(){
    if(!impl->configured) return 1;
    boost::system::error_code ec;
    impl->socket.connect(impl->endpoint, ec);
    if(ec){ emit signalClient({0, "connect failed: " + QString::fromStdString(ec.message())}); return 1; }
    emit signalClient({0, "Socket connect sucessfully!"});
    return 0;
}

void Client::sendData(const char *data, int length){
    boost::system::error_code ec; boost::asio::write(impl->socket, boost::asio::buffer(data,length), ec);
    if(ec) emit signalClient({0, "send failed: " + QString::fromStdString(ec.message())});
}

void Client::sendFile(const char *fileName){
    std::ifstream ifs(fileName, std::ios::binary); if(!ifs){ emit signalClient({0, "open failed: " + QString(fileName)}); return; }
    char buf[NOCHAR];
    while(ifs.read(buf,sizeof(buf)).gcount()>0){ sendData(buf, static_cast<int>(ifs.gcount())); }
    emit signalClient({0, "File sent: " + QString(fileName)});
}

void Client::sendFolder(const char *folderName){
    std::vector<std::string> files;
    for(auto &e: std::filesystem::directory_iterator(folderName)){ if(e.is_regular_file() && e.path().extension()==".dat") files.push_back(e.path().string()); }
    for(size_t i=0;i<files.size();++i){ sendFile(files[i].c_str()); std::this_thread::sleep_for(std::chrono::milliseconds(5)); emit signalClient({int((i+1)*100/files.size()), "Send file: "+QString::fromStdString(files[i])}); }
}

std::thread Client::sendFileAsync(const char *fileName){ return std::thread([this,fileName]{sendFile(fileName);}); }

void Client::receiveData(char *data, int64_t &length){
    boost::system::error_code ec; auto n=impl->socket.read_some(boost::asio::buffer(data, static_cast<size_t>(length)), ec);
    if(ec){ length=0; emit signalClient({0, "recv failed: "+QString::fromStdString(ec.message())}); return; }
    length = static_cast<int64_t>(n);
}

void Client::receiveFile(const std::string &fileName, const int64_t &length, const int64_t &time){
    std::ofstream ofs(fileName, std::ios::binary|std::ios::app); if(!ofs){ emit signalClient({0,"Open failed: "+QString::fromStdString(fileName)}); return; }
    int64_t rem=length, recv=0; char buf[NOCHAR]; auto start=std::chrono::steady_clock::now(); auto end=start+std::chrono::minutes(time);
    while(rem>0 || std::chrono::steady_clock::now()<end){
        int64_t chunk=NOCHAR; receiveData(buf, chunk); if(chunk<=0) break; ofs.write(buf,chunk); rem-=chunk; recv+=chunk;
        if(length>0){ int p=int((length-rem)*100.0/length); emit signalClient({p, "Receive progress: "+QString::number(p)+"%"}); }
    }
    emit signalClient({100, "Receive file completed: "+QString::fromStdString(fileName)});
}

std::thread Client::receiveFileAsync(const std::string &fileName, const int64_t &length, const int64_t &time){ return std::thread([this,fileName,length,time]{receiveFile(fileName,length,time);}); }

int Client::configDPU(const std::vector<std::string> &sendFileNameVec, const std::string &receiveFileName,int64_t &receiveLength, int64_t &receiveTimeOut){
    for(size_t i=0;i<sendFileNameVec.size();++i){ sendFile(sendFileNameVec[i].c_str()); std::this_thread::sleep_for(std::chrono::milliseconds(500)); }
    receiveFile(receiveFileName, receiveLength, receiveTimeOut); return 0;
}

void Client::close(){ boost::system::error_code ec; if(impl && impl->socket.is_open()){ impl->socket.shutdown(tcp::socket::shutdown_both,ec); impl->socket.close(ec);} }
