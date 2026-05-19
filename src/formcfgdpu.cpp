#include "formcfgdpu.h"
#include "../ui/ui_formcfgdpu.h"
#include "TCanvasWidget.h"
#include "TFile.h"
#include "TH2.h"
#include "TRoot.h"
#include "TStyle.h"
#include <cstdint>
#include <qfiledialog.h>
#include <synchapi.h>

FormCfgDPU::FormCfgDPU(QWidget *parent) : QWidget(parent), ui(new Ui::FormCfgDPU)
{
    ui->setupUi(this);
    settings = new QSettings("settings.ini", QSettings::IniFormat);
    sDataFolder = settings->value("DataFolder", sDataFolder.c_str()).toString().toStdString();
    sCMDFolder = "./cmd/";
    time_t t = time(0);
    std::strftime(cTimeStr, sizeof(cTimeStr), "%Y%m%d%H%M%S", localtime(&t));
    sBLSaveTo = std::string(cTimeStr) + "_baseline";
    // sBLSaveTo = settings->value("ConfigDPU/Baseline/SaveTo", sBLSaveTo.c_str()).toString().toStdString();
    sBLFilterFile = settings->value("ConfigDPU/Baseline/FilterFile", sBLFilterFile.c_str()).toString().toStdString();
    u16BLFileSize = settings->value("ConfigDPU/Baseline/FileSize", u16BLFileSize).toUInt();
    u16BLRecvTime = settings->value("ConfigDPU/Baseline/RecvTime", u16BLRecvTime).toUInt();

    // sSGSaveTo = settings->value("ConfigDPU/Signal/SaveTo", sSGSaveTo.c_str()).toString().toStdString();
    sSGSaveToSuffix =
        settings->value("ConfigDPU/Signal/SaveToSuffix", sSGSaveToSuffix.c_str()).toString().toStdString();
    sSGSaveTo = std::string(cTimeStr) + "_signal" + sSGSaveToSuffix;
    sSGThresholdFolder =
        settings->value("ConfigDPU/Signal/ThresholdFolder", sSGThresholdFolder.c_str()).toString().toStdString();
    u16SGCount = settings->value("ConfigDPU/Signal/Count", u16SGCount).toUInt();
    u16SGFileSize = settings->value("ConfigDPU/Signal/FileSize", u16SGFileSize).toUInt();
    u16SGRecvTime = settings->value("ConfigDPU/Signal/RecvTime", u16SGRecvTime).toUInt();

    ui->lineEdit_BLSaveTo->setText(QString::fromStdString(sBLSaveTo));
    ui->lineEdit_FilterFName->setText(QString::fromStdString(sBLFilterFile));
    ui->spinBox_BLFSize->setValue(u16BLFileSize);
    ui->spinBox_BLRTime->setValue(u16BLRecvTime);
    ui->lineEdit_SGSaveTo->setText(QString::fromStdString(sSGSaveTo));
    ui->lineEdit_ThresholdFName->setText(QString::fromStdString(sSGThresholdFolder));
    ui->spinBox_SGC->setValue(u16SGCount);
    ui->spinBox_SGFSize->setValue(u16SGFileSize);
    ui->spinBox_SGRTime->setValue(u16SGRecvTime);
    ui->progressBar->setValue(0);
    ui->progressBar_E->setValue(0);

    // client = new Client();
    // dataAnalysis = new DataAnalysis();
    // QObject::connect(client, &Client::signalClient, this, [&](ClientSignal signal) {
    //     if (signal.sMessage != "")
    //     {
    //         // ui->textBrowser_Log->append(signal.sMessage);
    //     }
    //     if (signal.iProgress != -1)
    //     {
    //         ui->progressBar->setValue(signal.iProgress);
    //     }
    // });
    // int port = 4660;
    // std::string ip = "192.168.10.16";
    // client->SetParameters({port, ip});

    // QObject::connect(dataAnalysis, &DataAnalysis::SignalMapData, this, [&](HitPoint hitPoint) {
    // mHitPoint = hitPoint;
    // if (tCanvasMaps == nullptr)
    // {
    //     tCanvasMaps = new TCanvasWidget(this);
    // }
    // tCanvasMaps->GetCanvas()->cd();
    // h2->Fill(hitPoint.XPos, hitPoint.YPos);
    // ui->textBrowser_Log->append("X: " + QString::number(hitPoint.XPos) + ", Y: " + QString::number(hitPoint.YPos));
    // h2->Draw("COLZ");
    // tCanvasMaps->GetCanvas()->Modified();
    // tCanvasMaps->GetCanvas()->Update();
    // });
}

FormCfgDPU::~FormCfgDPU()
{
    if (client)
        client->close();
    // if (client != nullptr)
    // {
    // delete client;
    // client = nullptr;
    // }
    if (tBL != nullptr)
    {
        if (tBL->joinable())
            tBL->join();
        delete tBL;
        tBL = nullptr;
    }
    if (tSG != nullptr)
    {
        if (tSG->joinable())
            tSG->join();
        delete tSG;
        tSG = nullptr;
    }
    delete ui;
}

void FormCfgDPU::on_lineEdit_BLSaveTo_textChanged(const QString &arg1)
{
    sBLSaveFileName = sDataFolder + arg1.toStdString() + ".dat";
}

void FormCfgDPU::on_lineEdit_FilterFName_textChanged(const QString &arg1)
{
    sBLFilterFile = arg1.toStdString();
    settings->setValue("ConfigDPU/Baseline/FilterFile", QString::fromStdString(sBLFilterFile));
}

void FormCfgDPU::on_pushButton_OpenFilter_clicked()
{
    std::string sOpenedFileName =
        QFileDialog::getOpenFileName(this, "Open File", sDataFolder.c_str(), "Data Files(*.dat)").toStdString();
    if (sOpenedFileName != "")
    {
        ui->lineEdit_FilterFName->setText(QString::fromStdString(sOpenedFileName));
    }
}

void FormCfgDPU::on_spinBox_BLFSize_valueChanged(const int &arg1)
{
    u16BLFileSize = arg1;
    if (u16BLFileSize != 0)
    {
        ui->spinBox_BLRTime->setValue(0);
    }
    settings->setValue("ConfigDPU/Baseline/FileSize", u16BLFileSize);
}

void FormCfgDPU::on_spinBox_BLRTime_valueChanged(const int &arg1)
{
    u16BLRecvTime = arg1;
    if (u16BLRecvTime != 0)
    {
        ui->spinBox_BLFSize->setValue(0);
    }
    settings->setValue("ConfigDPU/Baseline/RecvTime", u16BLRecvTime);
}

void FormCfgDPU::on_pushButton_BLStart_clicked()
{
    if (tBL != nullptr)
    {
        if (tBL->joinable())
            tBL->join();
        delete tBL;
        tBL = nullptr;
    }
    tBL = new std::thread([&]() {
        if (client != nullptr)
        {
            delete client;
            client = nullptr;
        }
        client = new Client();
        QObject::connect(client, &Client::signalClient, this, [&](ClientSignal signal) {
            QMetaObject::invokeMethod(
                this,
                [=]() {
                    if (signal.sMessage != "")
                    {
                        ui->textBrowser_Log->append(signal.sMessage);
                    }
                    if (signal.iProgress != -1)
                    {
                        ui->progressBar->setValue(signal.iProgress);
                    }
                },
                Qt::QueuedConnection);
        });
        int port = 4660;
        std::string ip = "192.168.10.16";
        client->SetParameters({port, ip});
        client->createSocket();
        int iConnected = client->connectServer();
        if (iConnected == 1)
        {
            return;
        }
        client->sendFileAsync((sCMDFolder + "1_reset.dat").c_str()).join();
        Sleep(10000);
        client->createSocket();
        client->connectServer();
        client->sendFileAsync((sCMDFolder + "2_self_trig.dat").c_str()).join();
        Sleep(500);
        client->sendFile((sCMDFolder + "3_DDR_rst.dat").c_str());
        Sleep(5000);
        if (sBLFilterFile != "")
        {
            client->sendFileAsync(sBLFilterFile.c_str()).join();
            ui->textBrowser_Log->append("Filter file sent.");
        }
        uint64_t u64BLFileSizeInBytes = u16BLFileSize * 1024 * 1024;
        std::thread tRecvFile = client->receiveFileAsync(sBLSaveFileName.c_str(), u64BLFileSizeInBytes, u16BLRecvTime);
        client->sendFileAsync((sCMDFolder + "4_trig_en.dat").c_str()).join();
        tRecvFile.join();
        client->sendFileAsync((sCMDFolder + "5_trig_dis.dat").c_str()).join();
    });
    // tBL->detach();
}

void FormCfgDPU::on_lineEdit_SGSaveTo_textChanged(const QString &arg1)
{
    size_t firstUnderline = arg1.indexOf('_');
    size_t secondUnderline = arg1.indexOf('_', firstUnderline + 1);
    sSGSaveToSuffix = arg1.mid(secondUnderline).toStdString();
    settings->setValue("ConfigDPU/Signal/SaveToSuffix", QString::fromStdString(sSGSaveToSuffix));
    sSGSaveFileName = sDataFolder + arg1.toStdString() + ".dat";
}

void FormCfgDPU::on_lineEdit_ThresholdFName_textChanged(const QString &arg1)
{
    sSGThresholdFolder = arg1.toStdString();
    settings->setValue("ConfigDPU/Signal/ThresholdFolder", QString::fromStdString(sSGThresholdFolder));
}

void FormCfgDPU::on_pushButton_OpenThreshold_clicked()
{
    std::string sOpenedFolderName =
        QFileDialog::getExistingDirectory(this, "Open Folder", sDataFolder.c_str(), QFileDialog::ShowDirsOnly)
            .toStdString();
    if (sOpenedFolderName != "")
    {
        ui->lineEdit_ThresholdFName->setText(QString::fromStdString(sOpenedFolderName));
    }
}

void FormCfgDPU::on_spinBox_SGFSize_valueChanged(const int &arg1)
{
    u16SGFileSize = arg1;
    if (u16SGFileSize != 0)
    {
        ui->spinBox_SGRTime->setValue(0);
    }
    settings->setValue("ConfigDPU/Signal/FileSize", u16SGFileSize);
}

void FormCfgDPU::on_spinBox_SGC_valueChanged(const int &arg1)
{
    if (arg1 > 0)
    {
        u16SGCount = arg1;
        settings->setValue("ConfigDPU/Signal/Count", u16SGCount);
    }
}

void FormCfgDPU::on_spinBox_SGRTime_valueChanged(const int &arg1)
{
    u16SGRecvTime = arg1;
    if (u16SGRecvTime != 0)
    {
        ui->spinBox_SGFSize->setValue(0);
    }
    settings->setValue("ConfigDPU/Signal/RecvTime", u16SGRecvTime);
}

void FormCfgDPU::on_pushButton_SGStart_clicked()
{
    if (tSG != nullptr)
    {
        if (tSG->joinable())
            tSG->join();
        delete tSG;
        tSG = nullptr;
    }
    if (tCanvasMaps != nullptr)
    {
        delete tCanvasMaps;
        tCanvasMaps = nullptr;
    }
    tCanvasMaps = new TCanvasWidget(this);
    if (ui->groupBox)
    {
        // 清空 groupBox 内部内容
        QLayoutItem *item;
        while ((item = ui->groupBox->layout()->takeAt(0)) != nullptr)
        {
            if (item->widget())
            {
                item->widget()->deleteLater();
            }
            delete item;
        }
        ui->groupBox->setMinimumSize(400, 400);
        // ui->groupBox->setMaximumSize(400, 400);
        ui->groupBox->setTitle("Map");

        // 创建替代控件

        // 插入到原位置
        ui->groupBox->layout()->addWidget(tCanvasMaps);
        tCanvasMaps->GetCanvas()->Divide(2, 1);
        tCanvasMaps->GetCanvas()->cd();
        // tCanvasMaps->GetCanvas()->Clear();
        tCanvasMaps->GetCanvas()->SetBorderMode(0);
        // tCanvasMaps->GetCanvas()->SetRightMargin(0.15);
        tCanvasMaps->GetCanvas()->SetFillColor(0);
        tCanvasMaps->GetCanvas()->SetGrid();

        TH2I *oldH2 = (TH2I *)gROOT->FindObject("h2_hitmap");
        if (oldH2 != nullptr)
        {
            delete oldH2;
        }
        h2 = new TH2I("h2_hitmap", "; X Channel; Y Channel", 60, 0, 60, 60, 0, 60);
        h2->SetStats(0);
        h2->GetXaxis()->CenterTitle();
        h2->GetYaxis()->CenterTitle();

        TH1I *oldH1 = (TH1I *)gROOT->FindObject("h1_spectrum");
        if (oldH1 != nullptr)
        {
            delete oldH1;
        }
        h1 = new TH1I("h1_spectrum", "; Energy (ADC code); Count", 1024, 0, 128 * 4096);
        h1->SetStats(0);
        h1->GetXaxis()->CenterTitle();
        h1->GetYaxis()->CenterTitle();

        TStyle *myStyle = new TStyle("MyStyle", "Custom Style");
        myStyle->SetPalette(kRainBow);
        myStyle->SetTitleAlign(23); // 2 = center horizontally, 3 = align vertically to top
        myStyle->SetTitleX(0.5);    // X position of the title (0.5 = center)
        myStyle->SetTitleY(0.97);   // Y position of the title
        gROOT->SetStyle("MyStyle");
        gROOT->SetBatch(kTRUE);
        tCanvasMaps->GetCanvas()->SetRealAspectRatio();
        tCanvasMaps->GetCanvas()->cd(1);
        h2->Draw("COLZ");
        tCanvasMaps->GetCanvas()->Update();
        tCanvasMaps->GetCanvas()->Modified();
        tCanvasMaps->GetCanvas()->cd(2);
        h1->Draw();
        tCanvasMaps->GetCanvas()->Update();
        tCanvasMaps->GetCanvas()->Modified();
    }
    tSG = new std::thread([&]() {
        iAntiCount = 0;
        for (int i = 0; i < u16SGCount; i++)
        {
            ui->lcdNumber->display(i);
            std::string sSGSaveFileSubName =
                sSGSaveFileName.substr(0, sSGSaveFileName.rfind(".dat")) + "_" + std::to_string(i) + ".dat";
            if (client != nullptr)
            {
                QObject::disconnect(client, nullptr, this, nullptr);
                // client->close();
                delete client;
                client = nullptr;
            }
            client = new Client();
            if (mapExtract != nullptr)
            {
                QObject::disconnect(mapExtract, nullptr, this, nullptr);
                delete mapExtract;
                mapExtract = nullptr;
            }
            mapExtract = new MapExtract();

            QObject::connect(client, &Client::signalClient, this, [&](ClientSignal signal) {
                QMetaObject::invokeMethod(
                    this,
                    [=]() {
                        if (signal.sMessage != "")
                        {
                            ui->textBrowser_Log->append(signal.sMessage);
                        }
                        if (signal.iProgress != -1)
                        {
                            ui->progressBar->setValue(signal.iProgress);
                        }
                    },
                    Qt::QueuedConnection);
            });
            QObject::connect(mapExtract, &MapExtract::SignalMapData, this, [&](HitPoint hitPoint) {
                QMetaObject::invokeMethod(
                    this,
                    [=]() {
                        if (hitPoint.Fill == 0)
                        {
                            ui->progressBar_E->setValue(hitPoint.Progress);
                            return;
                        }
                        if (hitPoint.XTime != 0 && hitPoint.YTime != 0)
                        {
                            if (hitPoint.Anticoincidence)
                            {
                                iAntiCount += 1;
                            }
                            h2->Fill(hitPoint.XPos, hitPoint.YPos);
                            h2->SetTitle((std::to_string(static_cast<int>(h2->GetEntries())) + " Events (" +
                                          std::to_string(iAntiCount) + " Anticoincidence)")
                                             .c_str());
                        }
                        // ui->textBrowser_Log->append(QString::fromStdString(hitPoint.sMessage));
                        h1->Fill(hitPoint.Energy);
                        h1->SetTitle((std::to_string(static_cast<int>(h1->GetEntries())) + " Events Spectrum").c_str());
                        if (hitPoint.Energy > iMax)
                        {
                            iMax = hitPoint.Energy;
                        }
                        h1->GetXaxis()->SetRangeUser(0, iMax);
                        tCanvasMaps->GetCanvas()->cd(1);
                        h2->Draw("COLZ");
                        tCanvasMaps->GetCanvas()->Modified();
                        tCanvasMaps->GetCanvas()->Update();
                        tCanvasMaps->GetCanvas()->cd(2);
                        h1->Draw();
                        tCanvasMaps->GetCanvas()->Modified();
                        tCanvasMaps->GetCanvas()->Update();
                    },
                    Qt::QueuedConnection);
            });
            int port = 4660;
            std::string ip = "192.168.10.16";
            client->SetParameters({port, ip});
            client->createSocket();
            int iConnected = client->connectServer();
            if (iConnected == 1)
            {
                return;
            }
            // client->sendFileAsync((sCMDFolder + "1_reset.dat").c_str()).join();
            client->sendFileAsync((sCMDFolder + "1_reset.dat").c_str()).join();
            Sleep(20000);
            client->createSocket();
            client->connectServer();
            client->sendFileAsync((sCMDFolder + "2_hit_trig.dat").c_str()).join();
            Sleep(500);
            client->sendFile((sCMDFolder + "3_DDR_rst.dat").c_str());
            Sleep(5000);
            if (sSGThresholdFolder != "")
                client->sendFolder(sSGThresholdFolder.c_str());
            uint64_t u64SGFileSizeInBytes = u16SGFileSize * 1024 * 1024;
            std::thread tRecvFile =
                client->receiveFileAsync(sSGSaveFileSubName.c_str(), u64SGFileSizeInBytes, u16SGRecvTime);
            // mapExtract->Setup(sSGSaveFileSubName.c_str());
            std::thread tRead(&MapExtract::Setup, mapExtract, sSGSaveFileSubName);
            client->sendFileAsync((sCMDFolder + "4_trig_en.dat").c_str()).join();
            tRecvFile.join();
            mapExtract->Stop();
            tRead.join();
            client->sendFileAsync((sCMDFolder + "5_trig_dis.dat").c_str()).join();
            if (tCanvasMaps && tCanvasMaps->GetCanvas() && sSGSaveFileSubName.rfind(".dat") != std::string::npos)
            {
                std::string sSGSaveFileNamePNG =
                    sSGSaveFileSubName.substr(0, sSGSaveFileSubName.rfind(".dat")) + "_MapSpec.png";
                tCanvasMaps->GetCanvas()->SaveAs(sSGSaveFileNamePNG.c_str());
                // ui->textBrowser_Log->append(QString::fromStdString(sSGSaveFileNamePNG + " saved."));
                // std::string sSGSaveFileNamePDF =
                //     sSGSaveFileSubName.substr(0, sSGSaveFileSubName.rfind(".dat")) + "_MapSpec.pdf";
                // tCanvasMaps->GetCanvas()->Print(sSGSaveFileNamePDF.c_str());
                // ui->textBrowser_Log->append(QString::fromStdString(sSGSaveFileNamePDF + " saved."));
                std::string sSGSaveFileNameROOT =
                    sSGSaveFileSubName.substr(0, sSGSaveFileSubName.rfind(".dat")) + "_MapSpec.root";
                // tCanvasMaps->GetCanvas()->SaveAs(sSGSaveFileNameROOT.c_str());
                TFile *fout = new TFile(sSGSaveFileNameROOT.c_str(), "RECREATE");
                tCanvasMaps->GetCanvas()->Write();
                h1->Write();
                h2->Write();
                fout->Close();
                // ui->textBrowser_Log->append(QString::fromStdString(sSGSaveFileNameROOT + " saved."));
            }
        }
    });
    // tSG->detach();
}
