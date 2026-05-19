#ifndef TRAIN_H
#define TRAIN_H

#include "TH1F.h"

class Train
{
public:
    Train();
    ~Train();

    long double CalculatePDF(double x, TH1F* hist, int cut = 10);
};

#endif // TRAIN_H
