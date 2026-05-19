#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "formcfgdpu.h"
#include "formdataanalysis.h"
#include "formhvcalculator.h"
#include "formsitcp.h"
#include "formtmva.h"
#include "formvisualization.h"
#include <QMainWindow>
#include <QVBoxLayout>
#include <qboxlayout.h>
#include <qlayoutitem.h>
#include <qsettings.h>

QT_BEGIN_NAMESPACE
namespace Ui
{
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

  public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

  private:
    Ui::MainWindow *ui;
    QVBoxLayout *vLayout = nullptr;
    QSettings *settings = nullptr;
    std::string sDataFolder = "./";

    FormVisualization *formVisualization = nullptr;
    FormSiTCP *formSiTCP = nullptr;
    FormDataAnalysis *formDataAnalysis = nullptr;
    FormCfgDPU *formCfgDPU = nullptr;
    FormHVCalculator *formHVCalculator = nullptr;
    FormTMVA *formTMVA = nullptr;
    void AddWidget(QVBoxLayout *&layout, QWidget *widget);

  private slots:
    void on_action_Open_triggered();
    void on_action_Save_triggered();

    void on_actionSiTCP_triggered();
    void on_actionConfigDPU_triggered();

    void on_actionDataAnalysis_triggered();
    void on_actionVisualization_triggered();

    void on_actionTMVAClassification_triggered();

    void on_action_HV_Calculator_triggered();
};
#endif // MAINWINDOW_H
