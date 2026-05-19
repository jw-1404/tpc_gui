#include "mainwindow.h"
#include "../ui/ui_mainwindow.h"

#include "formcfgdpu.h"
#include "formdataanalysis.h"
#include "formsitcp.h"
#include "formvisualization.h"
#include <qfiledialog.h>
#include <qlayoutitem.h>
#include <qmessagebox.h>
#include <qobject.h>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    /*vLayout = new QVBoxLayout(ui->centralwidget);*/
    settings = new QSettings("settings.ini", QSettings::IniFormat);
    sDataFolder = settings->value("DataFolder", sDataFolder.c_str()).toString().toStdString();
}

MainWindow::~MainWindow()
{
    // if (vLayout)
    // {
    //     delete vLayout;
    //     vLayout = nullptr;
    // }
    // if (settings)
    // {
    //     delete settings;
    //     settings = nullptr;
    // }
    delete ui;
}

void MainWindow::on_action_Open_triggered()
{
    QString qsDataFolder = QFileDialog::getExistingDirectory(
        this, "Select Data Folder", QString::fromStdString(sDataFolder), QFileDialog::ShowDirsOnly);
    if (qsDataFolder.isEmpty())
    {
        return;
    }
    sDataFolder = qsDataFolder.toStdString() + "/";
    if (settings == nullptr)
    {
        settings = new QSettings("settings.ini", QSettings::IniFormat);
    }
    settings->setValue("DataFolder", sDataFolder.c_str());
    settings->sync();
}

void MainWindow::on_action_Save_triggered()
{
    if (formVisualization != nullptr)
    {
        QString qFigName = QFileDialog::getSaveFileName(
            this, "Save Image", QString::fromStdString(sDataFolder),
            "Image Files (*.png *.jpg *.bmp);;Portable Document Format (*.pdf);;All Files (*)");
        if (qFigName.isEmpty())
        {
            formVisualization->GetVisualization()->PrintCanvas();
        }
        else
        {
            formVisualization->GetVisualization()->PrintCanvas(qFigName.toStdString());
        }
    }
    else
    {
        QMessageBox::warning(this, "Warning", "Please draw the figure first!");
    }
}

void MainWindow::on_actionSiTCP_triggered()
{
    if (formTMVA != nullptr)
    {
        delete formTMVA;
        formTMVA = nullptr;
    }
    if (formCfgDPU != nullptr)
    {
        delete formCfgDPU;
        formCfgDPU = nullptr;
    }
    if (formDataAnalysis != nullptr)
    {
        delete formDataAnalysis;
        formDataAnalysis = nullptr;
    }
    if (formVisualization != nullptr)
    {
        delete formVisualization;
        formVisualization = nullptr;
    }
    if (formHVCalculator != nullptr)
    {
        delete formHVCalculator;
        formHVCalculator = nullptr;
    }
    formSiTCP = new FormSiTCP(this);
    AddWidget(vLayout, formSiTCP);
}

void MainWindow::on_actionConfigDPU_triggered()
{
    if (formSiTCP != nullptr)
    {
        delete formSiTCP;
        formSiTCP = nullptr;
    }
    if (formTMVA != nullptr)
    {
        delete formTMVA;
        formTMVA = nullptr;
    }
    if (formDataAnalysis != nullptr)
    {
        delete formDataAnalysis;
        formDataAnalysis = nullptr;
    }
    if (formVisualization != nullptr)
    {
        delete formVisualization;
        formVisualization = nullptr;
    }
    if (formHVCalculator != nullptr)
    {
        delete formHVCalculator;
        formHVCalculator = nullptr;
    }
    formCfgDPU = new FormCfgDPU(this);
    AddWidget(vLayout, formCfgDPU);
}

void MainWindow::on_actionDataAnalysis_triggered()
{
    if (formSiTCP != nullptr)
    {
        delete formSiTCP;
        formSiTCP = nullptr;
    }
    if (formCfgDPU != nullptr)
    {
        delete formCfgDPU;
        formCfgDPU = nullptr;
    }
    if (formTMVA != nullptr)
    {
        delete formTMVA;
        formTMVA = nullptr;
    }
    if (formVisualization != nullptr)
    {
        delete formVisualization;
        formVisualization = nullptr;
    }
    if (formHVCalculator != nullptr)
    {
        delete formHVCalculator;
        formHVCalculator = nullptr;
    }
    formDataAnalysis = new FormDataAnalysis(this);
    AddWidget(vLayout, formDataAnalysis);
}

void MainWindow::on_actionVisualization_triggered()
{
    if (formDataAnalysis != nullptr)
    {
        delete formDataAnalysis;
        formDataAnalysis = nullptr;
    }
    if (formSiTCP != nullptr)
    {
        delete formSiTCP;
        formSiTCP = nullptr;
    }
    if (formCfgDPU != nullptr)
    {
        delete formCfgDPU;
        formCfgDPU = nullptr;
    }
    if (formTMVA != nullptr)
    {
        delete formTMVA;
        formTMVA = nullptr;
    }
    if (formHVCalculator != nullptr)
    {
        delete formHVCalculator;
        formHVCalculator = nullptr;
    }
    formVisualization = new FormVisualization(this);
    AddWidget(vLayout, formVisualization);
}

void MainWindow::on_actionTMVAClassification_triggered()
{
    if (formDataAnalysis != nullptr)
    {
        delete formDataAnalysis;
        formDataAnalysis = nullptr;
    }
    if (formSiTCP != nullptr)
    {
        delete formSiTCP;
        formSiTCP = nullptr;
    }
    if (formCfgDPU != nullptr)
    {
        delete formCfgDPU;
        formCfgDPU = nullptr;
    }
    if (formVisualization != nullptr)
    {
        delete formVisualization;
        formVisualization = nullptr;
    }
    if (formHVCalculator != nullptr)
    {
        delete formHVCalculator;
        formHVCalculator = nullptr;
    }
    formTMVA = new FormTMVA(this);
    AddWidget(vLayout, formTMVA);
}

void MainWindow::on_action_HV_Calculator_triggered()
{
    if (formTMVA != nullptr)
    {
        delete formTMVA;
        formTMVA = nullptr;
    }
    if (formDataAnalysis != nullptr)
    {
        delete formDataAnalysis;
        formDataAnalysis = nullptr;
    }
    if (formSiTCP != nullptr)
    {
        delete formSiTCP;
        formSiTCP = nullptr;
    }
    if (formCfgDPU != nullptr)
    {
        delete formCfgDPU;
        formCfgDPU = nullptr;
    }
    if (formVisualization != nullptr)
    {
        delete formVisualization;
        formVisualization = nullptr;
    }
    formHVCalculator = new FormHVCalculator(this);
    AddWidget(vLayout, formHVCalculator);
}

void MainWindow::AddWidget(QVBoxLayout *&layout, QWidget *widget)
{
    if (!layout)
    {
        // 替换 centralwidget 的 layout（仅首次执行）
        layout = new QVBoxLayout();
        QLayout *oldLayout = ui->centralwidget->layout();
        if (oldLayout)
        {
            QLayoutItem *item;
            while ((item = oldLayout->takeAt(0)) != nullptr)
            {
                if (QWidget *w = item->widget())
                {
                    w->deleteLater();
                }
                delete item;
            }
            delete oldLayout;
        }
        ui->centralwidget->setLayout(layout);
    }
    if (layout && widget)
    {
        QLayoutItem *item;
        while ((item = layout->takeAt(0)) != nullptr)
        {
            if (item->widget())
            {
                item->widget()->deleteLater();
            }
            delete item;
        }
    }
    layout->addWidget(widget);
}
