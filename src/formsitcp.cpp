#include "formsitcp.h"
#include "../ui/ui_formsitcp.h"
#include "Client.h"

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <qfiledialog.h>
#include <qobject.h>
#include <sstream>

FormSiTCP::FormSiTCP(QWidget *parent) : QWidget(parent), ui(new Ui::FormSiTCP)
{
    ui->setupUi(this);
    settings = new QSettings("settings.ini", QSettings::IniFormat);
    sDataFolder = settings->value("DataFolder", sDataFolder.c_str()).toString().toStdString();
    port = settings->value("SiTCP/port", port).toInt();
    ip = settings->value("SiTCP/ip", ip.c_str()).toString().toStdString();
    recvLength = settings->value("SiTCP/recvLength", recvLength).toInt();
    recvTime = settings->value("SiTCP/recvTime", recvTime).toInt();
    recvFileName = settings->value("SiTCP/recvFileName", recvFileName.c_str()).toString().toStdString();
    sendFileName = settings->value("SiTCP/sendFileName", sendFileName.c_str()).toString().toStdString();
    sendFolderName = settings->value("SiTCP/sendFolderName", sendFolderName.c_str()).toString().toStdString();
    sendContent = stringToHex(settings->value("SiTCP/sendContent", sendContent.c_str()).toString().toStdString());
    settings->sync();
    ui->lineEdit_IP->setText(ip.c_str());
    ui->lineEdit_Port->setText(QString::number(port));
    ui->lineEdit_RecvFName->setText(recvFileName.c_str());
    ui->spinBox_RecvLength->setValue(recvLength);
    ui->spinBox_RecvTime->setValue(recvTime);
    ui->lineEdit_SendFName->setText(sendFileName.c_str());
    ui->lineEdit_SendFdName->setText(sendFolderName.c_str());
    ui->textEdit_SendContent->setText(sendContent.c_str());
    ui->progressBar->setValue(0);
}

FormSiTCP::~FormSiTCP()
{
    if (client != nullptr)
    {
        delete client;
        client = nullptr;
    }
    delete ui;
}

void FormSiTCP::on_pushButton_Connect_clicked()
{
    if (client != nullptr)
    {
        delete client;
        client = nullptr;
    }
    client = new Client();
    QObject::connect(client, &Client::signalClient, this, [&](ClientSignal signal) {
        if (signal.iProgress == -1)
        {
            ui->textBrowser_RecvContent->append(signal.sMessage);
        }
        else
        {
            ui->textBrowser_Log->append(signal.sMessage);
            ui->progressBar->setValue(signal.iProgress);
        }
    });

    client->SetParameters({port, ip});
    client->createSocket();
    int iConnected = client->connectServer();
    if (iConnected == 1)
    {
        return;
    }
}

void FormSiTCP::on_lineEdit_IP_editingFinished()
{
    ip = ui->lineEdit_IP->text().toStdString();
    settings->setValue("SiTCP/ip", ip.c_str());
    settings->sync();
    ui->textBrowser_Log->append(QString("IP: %1").arg(ip.c_str()));
}

void FormSiTCP::on_lineEdit_Port_editingFinished()
{
    port = ui->lineEdit_Port->text().toInt();
    settings->setValue("SiTCP/port", port);
    settings->sync();
    ui->textBrowser_Log->append(QString("Port: %1").arg(port));
}

void FormSiTCP::on_pushButton_OpenRecvFile_clicked()
{
    std::string recvFName =
        QFileDialog::getSaveFileName(this, "Save File", sDataFolder.c_str(), "Data Files(*.dat)").toStdString();
    ui->lineEdit_RecvFName->setText(recvFName.c_str());
}

void FormSiTCP::on_lineEdit_RecvFName_textChanged(const QString &arg1)
{
    recvFileName = arg1.toStdString();
    settings->setValue("SiTCP/recvFileName", recvFileName.c_str());
    settings->sync();
    ui->textBrowser_Log->append(QString("Receive file name: %1").arg(recvFileName.c_str()));
}

void FormSiTCP::on_spinBox_RecvLength_editingFinished()
{
    recvLength = ui->spinBox_RecvLength->value();
    if (recvLength != 0)
    {
        recvTime = 0;
        ui->spinBox_RecvTime->setValue(recvTime);
    }
    settings->setValue("SiTCP/recvLength", recvLength);
    settings->setValue("SiTCP/recvTime", recvTime);
    settings->sync();
    ui->textBrowser_Log->append(QString("Receive length: %1").arg(recvLength));
}

void FormSiTCP::on_spinBox_RecvTime_editingFinished()
{
    recvTime = ui->spinBox_RecvTime->value();
    if (recvTime != 0)
    {
        recvLength = 0;
        ui->spinBox_RecvLength->setValue(recvLength);
    }
    settings->setValue("SiTCP/recvTime", recvTime);
    settings->setValue("SiTCP/recvLength", recvLength);
    settings->sync();
    ui->textBrowser_Log->append(QString("Receive time: %1").arg(recvTime));
}

void FormSiTCP::on_pushButton_Recv_clicked()
{
    if (client != nullptr)
    {
        // QObject::connect(client, &Client::signalRecvContent, this, [&](const QString& content)
        //{
        //     std::string hexContent = stringToHex(content.toStdString());
        //     ui->textBrowser_RecvContent->append(hexContent.c_str());
        // });
        // client->receiveFile(recvFileName, recvLength, recvTime);
        int64_t recvLengthinByte = recvLength * 1024 * 1024;
        int64_t recvTimeinMinute = recvTime;
        client->receiveFileAsync(recvFileName, recvLengthinByte, recvTimeinMinute).detach();
        // QObject::disconnect(client, &Client::signalRecvContent, this, nullptr);
    }
    else
    {
        ui->textBrowser_Log->append("Client is not connected!");
    }
}

void FormSiTCP::on_pushButton_ClearRContent_clicked()
{
    ui->textBrowser_RecvContent->clear();
    recvContent = "";
}

void FormSiTCP::on_textEdit_SendContent_textChanged()
{
    std::string sSendContent = ui->textEdit_SendContent->toPlainText().toStdString();
    // ui->textBrowser_Log->append(QString("Send content: %1").arg(sSendContent.c_str()));
    // std::cout << "sSendContent: " << sSendContent << std::endl;
    sendContent = hexToString(sSendContent);
    // std::cout << "sendContent: " << sendContent << std::endl;
    settings->setValue("SiTCP/sendContent", sendContent.c_str());
    settings->sync();
    ui->textBrowser_Log->append(QString::fromStdString("Send content: " + sendContent));
    // ui->textBrowser_Log->append(QString("Send content: %1").arg(sendContent.c_str()));
}

void FormSiTCP::on_pushButton_OpenSendFile_clicked()
{
    std::string sendFName =
        QFileDialog::getOpenFileName(this, "Open File", sDataFolder.c_str(), "Data Files(*.dat)").toStdString();
    if (sendFName.empty())
    {
        return;
    }
    ui->lineEdit_SendFName->setText(sendFName.c_str());
}

void FormSiTCP::on_lineEdit_SendFName_textChanged()
{
    sendFileName = ui->lineEdit_SendFName->text().toStdString();
    settings->setValue("SiTCP/sendFileName", sendFileName.c_str());
    settings->sync();
    ui->textBrowser_Log->append(QString("Send file name: %1").arg(sendFileName.c_str()));
}

void FormSiTCP::on_pushButton_SendData_clicked()
{
    if (client != nullptr)
    {
        client->sendData(sendContent.c_str(), sendContent.length());
    }
    else
    {
        ui->textBrowser_Log->append("Client is not connected!");
    }
}

void FormSiTCP::on_pushButton_SaveData_clicked()
{
    std::string sSaveFName =
        QFileDialog::getSaveFileName(this, "Save File", sDataFolder.c_str(), "Data Files(*.dat)").toStdString();
    // std::string sSendContent = ui->textEdit_SendContent->toPlainText().toStdString();
    QFile file(sSaveFName.c_str());
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(sendContent.c_str(), sendContent.length());
        file.close();
    }
}

void FormSiTCP::on_pushButton_SendFile_clicked()
{
    if (client != nullptr)
    {
        client->sendFile(sendFileName.c_str());
    }
    else
    {
        ui->textBrowser_Log->append("Client is not connected!");
    }
}

void FormSiTCP::on_pushButton_OpenSendFolder_clicked()
{
    QString qsSendFdName = QFileDialog::getExistingDirectory(
        this, "Select Send Folder", QString::fromStdString(sendFolderName), QFileDialog::ShowDirsOnly);
    if (qsSendFdName.isEmpty())
    {
        return;
    }
    ui->lineEdit_SendFdName->setText(qsSendFdName);
}

void FormSiTCP::on_lineEdit_SendFdName_textChanged()
{
    sendFolderName = ui->lineEdit_SendFdName->text().toStdString();
    settings->setValue("SiTCP/sendFolderName", sendFolderName.c_str());
    settings->sync();
    ui->textBrowser_Log->append(QString("Send folder name: %1").arg(sendFolderName.c_str()));
}

void FormSiTCP::on_pushButton_SendFolder_clicked()
{
    if (client != nullptr)
    {
        client->sendFolder(sendFolderName.c_str());
    }
    else
    {
        ui->textBrowser_Log->append("Client is not connected!");
    }
}

std::string FormSiTCP::hexToString(const std::string &hex)
{
    std::string result;
    size_t len = hex.length();

    // 处理十六进制字符串中的每两个字符
    for (size_t i = 0; i < len; i += 2)
    {
        std::string byte = hex.substr(i, 2);                             // 取两个字符
        char chr = static_cast<char>(strtol(byte.c_str(), nullptr, 16)); // 转换为字符
        result.push_back(chr);
    }

    return result;
}

std::string FormSiTCP::stringToHex(const std::string &str)
{
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (char c : str)
    {
        ss << std::setw(2) << static_cast<int>(static_cast<unsigned char>(c));
    }
    return ss.str();
}
