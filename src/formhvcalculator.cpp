#include "formhvcalculator.h"
#include "../ui/ui_formhvcalculator.h"

FormHVCalculator::FormHVCalculator(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::FormHVCalculator)
{
    //ui->setupUi(this);
    hvCalculator.Ea_Ed = 240;
    hvCalculator.Ea = 380;
    hvCalculator.Vm = .0;
    hvCalculator.Vfc = .0;
    hvCalculator.Va = .0;
    hvCalculator.La = 0.1;
    hvCalculator.Lfc = 51;
    hvCalculator.Ld = 53;
    ui->setupUi(this);
    settings = new QSettings("settings.ini", QSettings::IniFormat);
    settings->beginGroup("HVCalculator");
    hvCalculator.Ea_Ed = settings->value("Ea_Ed", hvCalculator.Ea_Ed).toDouble();
    hvCalculator.Ea = settings->value("Ea", hvCalculator.Ea).toDouble();
    hvCalculator.Vm = settings->value("Vm", hvCalculator.Vm).toDouble();
    hvCalculator.Vfc = settings->value("Vfc", hvCalculator.Vfc).toDouble();
    hvCalculator.Va = settings->value("Va", hvCalculator.Va).toDouble();
    hvCalculator.La = settings->value("La", hvCalculator.La).toDouble();
    hvCalculator.Lfc = settings->value("Lfc", hvCalculator.Lfc).toDouble();
    hvCalculator.Ld = settings->value("Ld", hvCalculator.Ld).toDouble();
    settings->endGroup();
    ui->doubleSpinBoxEa_Ed->setValue(hvCalculator.Ea_Ed);
    ui->doubleSpinBoxEa->setValue(hvCalculator.Ea);
    ui->doubleSpinBoxVm->setValue(hvCalculator.Vm);
    ui->doubleSpinBoxVfc->setValue(hvCalculator.Vfc);
    ui->doubleSpinBoxVa->setValue(hvCalculator.Va);
    ui->doubleSpinBoxLa->setValue(hvCalculator.La);
    ui->doubleSpinBoxLfc->setValue(hvCalculator.Lfc);
    ui->doubleSpinBoxLd->setValue(hvCalculator.Ld);
}

FormHVCalculator::~FormHVCalculator()
{
    delete ui;
}

void FormHVCalculator::calculateHV()
{
    hvCalculator.Vm = hvCalculator.Ea / hvCalculator.La * hvCalculator.Ld / hvCalculator.Ea_Ed;
    hvCalculator.Vfc = hvCalculator.Ea / hvCalculator.La * hvCalculator.Lfc / hvCalculator.Ea_Ed;
    hvCalculator.Va = hvCalculator.Ea * (1 + 1 / hvCalculator.La * hvCalculator.Ld / hvCalculator.Ea_Ed);
    ui->doubleSpinBoxVm->setValue(hvCalculator.Vm);
    ui->doubleSpinBoxVfc->setValue(hvCalculator.Vfc);
    ui->doubleSpinBoxVa->setValue(hvCalculator.Va);
}

void FormHVCalculator::calculatePmt()
{
    hvCalculator.Ea_Ed = (hvCalculator.Va - hvCalculator.Vm) / hvCalculator.La * hvCalculator.Lfc / hvCalculator.Vfc;
    hvCalculator.Ea = hvCalculator.Va - hvCalculator.Vm;
    ui->doubleSpinBoxEa_Ed->setValue(hvCalculator.Ea_Ed);
    ui->doubleSpinBoxEa->setValue(hvCalculator.Ea);
}

void FormHVCalculator::calculateMF()
{
    hvCalculator.Vm = hvCalculator.Vfc / hvCalculator.Lfc * hvCalculator.Ld;
    ui->doubleSpinBoxVm->setValue(hvCalculator.Vm);
}

void FormHVCalculator::calculateFM()
{
    hvCalculator.Vfc = hvCalculator.Vm / hvCalculator.Ld * hvCalculator.Lfc;
    ui->doubleSpinBoxVfc->setValue(hvCalculator.Vfc);
}

void FormHVCalculator::on_doubleSpinBoxEa_Ed_editingFinished()
{
    hvCalculator.Ea_Ed = ui->doubleSpinBoxEa_Ed->value();
    calculateHV();
    settings->setValue("HVCalculator/Ea_Ed", hvCalculator.Ea_Ed);
}

void FormHVCalculator::on_doubleSpinBoxEa_editingFinished()
{
    hvCalculator.Ea = ui->doubleSpinBoxEa->value();
    calculateHV();
    settings->setValue("HVCalculator/Ea", hvCalculator.Ea);
}

void FormHVCalculator::on_doubleSpinBoxVm_editingFinished()
{
    hvCalculator.Vm = ui->doubleSpinBoxVm->value();
    calculateFM();
    calculatePmt();
    settings->setValue("HVCalculator/Vm", hvCalculator.Vm);
}

void FormHVCalculator::on_doubleSpinBoxVfc_editingFinished()
{
    hvCalculator.Vfc = ui->doubleSpinBoxVfc->value();
    calculateMF();
    calculatePmt();
    settings->setValue("HVCalculator/Vfc", hvCalculator.Vfc);
}

void FormHVCalculator::on_doubleSpinBoxVa_editingFinished()
{
    hvCalculator.Va = ui->doubleSpinBoxVa->value();
    calculatePmt();
    settings->setValue("HVCalculator/Va", hvCalculator.Va);
}

void FormHVCalculator::on_doubleSpinBoxLa_editingFinished()
{
    hvCalculator.La = ui->doubleSpinBoxLa->value();
    calculateHV();
    settings->setValue("HVCalculator/La", hvCalculator.La);
}

void FormHVCalculator::on_doubleSpinBoxLfc_editingFinished()
{
    hvCalculator.Lfc = ui->doubleSpinBoxLfc->value();
    calculateHV();
    settings->setValue("HVCalculator/Lfc", hvCalculator.Lfc);
}

void FormHVCalculator::on_doubleSpinBoxLd_editingFinished()
{
    hvCalculator.Ld = ui->doubleSpinBoxLd->value();
    calculateHV();
    settings->setValue("HVCalculator/Ld", hvCalculator.Ld);
}