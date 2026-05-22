#include "formcfgdpu.h"
#include "../ui/ui_formcfgdpu.h"
#include "TCanvasWidget.h"
#include "TFile.h"
#include "TH2.h"
#include "TRoot.h"
#include "TStyle.h"
#include "TDirectory.h"
#include <QMetaObject>
#include <QMetaType>
#include <chrono>
#include <cstdint>
#include <qfiledialog.h>
#include <thread>

FormCfgDPU::FormCfgDPU(QWidget *parent) : QWidget(parent), ui(new Ui::FormCfgDPU)
{
    qRegisterMetaType<HitPoint>("HitPoint");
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
    if (dpuWorker != nullptr)
    {
        dpuWorker->requestStop();
    }
    if (dpuThread != nullptr)
    {
        dpuThread->quit();
        dpuThread->wait();
    }
    delete ui;
}

bool FormCfgDPU::startWorker()
{
    if (dpuThread != nullptr)
    {
        appendLog(QStringLiteral("DPU task is already running."));
        return false;
    }

    dpuThread = new QThread(this);
    dpuWorker = new DpuAcquisitionWorker();
    dpuWorker->moveToThread(dpuThread);

    QObject::connect(dpuWorker, &DpuAcquisitionWorker::logMessage, this, &FormCfgDPU::appendLog);
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::networkProgress, ui->progressBar, &QProgressBar::setValue);
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::extractProgress, ui->progressBar_E, &QProgressBar::setValue);
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::hitReady, this, &FormCfgDPU::updateHit);
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::signalIteration, this,
                     [this](int index) { ui->lcdNumber->display(index); });
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::saveCanvasRequested, this, &FormCfgDPU::saveCanvas);
    QObject::connect(dpuWorker, &DpuAcquisitionWorker::finished, dpuThread, &QThread::quit);
    QObject::connect(dpuThread, &QThread::finished, dpuWorker, &QObject::deleteLater);
    QObject::connect(dpuThread, &QThread::finished, this, &FormCfgDPU::finishWorker);
    QObject::connect(dpuThread, &QThread::finished, dpuThread, &QObject::deleteLater);

    dpuThread->start();
    return true;
}

void FormCfgDPU::finishWorker()
{
    dpuWorker = nullptr;
    dpuThread = nullptr;
}

void FormCfgDPU::appendLog(const QString &message)
{
    if (!message.isEmpty())
    {
        ui->textBrowser_Log->append(message);
    }
}

void FormCfgDPU::resetSignalCanvas()
{
    static int histogramInstance = 0;

    iAntiCount = 0;
    iMax = 0;
    h1 = nullptr;
    h2 = nullptr;
    if (!ui->groupBox)
        return;

    QLayoutItem *item;
    while ((item = ui->groupBox->layout()->takeAt(0)) != nullptr)
    {
        if (item->widget())
        {
            if (item->widget() == tCanvasMaps)
            {
                tCanvasMaps = nullptr;
            }
            item->widget()->deleteLater();
        }
        delete item;
    }

    tCanvasMaps = new TCanvasWidget(this);
    ui->groupBox->setMinimumSize(400, 400);
    ui->groupBox->setTitle("Map");
    ui->groupBox->layout()->addWidget(tCanvasMaps);
    tCanvasMaps->GetCanvas()->Divide(2, 1);
    tCanvasMaps->GetCanvas()->cd();
    tCanvasMaps->GetCanvas()->SetBorderMode(0);
    tCanvasMaps->GetCanvas()->SetFillColor(0);
    tCanvasMaps->GetCanvas()->SetGrid();

    const std::string h2Name = "h2_hitmap_" + std::to_string(histogramInstance);
    const std::string h1Name = "h1_spectrum_" + std::to_string(histogramInstance);
    histogramInstance++;

    h2 = new TH2I(h2Name.c_str(), "; X Channel; Y Channel", 60, 0, 60, 60, 0, 60);
    h2->SetDirectory(nullptr);
    h2->SetStats(0);
    h2->GetXaxis()->CenterTitle();
    h2->GetYaxis()->CenterTitle();

    h1 = new TH1I(h1Name.c_str(), "; Energy (ADC code); Count", 1024, 0, 128 * 4096);
    h1->SetDirectory(nullptr);
    h1->SetStats(0);
    h1->GetXaxis()->CenterTitle();
    h1->GetYaxis()->CenterTitle();

    gStyle->SetPalette(kRainBow);
    gStyle->SetTitleAlign(23);
    gStyle->SetTitleX(0.5);
    gStyle->SetTitleY(0.97);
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

void FormCfgDPU::updateHit(const HitPoint &hitPoint)
{
    if (h1 == nullptr || h2 == nullptr || tCanvasMaps == nullptr)
        return;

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
}

void FormCfgDPU::saveCanvas(const QString &datFileName)
{
    if (tCanvasMaps == nullptr || tCanvasMaps->GetCanvas() == nullptr || !datFileName.endsWith(".dat"))
        return;

    std::string baseName = datFileName.toStdString();
    baseName = baseName.substr(0, baseName.rfind(".dat"));
    tCanvasMaps->GetCanvas()->SaveAs((baseName + "_MapSpec.png").c_str());

    TFile fout((baseName + "_MapSpec.root").c_str(), "RECREATE");
    tCanvasMaps->GetCanvas()->Write();
    if (h1 != nullptr)
        h1->Write();
    if (h2 != nullptr)
        h2->Write();
    fout.Close();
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
    if (!startWorker())
        return;

    BaselineRunConfig config;
    config.cmdFolder = sCMDFolder;
    config.filterFile = sBLFilterFile;
    config.saveFileName = sBLSaveFileName;
    config.fileSizeBytes = static_cast<uint64_t>(u16BLFileSize) * 1024 * 1024;
    config.receiveTimeMinutes = u16BLRecvTime;
    QMetaObject::invokeMethod(dpuWorker, [worker = dpuWorker, config]() { worker->runBaseline(config); },
                              Qt::QueuedConnection);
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
    if (!startWorker())
        return;
    resetSignalCanvas();

    SignalRunConfig config;
    config.cmdFolder = sCMDFolder;
    config.thresholdFolder = sSGThresholdFolder;
    config.saveFileName = sSGSaveFileName;
    config.count = u16SGCount;
    config.fileSizeBytes = static_cast<uint64_t>(u16SGFileSize) * 1024 * 1024;
    config.receiveTimeMinutes = u16SGRecvTime;
    QMetaObject::invokeMethod(dpuWorker, [worker = dpuWorker, config]() { worker->runSignal(config); },
                              Qt::QueuedConnection);
}
