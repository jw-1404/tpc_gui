#include "formvisualization.h"
#include "../ui/ui_formvisualization.h"
#include "DataAnalysis.h"
#include "TAxis.h"
#include "TCanvasWidget.h"
#include "TF2.h"
#include "TGeoManager.h"
#include "TGraph.h"
#include "TH2.h"
#include "TMultiGraph.h"
#include "TPad.h"
#include "Visualization.h"
#include <TStyle.h>
#include <qboxlayout.h>

FormVisualization::FormVisualization(QWidget *parent) : QWidget(parent), ui(new Ui::FormVisualization)
{
    ui->setupUi(this);
    ui->progressBar->setValue(0);
    paramVisualization.pTPCType = kSmallTPC;

    paramCW.pu16ChannelIndex = 0;
    paramCW.pu16BeginNum = 0;
    paramCW.pu16FigureNum = 1;
    paramEW.pu64EventIndex = 0;
    paramEW.pbIsAllChannel = false;
    paramM.pdDistance = 0.0;
    paramT.pu64EventIndex = 0;
    paramSm.pbMapChannel = false;

    settings = new QSettings("settings.ini", QSettings::IniFormat);
    paramVisualization.psDataFileName =
        settings->value("DataAnalysis/DataFileName", paramVisualization.psDataFileName.c_str())
            .toString()
            .toStdString();
    paramVisualization.pTPCType =
        (TPCType)settings->value("Visualization/TPCType", paramVisualization.pTPCType).toInt();
    paramM.pdDistance = settings->value("Visualization/MapDistance", paramM.pdDistance).toDouble();

    visualization = new Visualization();
    QObject::connect(visualization, &Visualization::SignalVisualization, this, [&](VisualizationSignal signal) {
        if (signal.dProgress != -1)
        {
            ui->progressBar->setValue(signal.dProgress);
        }

        if (signal.sMessage != "")
        {
            ui->textBrowser_Log->append(signal.sMessage);
        }
    });
}

FormVisualization::~FormVisualization()
{
    // if (tCanvasChannel)
    //{
    //     layoutChannel->removeWidget(tCanvasChannel);
    //     delete tCanvasChannel;
    //     delete layoutChannel;
    //     tCanvasChannel = nullptr;
    //     layoutChannel = nullptr;
    // }
    // if (tCanvasEvent)
    //{
    //     layoutEvent->removeWidget(tCanvasEvent);
    //     delete tCanvasEvent;
    //     delete layoutEvent;
    //     tCanvasEvent = nullptr;
    //     layoutEvent = nullptr;
    // }
    // if (tCanvasMaps)
    //{
    //     layoutMaps->removeWidget(tCanvasMaps);
    //     delete tCanvasMaps;
    //     delete layoutMaps;
    //     tCanvasMaps = nullptr;
    //     layoutMaps = nullptr;
    // }
    // if (tCanvasTrack)
    //{
    //     layoutTrack->removeWidget(tCanvasTrack);
    //     delete tCanvasTrack;
    //     delete layoutTrack;
    //     tCanvasTrack = nullptr;
    //     layoutTrack = nullptr;
    // }
    // if (tCanvasSpectrum)
    //{
    //     layoutSpectrum->removeWidget(tCanvasSpectrum);
    //     delete tCanvasSpectrum;
    //     delete layoutSpectrum;
    //     tCanvasSpectrum = nullptr;
    //     layoutSpectrum = nullptr;
    // }
    // if (tCanvasSigma)
    //{
    //     layoutSigma->removeWidget(tCanvasSigma);
    //     delete tCanvasSigma;
    //     delete layoutSigma;
    //     tCanvasSigma = nullptr;
    //     layoutSigma = nullptr;
    // }
    // if (visualization)
    // {
    //     delete visualization;
    //     visualization = nullptr;
    // }

    delete ui;
}

void FormVisualization::on_tabWidget_currentChanged(int index)
{
    if (index == 0)
    {
        if (tCanvasChannel == nullptr)
        {
            layoutChannel = new QVBoxLayout(ui->widget_Channel);
            tCanvasChannel = new TCanvasWidget(ui->widget_Channel);
            paramVisualization.ptCanvasWidget = tCanvasChannel;
            layoutChannel->addWidget(tCanvasChannel);
            visualization->SetDrawOptions(paramVisualization);
            // visualization->DrawChannelWaveform();
            ui->spinBox_Channel_FigNum->setValue(1);
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasChannel;
            visualization->SetDrawOptions(paramVisualization);
            // visualization->DrawChannelWaveform();
        }
    }
    else if (index == 1)
    {
        if (tCanvasEvent == nullptr)
        {
            layoutEvent = new QVBoxLayout(ui->widget_Event);
            tCanvasEvent = new TCanvasWidget(ui->widget_Event);
            layoutEvent->addWidget(tCanvasEvent);
            paramVisualization.ptCanvasWidget = tCanvasEvent;
            visualization->SetDrawOptions(paramVisualization);
            ui->radioButton_XY->setChecked(true);
            // visualization->DrawEventWaveform();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasEvent;
            visualization->SetDrawOptions(paramVisualization);
            // visualization->DrawEventWaveform();
        }
    }
    else if (index == 2)
    {
        if (tCanvasMaps == nullptr)
        {
            layoutMaps = new QVBoxLayout(ui->widget_Maps);
            tCanvasMaps = new TCanvasWidget(ui->widget_Maps);
            // tCanvasMaps->GetCanvas()->SetCanvasSize(800, 800);
            layoutMaps->addWidget(tCanvasMaps);
            paramVisualization.ptCanvasWidget = tCanvasMaps;
            visualization->SetDrawOptions(paramVisualization);
            ui->doubleSpinBox_Distance->setValue(paramM.pdDistance);
            // visualization->DrawMap();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasMaps;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawMap();
        }
    }
    else if (index == 3)
    {
        if (tCanvasTrack == nullptr)
        {
            layoutTrack = new QVBoxLayout(ui->widget_Track);
            tCanvasTrack = new TCanvasWidget(ui->widget_Track);
            layoutTrack->addWidget(tCanvasTrack);
            paramVisualization.ptCanvasWidget = tCanvasTrack;
            visualization->SetDrawOptions(paramVisualization);
            ui->spinBox_Track_Index->setValue(1);
            // visualization->DrawTrack();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasTrack;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawTrack();
        }
    }
    else if (index == 4)
    {
        if (tCanvasSpectrum == nullptr)
        {
            layoutSpectrum = new QVBoxLayout(ui->widget_Spectrum);
            tCanvasSpectrum = new TCanvasWidget(ui->widget_Spectrum);
            layoutSpectrum->addWidget(tCanvasSpectrum);
            paramVisualization.ptCanvasWidget = tCanvasSpectrum;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawSpectrum();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasSpectrum;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawSpectrum();
        }
    }
    else if (index == 5)
    {
        if (tCanvasSigma == nullptr)
        {
            layoutSigma = new QVBoxLayout(ui->widget_Sigma);
            tCanvasSigma = new TCanvasWidget(ui->widget_Sigma);
            layoutSigma->addWidget(tCanvasSigma);
            paramVisualization.ptCanvasWidget = tCanvasSigma;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawMeanSigma();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasSigma;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawMeanSigma();
        }
    }
    else if (index == 6)
    {
        if (tCanvasDrift == nullptr)
        {
            layoutDrift = new QVBoxLayout(ui->widget_DriftTime);
            tCanvasDrift = new TCanvasWidget(ui->widget_DriftTime);
            layoutDrift->addWidget(tCanvasDrift);
            paramVisualization.ptCanvasWidget = tCanvasDrift;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawDriftTime();
        }
        else
        {
            paramVisualization.ptCanvasWidget = tCanvasDrift;
            visualization->SetDrawOptions(paramVisualization);
            visualization->DrawDriftTime();
        }
    }
    // else if (index == 6)
    //{
    //     layoutTest = new QVBoxLayout(ui->widget_test);
    //     tCanvasTest = new TCanvasWidget(ui->widget_test);
    //     layoutTest->addWidget(tCanvasTest);
    //     paramVisualization.ptCanvasWidget = tCanvasTest;
    //     visualization->SetDrawOptions(paramVisualization);
    //     visualization->DrawTest();
    // }
}

void FormVisualization::on_spinBox_Channel_Index_valueChanged(int arg1)
{
    paramCW.pu16ChannelIndex = arg1;
    visualization->SetChannelWaveformParam(paramCW);
    visualization->DrawChannelWaveform();
}

void FormVisualization::on_spinBox_Channel_BeginNum_valueChanged(int arg1)
{
    paramCW.pu16BeginNum = arg1;
    visualization->SetChannelWaveformParam(paramCW);
    visualization->DrawChannelWaveform();
}

void FormVisualization::on_spinBox_Channel_FigNum_valueChanged(int arg1)
{
    paramCW.pu16FigureNum = arg1;
    visualization->SetChannelWaveformParam(paramCW);
    visualization->DrawChannelWaveform();
}

void FormVisualization::on_spinBox_Event_Index_valueChanged(int arg1)
{
    paramEW.pu64EventIndex = arg1;
    visualization->SetEventWaveformParam(paramEW);
    visualization->DrawEventWaveform();
}

void FormVisualization::on_radioButton_XY_toggled(bool checked)
{
    paramEW.pbIsAllChannel = !checked;
    visualization->SetEventWaveformParam(paramEW);
    visualization->DrawEventWaveform();
}

void FormVisualization::on_radioButton_All_toggled(bool checked)
{
    paramEW.pbIsAllChannel = checked;
    visualization->SetEventWaveformParam(paramEW);
    visualization->DrawEventWaveform();
}

void FormVisualization::on_doubleSpinBox_Distance_valueChanged(double arg1)
{
    paramM.pdDistance = arg1;
    settings->setValue("Visualization/MapDistance", paramM.pdDistance);
    visualization->SetMapParam(paramM);
    visualization->DrawMap();
}

void FormVisualization::on_spinBox_Track_Index_valueChanged(int arg1)
{
    paramT.pu64EventIndex = arg1;
    visualization->SetTrackParam(paramT);
    visualization->DrawTrack();
}

void FormVisualization::on_doubleSpinBox_HEnergyCut_editingFinished()
{
    paramS.pdHEnergyCut = ui->doubleSpinBox_HEnergyCut->value();
    visualization->SetSpectrumParam(paramS);
    visualization->DrawSpectrum();
}

void FormVisualization::on_doubleSpinBox_LEnergyCut_editingFinished()
{
    paramS.pdLEnergyCut = ui->doubleSpinBox_LEnergyCut->value();
    visualization->SetSpectrumParam(paramS);
    visualization->DrawSpectrum();
}

void FormVisualization::on_checkBox_Map_stateChanged(int arg1)
{
    paramSm.pbMapChannel = arg1;
    visualization->SetSigmaParam(paramSm);
    visualization->DrawMeanSigma();
}
