#include "Decomposer.h"

#include <complex>
#include <fftw3.h>

namespace fourier::dsp
{
    // God bless stack overflow
    std::vector<Wave> Decomposer::decompose(const std::vector<double>& samples, const uint32_t sampleRate)
    {
        const int N = static_cast<int>(samples.size());
        if (N == 0 || sampleRate == 0)
            return {};

        std::vector<double> x = samples;  // FFTW needs a non-const buffer
        std::vector<std::complex<double>> X(N / 2 + 1);
        auto* const plan = fftw_plan_dft_r2c_1d(N, x.data(), reinterpret_cast<fftw_complex*>(X.data()), FFTW_ESTIMATE);
        fftw_execute(plan);
        fftw_destroy_plan(plan);

        std::vector<Wave> waves;
        waves.reserve(X.size());
        for (int k = 0; k <= N / 2; ++k) {
            const bool single = (k == 0) || (2 * k == N);  // DC and Nyquist aren't doubled
            waves.push_back({.frequency = static_cast<double>(k) * sampleRate / N,
                .amplitude = std::abs(X[k]) * (single ? 1.0 : 2.0) / N,
                .phase = std::arg(X[k])});
        }

        return waves;
    }
}
