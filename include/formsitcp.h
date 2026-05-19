#ifndef FORMSITCP_H
#define FORMSITCP_H

#include <QWidget>
#include <qsettings.h>

#include "Client.h"

namespace Ui {
class FormSiTCP;
}

class FormSiTCP : public QWidget
{
    Q_OBJECT

public:
    explicit FormSiTCP(QWidget *parent = nullptr);
    ~FormSiTCP();

private:
    Ui::FormSiTCP *ui;
    Client* client = nullptr;
    std::string sDataFolder = "./";
    QSettings* settings = nullptr;

    int port = 4660;
    std::string ip = "192.168.10.16";
    std::string recvFileName = "";
    std::string sendFileName = "";
    std::string sendFolderName = "";
    int64_t recvLength = 0;
    int64_t recvTime = 0;
    std::string sendContent = "Hello, SiTCP!";
    std::string recvContent = "";

    std::string hexToString(const std::string& hex);
    std::string stringToHex(const std::string& str);

private slots:
    void on_pushButton_Connect_clicked();
    void on_lineEdit_IP_editingFinished();
    void on_lineEdit_Port_editingFinished();

    void on_pushButton_OpenRecvFile_clicked();
    void on_lineEdit_RecvFName_textChanged(const QString &arg1);
    void on_spinBox_RecvLength_editingFinished();
    void on_spinBox_RecvTime_editingFinished();
    void on_pushButton_Recv_clicked();
    void on_pushButton_ClearRContent_clicked();

    void on_textEdit_SendContent_textChanged();
    void on_pushButton_SendData_clicked();
    void on_pushButton_SaveData_clicked();
    void on_pushButton_OpenSendFile_clicked();
    void on_lineEdit_SendFName_textChanged();
    void on_pushButton_SendFile_clicked();
    void on_pushButton_OpenSendFolder_clicked();
    void on_lineEdit_SendFdName_textChanged();
    void on_pushButton_SendFolder_clicked();

};

#endif // FORMSITCP_H
