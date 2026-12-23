#ifndef GAUSSIANFILTER_H_
#define GAUSSIANFILTER_H_

namespace SynesthesiaCore
{
    void CreateGaussianFilter(float fKernel[], const unsigned int size, const float stdDev = 1.f);
}

#endif // GAUSSIANFILTER_H_