#include "formtmva.h"
#include <mutex>
#include "../ui/ui_formtmva.h"
#include "TMVAClassification.h"
#include "TMVAClassificationApplication.h"
#include "qfiledialog.h"
#include "OutputRedirector.h"

FormTMVA::FormTMVA(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormTMVA)
{
    ui->setupUi(this);

    sBackgroundFileName = "";
    sSignalFileName = "";
    sTestFileName = "";

    tmvaClassification = new TMVAClassification();
    tmvaClassificationApplication = new TMVAClassificationApplication();

    settings = new QSettings("settings.ini", QSettings::IniFormat);
    sDataFolder = settings->value("DataFolder", sDataFolder.c_str()).toString().toStdString();
    sBackgroundFileName = settings->value("TMVA/BackgroundFileName", sBackgroundFileName.c_str()).toString().toStdString();
    sSignalFileName = settings->value("TMVA/SignalFileName", sSignalFileName.c_str()).toString().toStdString();
    sTestFileName = settings->value("TMVA/TestFileName", sTestFileName.c_str()).toString().toStdString();
    dThreshold = settings->value("TMVA/Threshold", dThreshold).toDouble();
    iNBkg = settings->value("TMVA/nBkg", iNBkg).toInt();
    iNSig = settings->value("TMVA/nSig", iNSig).toInt();

    ui->lineEdit_BkgFN->setText(QString::fromStdString(sBackgroundFileName));
    ui->lineEdit_SgnFN->setText(QString::fromStdString(sSignalFileName));
    ui->lineEdit_TestFN->setText(QString::fromStdString(sTestFileName));
    ui->doubleSpinBox_Threshold->setValue(dThreshold);
    ui->spinBox_nBkg->setValue(iNBkg);
    ui->spinBox_nSig->setValue(iNSig);

    QObject::connect(tmvaClassification, &TMVAClassification::SignalTMVAC, this, [&](TMVACSignal signal)
    {
        if (signal.sMessage != "")
        {
            ui->textBrowser_Log->append(signal.sMessage.c_str());
        }
        if (signal.iProgress >= 0 && signal.iProgress <= 100)
            ui->progressBar->setValue(signal.iProgress);
        //ui->progressBar->setValue(progress);
    });

    QObject::connect(tmvaClassificationApplication, &TMVAClassificationApplication::SignalTMVApp, this, [&](TMVAppSignal signal)
    {
        if (signal.sMessage != "")
        {
            ui->textBrowser_Log->append(signal.sMessage.c_str());
        }
        if (signal.iProgress >= 0 && signal.iProgress <= 100)
            ui->progressBar->setValue(signal.iProgress);
        //ui->progressBar->setValue(progress);
    });
}

FormTMVA::~FormTMVA()
{
    if (upTaskThread && upTaskThread->joinable())
    {
        upTaskThread->join();
    }
    delete tmvaClassification;
    delete tmvaClassificationApplication;
    delete settings;
    delete ui;
}

void FormTMVA::startTask(std::function<void()> task)
{
    std::lock_guard<std::mutex> lock(operationMutex);
    if (upTaskThread && upTaskThread->joinable())
    {
        upTaskThread->join();
    }
    upTaskThread = std::make_unique<std::thread>(task);
}

void FormTMVA::on_lineEdit_BkgFN_textChanged(const QString &arg1)
{
    sBackgroundFileName = arg1.toStdString();
    settings->setValue("TMVA/BackgroundFileName", sBackgroundFileName.c_str());
    settings->sync();
}

void FormTMVA::on_pushButton_OpenBkgFN_clicked()
{
    QString qsBackgroundFileName = QFileDialog::getOpenFileName(this, "Select Background File", QString::fromStdString(sDataFolder), "ROOT Files (*.root)");
    if (qsBackgroundFileName.isEmpty())
    {
        return;
    }
    ui->lineEdit_BkgFN->setText(qsBackgroundFileName);
}

void FormTMVA::on_spinBox_nBkg_valueChanged(int arg1)
{
    iNBkg = arg1;
    settings->setValue("TMVA/nBkg", iNBkg);
    settings->sync();
}

void FormTMVA::on_lineEdit_SgnFN_textChanged(const QString &arg1)
{
    sSignalFileName = arg1.toStdString();
    settings->setValue("TMVA/SignalFileName", sSignalFileName.c_str());
    settings->sync();
}

void FormTMVA::on_pushButton_OpenSgnFN_clicked()
{
    QString qsSignalFileName = QFileDialog::getOpenFileName(this, "Select Signal File", QString::fromStdString(sDataFolder), "ROOT Files (*.root)");
    if (qsSignalFileName.isEmpty())
    {
        return;
    }
    ui->lineEdit_SgnFN->setText(qsSignalFileName);
}

void FormTMVA::on_spinBox_nSig_valueChanged(int arg1)
{
    iNSig = arg1;
    settings->setValue("TMVA/nSig", iNSig);
    settings->sync();
}

void FormTMVA::on_pushButton_StartTrain_clicked()
{
    startTask([this]()
    {
        //OutputRedirector outputRedirector("TMVA.log");
        tmvaClassification->SetSignalFileName(sSignalFileName);
        tmvaClassification->SetBackgroundFileName(sBackgroundFileName);
        tmvaClassification->SetSignalNumber(iNSig);
        tmvaClassification->SetBackgroundNumber(iNBkg);
        //tmvaClassification->SetMethods("BDT");
        tmvaClassification->StartTMVAClassification();
    });
}

void FormTMVA::on_lineEdit_TestFN_textChanged(const QString &arg1)
{
    sTestFileName = arg1.toStdString();
    settings->setValue("TMVA/TestFileName", sTestFileName.c_str());
    settings->sync();
}

void FormTMVA::on_pushButton_OpenTestFN_clicked()
{
    QString qsTestFileName = QFileDialog::getOpenFileName(this, "Select Test File", QString::fromStdString(sDataFolder), "ROOT Files (*.root)");
    if (qsTestFileName.isEmpty())
    {
        return;
    }
    ui->lineEdit_TestFN->setText(qsTestFileName);
}

void FormTMVA::on_doubleSpinBox_Threshold_valueChanged(double arg1)
{
    dThreshold = arg1;
    settings->setValue("TMVA/Threshold", dThreshold);
    settings->sync();
}

void FormTMVA::on_pushButton_StartTest_clicked()
{
    startTask([this]()
    {
        //OutputRedirector outputRedirector("TMVA.log");
        tmvaClassificationApplication->SetThreshold(dThreshold);
        tmvaClassificationApplication->SetBackgroundFileName(sBackgroundFileName);
        tmvaClassificationApplication->SetSignalFileName(sSignalFileName);
        tmvaClassificationApplication->SetTestFileName(sTestFileName);
        tmvaClassificationApplication->StartTMVAClassificationApplication();
    });
}