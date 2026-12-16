// Area total, resolvidos (RES) e UCM do GC-FID, e a deriva de linha de
// base - de FidPeakIntegrator. Separado de FidPeakIntegrator.cpp so por
// tamanho de arquivo (convencoes do projeto: ~150 linhas).
#include "FidPeakIntegrator.h"

#include "SignalMath.h"

#include <algorithm>

namespace {
constexpr double kWindowStart = 10.0;  // janela da area total (Igor, 19/09/2026)
constexpr double kWindowEnd = 60.0;

IntegratedCompound envelopeEntry(const QString &name, double area)
{
    IntegratedCompound compound;
    compound.name = compound.storedName = name;
    compound.family = QStringLiteral("UCM e resolvidos (FID)");
    compound.status = IntegratedCompound::Quantified;
    compound.hasPeak = true;
    compound.peak.area = area;
    compound.peak.start = kWindowStart;
    compound.peak.end = kWindowEnd;
    return compound;
}
}

void FidPeakIntegrator::addEnvelope(const QVector<double> &t, const QVector<double> &y, IntegrationResult &result)
{
    QVector<double> tt, yy;
    for (int i = 0; i < t.size(); ++i)
        if (t.at(i) >= kWindowStart && t.at(i) <= kWindowEnd) {
            tt.append(t.at(i));
            yy.append(y.at(i));
        }
    if (tt.size() < 10)
        return;
    const double zero = SignalMath::percentile(y, 0.5);
    double total = 0.0;
    for (int i = 1; i < tt.size(); ++i)
        total += 0.5 * ((yy.at(i - 1) - zero) + (yy.at(i) - zero)) * (tt.at(i) - tt.at(i - 1)) * 60.0;
    total *= kAreaFactor;

    // "Corcova" da UCM: abertura morfologica + media movel de 0,5 min,
    // limitada ao proprio sinal (grey_opening/uniform_filter1d do script).
    const int size = static_cast<int>(0.5 / SignalMath::medianStep(tt)) | 1;
    const QVector<double> hump = SignalMath::uniformFilter(SignalMath::greyOpening(yy, size), size);
    double resolved = 0.0;
    for (int i = 1; i < tt.size(); ++i) {
        const double a = yy.at(i - 1) - std::min(hump.at(i - 1), yy.at(i - 1));
        const double b = yy.at(i) - std::min(hump.at(i), yy.at(i));
        resolved += 0.5 * (a + b) * (tt.at(i) - tt.at(i - 1)) * 60.0;
    }
    resolved *= kAreaFactor;

    result.compounds.append(envelopeEntry(QStringLiteral("Área total (UCM+RES)"), total));
    result.compounds.append(envelopeEntry(QStringLiteral("RES"), resolved));
    result.compounds.append(envelopeEntry(QStringLiteral("UCM"), total - resolved));
}

double FidPeakIntegrator::baselineDrift(const Chromatogram &chromatogram)
{
    const QVector<double> &t = chromatogram.time;
    const QVector<double> y = chromatogram.channels.value(Chromatogram::kFidChannel);
    QVector<double> early, late;
    for (int i = 0; i < t.size() && i < y.size(); ++i) {
        if (t.at(i) > 6 && t.at(i) < 10)
            early.append(y.at(i));
        if (t.at(i) > 57 && t.at(i) < 62)
            late.append(y.at(i));
    }
    if (early.isEmpty() || late.isEmpty())
        return 0.0;
    const double offset = SignalMath::median(early);
    double peak = 1e-9;
    for (int i = 0; i < t.size() && i < y.size(); ++i)
        if (t.at(i) > 6 && t.at(i) < 62)
            peak = std::max(peak, y.at(i) - offset);
    return (SignalMath::median(late) - offset) / peak;
}
