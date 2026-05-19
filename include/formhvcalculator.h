#ifndef FORMHVCALCULATOR_H
#define FORMHVCALCULATOR_H

#include <QWidget>
#include <QSettings>

namespace Ui {
class FormHVCalculator;
}

struct HVCalculator
{
    double Ea_Ed;
    double Ea;
    double Vm;
    double Vfc;
    double Va;
    double La;
    double Lfc;
    double Ld;
};

class FormHVCalculator : public QWidget
{
    Q_OBJECT

public:
    explicit FormHVCalculator(QWidget *parent = nullptr);
    ~FormHVCalculator();

    void calculateHV();
    void calculatePmt();
    void calculateMF();
    void calculateFM();

private slots:
    void on_doubleSpinBoxEa_Ed_editingFinished();
    void on_doubleSpinBoxEa_editingFinished();
    void on_doubleSpinBoxVm_editingFinished();
    void on_doubleSpinBoxVfc_editingFinished();
    void on_doubleSpinBoxVa_editingFinished();
    void on_doubleSpinBoxLa_editingFinished();
    void on_doubleSpinBoxLfc_editingFinished();
    void on_doubleSpinBoxLd_editingFinished();

private:
    Ui::FormHVCalculator *ui;
    QSettings* settings;
    HVCalculator hvCalculator;
};

#endif // FORMHVCALCULATOR_H
