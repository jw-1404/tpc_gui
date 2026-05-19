#ifndef FORMTMVA_H
#define FORMTMVA_H

#include <QWidget>
#include <QSettings>

#include "TMVAClassification.h"
#include "TMVAClassificationApplication.h"

namespace Ui {
class FormTMVA;
}

class FormTMVA : public QWidget
{
    Q_OBJECT

public:
    explicit FormTMVA(QWidget *parent = nullptr);
    ~FormTMVA();

private:
    Ui::FormTMVA *ui;
    QSettings *settings = nullptr;
    std::string sDataFolder = "./";

    TMVAClassification *tmvaClassification = nullptr;
    TMVAClassificationApplication *tmvaClassificationApplication = nullptr;
    std::unique_ptr<std::thread> upTaskThread;
    std::mutex operationMutex;

    std::string sBackgroundFileName = "";
    std::string sSignalFileName = "";
    std::string sTestFileName = "";

    int iNBkg = 0;
    int iNSig = 0;

    double dThreshold = 0.0;

    void startTask(std::function<void()> task);

private slots:
    void on_lineEdit_BkgFN_textChanged(const QString &arg1);
    void on_pushButton_OpenBkgFN_clicked();
    void on_spinBox_nBkg_valueChanged(int arg1);

    void on_lineEdit_SgnFN_textChanged(const QString &arg1);
    void on_pushButton_OpenSgnFN_clicked();
    void on_spinBox_nSig_valueChanged(int arg1);

    void on_pushButton_StartTrain_clicked();

    void on_lineEdit_TestFN_textChanged(const QString &arg1);
    void on_pushButton_OpenTestFN_clicked();

    void on_doubleSpinBox_Threshold_valueChanged(double arg1);

    void on_pushButton_StartTest_clicked();
};

#endif // FORMTMVA_H
