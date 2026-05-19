#ifndef FORMDATAANALYSIS_H
#define FORMDATAANALYSIS_H

#include <QWidget>
#include "DataAnalysis.h"
#include <qsettings.h>

//class DataAnalysis;

namespace Ui {
class FormDataAnalysis;
}

class FormDataAnalysis : public QWidget
{
    Q_OBJECT

public:
    explicit FormDataAnalysis(QWidget *parent = nullptr);
    ~FormDataAnalysis();

private:
    Ui::FormDataAnalysis *ui;
    QSettings *settings = nullptr;
    std::string sDataFolder = "./";
    DataAnalysis* dataAnalysis = nullptr;
    //std::thread *tDataAnalysis = nullptr;
    std::unique_ptr<std::thread> tDataAnalysis;
    std::mutex operationMutex;

    ParamExtractData paramExtractData = {};
    ParamWriteConfig paramWriteConfig = {};
    ParamWriteFilter paramWriteFilter = {};

    void startTask(std::function<void()> task);

private slots:
    void on_radioButton_Baseline_toggled(bool checked);
    void on_radioButton_Trigger_toggled(bool checked);
    void on_lineEdit_DataFName_textChanged(const QString &arg1);
    void on_pushButton_OpenDataFile_clicked();
    void on_pushButton_BegExtract_clicked();
    void on_pushButton_AntiCoincidence_clicked();
    void on_pushButton_ExtractFeatures_clicked();

    void on_radioButton_Waveform_toggled(bool checked);
    void on_radioButton_TimeCharge_toggled(bool checked);
    void on_spinBox_RiseStep_valueChanged(int arg1);
    void on_spinBox_Threshold_valueChanged(int arg1);
    void on_spinBox_TrigChannelNum_valueChanged(int arg1);
    void on_spinBox_TrigDelayCycle_valueChanged(int arg1);
    void on_spinBox_TrigWaitCycle_valueChanged(int arg1);
    void on_spinBox_DiscSampCycle_valueChanged(int arg1);
    void on_pushButton_WriteConfig_clicked();

    void on_lineEdit_SampPeriod_textChanged(const QString &arg1);
    void on_lineEdit_CR_R1_M_textChanged(const QString &arg1);
    void on_lineEdit_CR_R2_R_textChanged(const QString &arg1);
    void on_lineEdit_CR_C_textChanged(const QString &arg1);
    void on_lineEdit_RC1_M_textChanged(const QString &arg1);
    void on_lineEdit_RC1_R_textChanged(const QString &arg1);
    void on_lineEdit_RC1_C_textChanged(const QString &arg1);
    void on_lineEdit_RC2_M_textChanged(const QString &arg1);
    void on_lineEdit_RC2_R_textChanged(const QString &arg1);
    void on_lineEdit_RC2_C_textChanged(const QString &arg1);
    void on_lineEdit_OutBaseline_textChanged(const QString &arg1);
    void on_lineEdit_AdjBaseline_textChanged(const QString &arg1);
    void on_pushButton_WriteFilter_clicked();
};

#endif // FORMDATAANALYSIS_H
