#ifndef FORMVISUALIZATION_H
#define FORMVISUALIZATION_H

#include "TCanvasWidget.h"
#include "Visualization.h"
#include <QWidget>
#include <qboxlayout.h>
#include <qsettings.h>

namespace Ui
{
class FormVisualization;
}

class FormVisualization : public QWidget
{
    Q_OBJECT

  public:
    explicit FormVisualization(QWidget *parent = nullptr);
    ~FormVisualization();

    Visualization *GetVisualization()
    {
        return visualization;
    }

  private:
    Ui::FormVisualization *ui;
    QSettings *settings = nullptr;

    std::thread *threadChannel = nullptr;
    std::thread *threadEvent = nullptr;
    std::thread *threadMaps = nullptr;
    std::thread *threadTrack = nullptr;
    std::thread *threadSpectrum = nullptr;
    std::thread *threadSigma = nullptr;
    std::thread *threadDrift = nullptr;

    Visualization *visualization = nullptr;
    // Visualization* vChannel = nullptr;
    // Visualization* vEvent = nullptr;
    // Visualization* vMaps = nullptr;
    // Visualization* vTrack = nullptr;
    // Visualization* vSpectrum = nullptr;
    // Visualization* vSigma = nullptr;
    // Visualization* vTest = nullptr;

    QVBoxLayout *layoutChannel = nullptr;
    QVBoxLayout *layoutEvent = nullptr;
    QVBoxLayout *layoutMaps = nullptr;
    QVBoxLayout *layoutTrack = nullptr;
    QVBoxLayout *layoutSpectrum = nullptr;
    QVBoxLayout *layoutSigma = nullptr;
    QVBoxLayout *layoutDrift = nullptr;
    QVBoxLayout *layoutTest = nullptr;

    TCanvasWidget *tCanvasChannel = nullptr;
    TCanvasWidget *tCanvasEvent = nullptr;
    TCanvasWidget *tCanvasMaps = nullptr;
    TCanvasWidget *tCanvasTrack = nullptr;
    TCanvasWidget *tCanvasSpectrum = nullptr;
    TCanvasWidget *tCanvasSigma = nullptr;
    TCanvasWidget *tCanvasDrift = nullptr;
    TCanvasWidget *tCanvasTest = nullptr;

    ParamVisualization paramVisualization = {};

    ParamChannelWaveform paramCW = {};
    ParamEventWaveform paramEW = {};
    ParamMap paramM = {};
    ParamTrack paramT = {};
    ParamSpectrum paramS = {};
    ParamSigma paramSm = {};

  private slots:
    void on_tabWidget_currentChanged(int index);

    void on_spinBox_Channel_Index_valueChanged(int arg1);
    void on_spinBox_Channel_BeginNum_valueChanged(int arg1);
    void on_spinBox_Channel_FigNum_valueChanged(int arg1);

    void on_spinBox_Event_Index_valueChanged(int arg1);
    void on_radioButton_XY_toggled(bool checked);
    void on_radioButton_All_toggled(bool checked);

    void on_doubleSpinBox_Distance_valueChanged(double arg1);

    void on_spinBox_Track_Index_valueChanged(int arg1);

    void on_doubleSpinBox_LEnergyCut_editingFinished();
    void on_doubleSpinBox_HEnergyCut_editingFinished();

    void on_checkBox_Map_stateChanged(int arg1);
};

#endif // FORMVISUALIZATION_H
