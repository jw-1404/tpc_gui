#ifndef FORMCFGDPU_H
#define FORMCFGDPU_H

#include "DpuAcquisitionWorker.h"
#include "MapExtract.h"
#include "QBoxLayout"
#include "TCanvasWidget.h"
#include "TH2.h"
#include <QThread>
#include <QWidget>
#include <cstdint>
#include <qsettings.h>

namespace Ui
{
class FormCfgDPU;
}

class FormCfgDPU : public QWidget
{
    Q_OBJECT

  public:
    explicit FormCfgDPU(QWidget *parent = nullptr);
    ~FormCfgDPU();

  private:
    Ui::FormCfgDPU *ui;
    QSettings *settings = nullptr;
    std::string sDataFolder = "";
    char cTimeStr[64];
    QThread *dpuThread = nullptr;
    DpuAcquisitionWorker *dpuWorker = nullptr;
    QVBoxLayout *layoutMaps = nullptr;
    HitPoint mHitPoint;
    TH1I *h1 = nullptr;
    TH2I *h2 = nullptr;
    int iMax = 0;
    int iAntiCount = 0;
    TCanvasWidget *tCanvasMaps = nullptr;
    std::string sBLSaveFileName = "";
    std::string sSGSaveFileName = "";
    std::string sCMDFolder = "";

    std::string sBLSaveTo = "";
    std::string sBLFilterFile = "";
    uint16_t u16BLFileSize = 0;
    uint16_t u16BLRecvTime = 0;

    std::string sSGSaveTo = "";
    std::string sSGSaveToSuffix = "";
    std::string sSGThresholdFolder = "";
    uint16_t u16SGCount = 1;
    uint16_t u16SGFileSize = 0;
    uint16_t u16SGRecvTime = 0;

    bool startWorker();
    void finishWorker();
    void resetSignalCanvas();
    void appendLog(const QString &message);
    void updateHit(const HitPoint &hitPoint);
    void saveCanvas(const QString &datFileName);

  private slots:
    void on_lineEdit_BLSaveTo_textChanged(const QString &arg1);
    void on_lineEdit_FilterFName_textChanged(const QString &arg1);
    void on_pushButton_OpenFilter_clicked();
    void on_spinBox_BLFSize_valueChanged(const int &arg1);
    void on_spinBox_BLRTime_valueChanged(const int &arg1);
    void on_pushButton_BLStart_clicked();

    void on_lineEdit_SGSaveTo_textChanged(const QString &arg1);
    void on_lineEdit_ThresholdFName_textChanged(const QString &arg1);
    void on_pushButton_OpenThreshold_clicked();
    void on_spinBox_SGC_valueChanged(const int &arg1);
    void on_spinBox_SGFSize_valueChanged(const int &arg1);
    void on_spinBox_SGRTime_valueChanged(const int &arg1);
    void on_pushButton_SGStart_clicked();
};

#endif // FORMCFGDPU_H
