#include "formdataanalysis.h"
#include "../ui/ui_formdataanalysis.h"
#include "DataAnalysis.h"
#include <QMetaObject>
#include <QMetaType>
#include <qfiledialog.h>
#include <qobject.h>

FormDataAnalysis::FormDataAnalysis(QWidget *parent) : QWidget(parent), ui(new Ui::FormDataAnalysis)
{
    qRegisterMetaType<DataAnalysisSignal>("DataAnalysisSignal");
    ui->setupUi(this);
    paramExtractData.pbIsTriggerMode = false;
    paramExtractData.pTPCType = kSmallTPC;
    paramWriteConfig.pbIsTimeCharge = false;
    paramWriteConfig.piRiseStep = 30;
    paramWriteConfig.piCompThres = 5;
    paramWriteConfig.piTrigChanNum = 2;
    paramWriteConfig.piTrigDelay = 600;
    paramWriteConfig.piTrigWait = 10;
    paramWriteConfig.piDiscSampCycle = 4000000;
    paramWriteFilter.pdSamplePeriod = 0.000000025;
    paramWriteFilter.pdCR_R1_M = 100000;
    paramWriteFilter.pdCR_R2_R = 5000;
    paramWriteFilter.pdCR_C = 0.0000000001;
    paramWriteFilter.pdRC1_M = 2.5;
    paramWriteFilter.pdRC1_R = 5000;
    paramWriteFilter.pdRC1_C = 0.0000000001;
    paramWriteFilter.pdRC2_M = 1.5;
    paramWriteFilter.pdRC2_R = 5000;
    paramWriteFilter.pdRC2_C = 0.0000000001;
    paramWriteFilter.pdCR_OutputBaseline = 50;
    paramWriteFilter.pdCR_AdjustBaseline = 0.0;
    settings = new QSettings("settings.ini", QSettings::IniFormat);
    sDataFolder = settings->value("DataFolder", sDataFolder.c_str()).toString().toStdString();
    paramExtractData.psDataFileName =
        settings->value("DataAnalysis/DataFileName", paramExtractData.psDataFileName.c_str()).toString().toStdString();
    paramExtractData.pbIsTriggerMode =
        settings->value("DataAnalysis/IsTriggerMode", paramExtractData.pbIsTriggerMode).toBool();
    paramExtractData.pTPCType = (TPCType)settings->value("Visualization/TPCType", paramExtractData.pTPCType).toInt();
    paramWriteConfig.piRiseStep = settings->value("DataAnalysis/RiseStep", paramWriteConfig.piRiseStep).toInt();
    paramWriteConfig.pbIsTimeCharge =
        settings->value("DataAnalysis/IsTimeCharge", paramWriteConfig.pbIsTimeCharge).toBool();
    paramWriteConfig.piCompThres = settings->value("DataAnalysis/Threshold", paramWriteConfig.piCompThres).toInt();
    paramWriteConfig.piTrigChanNum =
        settings->value("DataAnalysis/TrigChannelNum", paramWriteConfig.piTrigChanNum).toInt();
    paramWriteConfig.piTrigDelay = settings->value("DataAnalysis/TrigDelayCycle", paramWriteConfig.piTrigDelay).toInt();
    paramWriteConfig.piTrigWait = settings->value("DataAnalysis/TrigWaitCycle", paramWriteConfig.piTrigWait).toInt();
    paramWriteConfig.piDiscSampCycle =
        settings->value("DataAnalysis/DiscSampCycle", paramWriteConfig.piDiscSampCycle).toInt();
    paramWriteFilter.pdSamplePeriod =
        settings->value("DataAnalysis/SampPeriod", paramWriteFilter.pdSamplePeriod).toDouble();
    paramWriteFilter.pdCR_R1_M = settings->value("DataAnalysis/CR_R1_M", paramWriteFilter.pdCR_R1_M).toDouble();
    paramWriteFilter.pdCR_R2_R = settings->value("DataAnalysis/CR_R2_R", paramWriteFilter.pdCR_R2_R).toDouble();
    paramWriteFilter.pdCR_C = settings->value("DataAnalysis/CR_C", paramWriteFilter.pdCR_C).toDouble();
    paramWriteFilter.pdRC1_M = settings->value("DataAnalysis/RC1_M", paramWriteFilter.pdRC1_M).toDouble();
    paramWriteFilter.pdRC1_R = settings->value("DataAnalysis/RC1_R", paramWriteFilter.pdRC1_R).toDouble();
    paramWriteFilter.pdRC1_C = settings->value("DataAnalysis/RC1_C", paramWriteFilter.pdRC1_C).toDouble();
    paramWriteFilter.pdRC2_M = settings->value("DataAnalysis/RC2_M", paramWriteFilter.pdRC2_M).toDouble();
    paramWriteFilter.pdRC2_R = settings->value("DataAnalysis/RC2_R", paramWriteFilter.pdRC2_R).toDouble();
    paramWriteFilter.pdRC2_C = settings->value("DataAnalysis/RC2_C", paramWriteFilter.pdRC2_C).toDouble();
    paramWriteFilter.pdCR_OutputBaseline =
        settings->value("DataAnalysis/OutBaseline", paramWriteFilter.pdCR_OutputBaseline).toDouble();
    paramWriteFilter.pdCR_AdjustBaseline =
        settings->value("DataAnalysis/AdjBaseline", paramWriteFilter.pdCR_AdjustBaseline).toDouble();
    ui->lineEdit_DataFName->setText(QString::fromStdString(paramExtractData.psDataFileName));
    ui->radioButton_Baseline->setChecked(!paramExtractData.pbIsTriggerMode);
    ui->radioButton_Trigger->setChecked(paramExtractData.pbIsTriggerMode);
    ui->spinBox_RiseStep->setValue(paramWriteConfig.piRiseStep);
    ui->radioButton_Waveform->setChecked(!paramWriteConfig.pbIsTimeCharge);
    ui->radioButton_TimeCharge->setChecked(paramWriteConfig.pbIsTimeCharge);
    ui->spinBox_Threshold->setValue(paramWriteConfig.piCompThres);
    ui->spinBox_TrigChannelNum->setValue(paramWriteConfig.piTrigChanNum);
    ui->spinBox_TrigDelayCycle->setValue(paramWriteConfig.piTrigDelay);
    ui->spinBox_TrigWaitCycle->setValue(paramWriteConfig.piTrigWait);
    ui->spinBox_DiscSampCycle->setValue(paramWriteConfig.piDiscSampCycle);
    ui->lineEdit_SampPeriod->setText(QString::number(paramWriteFilter.pdSamplePeriod));
    ui->lineEdit_CR_R1_M->setText(QString::number(paramWriteFilter.pdCR_R1_M));
    ui->lineEdit_CR_R2_R->setText(QString::number(paramWriteFilter.pdCR_R2_R));
    ui->lineEdit_CR_C->setText(QString::number(paramWriteFilter.pdCR_C));
    ui->lineEdit_RC1_M->setText(QString::number(paramWriteFilter.pdRC1_M));
    ui->lineEdit_RC1_R->setText(QString::number(paramWriteFilter.pdRC1_R));
    ui->lineEdit_RC1_C->setText(QString::number(paramWriteFilter.pdRC1_C));
    ui->lineEdit_RC2_M->setText(QString::number(paramWriteFilter.pdRC2_M));
    ui->lineEdit_RC2_R->setText(QString::number(paramWriteFilter.pdRC2_R));
    ui->lineEdit_RC2_C->setText(QString::number(paramWriteFilter.pdRC2_C));
    ui->lineEdit_OutBaseline->setText(QString::number(paramWriteFilter.pdCR_OutputBaseline));
    ui->lineEdit_AdjBaseline->setText(QString::number(paramWriteFilter.pdCR_AdjustBaseline));
    ui->progressBar->setValue(0);
}

FormDataAnalysis::~FormDataAnalysis()
{

    if (tDataAnalysis != nullptr)
    {
        if (tDataAnalysis->joinable())
            tDataAnalysis->join();
    }
    delete ui;
}

void FormDataAnalysis::startTask(std::function<void(DataAnalysis &)> task)
{
    std::lock_guard<std::mutex> lock(operationMutex);
    if (tDataAnalysis != nullptr)
    {
        if (tDataAnalysis->joinable())
            tDataAnalysis->join();
    }
    tDataAnalysis = std::make_unique<std::thread>([this, task]() {
        DataAnalysis dataAnalysis;
        QObject::connect(&dataAnalysis, &DataAnalysis::SignalDataAnalysis, this, [this](DataAnalysisSignal signal) {
            if (signal.sMessage != "")
            {
                ui->textBrowser->append(signal.sMessage);
            }
            if (signal.iProgress >= 0 && signal.iProgress <= 100)
                ui->progressBar->setValue(signal.iProgress);
        });
        task(dataAnalysis);
    });
}

void FormDataAnalysis::on_radioButton_Baseline_toggled(bool checked)
{
    if (checked)
    {
        paramExtractData.pbIsTriggerMode = false;
        settings->setValue("DataAnalysis/IsTriggerMode", paramExtractData.pbIsTriggerMode);
    }
}

void FormDataAnalysis::on_radioButton_Trigger_toggled(bool checked)
{
    if (checked)
    {
        paramExtractData.pbIsTriggerMode = true;
        settings->setValue("DataAnalysis/IsTriggerMode", paramExtractData.pbIsTriggerMode);
    }
}

void FormDataAnalysis::on_lineEdit_DataFName_textChanged(const QString &arg1)
{
    paramExtractData.psDataFileName = arg1.toStdString();
    settings->setValue("DataAnalysis/DataFileName", paramExtractData.psDataFileName.c_str());
}

void FormDataAnalysis::on_pushButton_OpenDataFile_clicked()
{
    QString qsDataFileName = QFileDialog::getOpenFileName(this, "Select Data File", QString::fromStdString(sDataFolder),
                                                          "Data Files (*.dat)");
    if (qsDataFileName.isEmpty())
    {
        return;
    }
    ui->lineEdit_DataFName->setText(qsDataFileName);
}

void FormDataAnalysis::on_pushButton_BegExtract_clicked()
{
    ParamExtractData param = paramExtractData;
    startTask([param](DataAnalysis &dataAnalysis) {
        dataAnalysis.SetExtractDataParam(param);
        dataAnalysis.Dat2Root();
    });
}

void FormDataAnalysis::on_pushButton_AntiCoincidence_clicked()
{
    ParamExtractData param = paramExtractData;
    startTask([param](DataAnalysis &dataAnalysis) {
        dataAnalysis.SetExtractDataParam(param);
        dataAnalysis.AntiCoincidence();
    });
}

void FormDataAnalysis::on_pushButton_ExtractFeatures_clicked()
{
    ParamExtractData param = paramExtractData;
    startTask([param](DataAnalysis &dataAnalysis) {
        dataAnalysis.SetExtractDataParam(param);
        dataAnalysis.ExtractFeatures();
    });
}

void FormDataAnalysis::on_radioButton_Waveform_toggled(bool checked)
{
    if (checked)
    {
        paramWriteConfig.pbIsTimeCharge = false;
        settings->setValue("DataAnalysis/IsTimeCharge", paramWriteConfig.pbIsTimeCharge);
    }
}

void FormDataAnalysis::on_radioButton_TimeCharge_toggled(bool checked)
{
    if (checked)
    {
        paramWriteConfig.pbIsTimeCharge = true;
        settings->setValue("DataAnalysis/IsTimeCharge", paramWriteConfig.pbIsTimeCharge);
    }
}

void FormDataAnalysis::on_spinBox_RiseStep_valueChanged(int arg1)
{
    paramWriteConfig.piRiseStep = arg1;
    settings->setValue("DataAnalysis/RiseStep", paramWriteConfig.piRiseStep);
}

void FormDataAnalysis::on_spinBox_Threshold_valueChanged(int arg1)
{
    paramWriteConfig.piCompThres = arg1;
    settings->setValue("DataAnalysis/Threshold", paramWriteConfig.piCompThres);
}

void FormDataAnalysis::on_spinBox_TrigChannelNum_valueChanged(int arg1)
{
    paramWriteConfig.piTrigChanNum = arg1;
    settings->setValue("DataAnalysis/TrigChannelNum", paramWriteConfig.piTrigChanNum);
}

void FormDataAnalysis::on_spinBox_TrigDelayCycle_valueChanged(int arg1)
{
    paramWriteConfig.piTrigDelay = arg1;
    settings->setValue("DataAnalysis/TrigDelayCycle", paramWriteConfig.piTrigDelay);
}

void FormDataAnalysis::on_spinBox_TrigWaitCycle_valueChanged(int arg1)
{
    paramWriteConfig.piTrigWait = arg1;
    settings->setValue("DataAnalysis/TrigWaitCycle", paramWriteConfig.piTrigWait);
}

void FormDataAnalysis::on_spinBox_DiscSampCycle_valueChanged(int arg1)
{
    paramWriteConfig.piDiscSampCycle = arg1;
    settings->setValue("DataAnalysis/DiscSampCycle", paramWriteConfig.piDiscSampCycle);
}

void FormDataAnalysis::on_pushButton_WriteConfig_clicked()
{
    ParamExtractData param = paramExtractData;
    ParamWriteConfig config = paramWriteConfig;
    ParamWriteFilter filter = paramWriteFilter;
    startTask([param, config, filter](DataAnalysis &dataAnalysis) {
        dataAnalysis.SetExtractDataParam(param);
        dataAnalysis.SetWriteConfigParam(config);
        dataAnalysis.SetWriteFilterParam(filter);
        dataAnalysis.WriteConfigFile();
    });
}

void FormDataAnalysis::on_lineEdit_SampPeriod_textChanged(const QString &arg1)
{
    paramWriteFilter.pdSamplePeriod = arg1.toDouble();
    settings->setValue("DataAnalysis/SampPeriod", paramWriteFilter.pdSamplePeriod);
}

void FormDataAnalysis::on_lineEdit_CR_R1_M_textChanged(const QString &arg1)
{
    paramWriteFilter.pdCR_R1_M = arg1.toDouble();
    settings->setValue("DataAnalysis/CR_R1_M", paramWriteFilter.pdCR_R1_M);
}

void FormDataAnalysis::on_lineEdit_CR_R2_R_textChanged(const QString &arg1)
{
    paramWriteFilter.pdCR_R2_R = arg1.toDouble();
    settings->setValue("DataAnalysis/CR_R2_R", paramWriteFilter.pdCR_R2_R);
}

void FormDataAnalysis::on_lineEdit_CR_C_textChanged(const QString &arg1)
{
    paramWriteFilter.pdCR_C = arg1.toDouble();
    settings->setValue("DataAnalysis/CR_C", paramWriteFilter.pdCR_C);
}

void FormDataAnalysis::on_lineEdit_RC1_M_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC1_M = arg1.toDouble();
    settings->setValue("DataAnalysis/RC1_M", paramWriteFilter.pdRC1_M);
}

void FormDataAnalysis::on_lineEdit_RC1_R_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC1_R = arg1.toDouble();
    settings->setValue("DataAnalysis/RC1_R", paramWriteFilter.pdRC1_R);
}

void FormDataAnalysis::on_lineEdit_RC1_C_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC1_C = arg1.toDouble();
    settings->setValue("DataAnalysis/RC1_C", paramWriteFilter.pdRC1_C);
}

void FormDataAnalysis::on_lineEdit_RC2_M_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC2_M = arg1.toDouble();
    settings->setValue("DataAnalysis/RC2_M", paramWriteFilter.pdRC2_M);
}

void FormDataAnalysis::on_lineEdit_RC2_R_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC2_R = arg1.toDouble();
    settings->setValue("DataAnalysis/RC2_R", paramWriteFilter.pdRC2_R);
}

void FormDataAnalysis::on_lineEdit_RC2_C_textChanged(const QString &arg1)
{
    paramWriteFilter.pdRC2_C = arg1.toDouble();
    settings->setValue("DataAnalysis/RC2_C", paramWriteFilter.pdRC2_C);
}

void FormDataAnalysis::on_lineEdit_OutBaseline_textChanged(const QString &arg1)
{
    paramWriteFilter.pdCR_OutputBaseline = arg1.toDouble();
    settings->setValue("DataAnalysis/OutBaseline", paramWriteFilter.pdCR_OutputBaseline);
}

void FormDataAnalysis::on_lineEdit_AdjBaseline_textChanged(const QString &arg1)
{
    paramWriteFilter.pdCR_AdjustBaseline = arg1.toDouble();
    settings->setValue("DataAnalysis/AdjBaseline", paramWriteFilter.pdCR_AdjustBaseline);
}

void FormDataAnalysis::on_pushButton_WriteFilter_clicked()
{
    ParamExtractData param = paramExtractData;
    ParamWriteFilter filter = paramWriteFilter;
    startTask([param, filter](DataAnalysis &dataAnalysis) {
        dataAnalysis.SetExtractDataParam(param);
        dataAnalysis.SetWriteFilterParam(filter);
        dataAnalysis.WriteFilterFile();
    });
}
