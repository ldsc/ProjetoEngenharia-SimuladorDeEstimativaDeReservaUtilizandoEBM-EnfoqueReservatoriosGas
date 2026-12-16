#include "FidPeakIntegrator.h"

#include "ProfileReference.h"
#include "SignalMath.h"

#include <QCoreApplication>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kIsRt = 27.981;

QVector<double> slice(const QVector<double> &v, int first, int last)
{
    return v.mid(first, last - first + 1);
}
}

namespace {
bool isIsoprenoid(const QString &name)
{
    return name == QLatin1String("Pr") || name == QLatin1String("Ph");
}
}

std::optional<PeakFit> FidPeakIntegrator::integratePeak(const QVector<double> &tAll, const QVector<double> &yAll,
    double rt, double tolerance, std::optional<double> left, std::optional<double> right, bool preferProminent)
{
    // Vizinhanca de +-1 min (o script suaviza so ela).
    int first = -1, last = -1;
    for (int i = 0; i < tAll.size(); ++i) {
        if (tAll.at(i) > rt - 1.0 && tAll.at(i) < rt + 1.0) {
            if (first < 0)
                first = i;
            last = i;
        }
    }
    if (first < 0 || last - first + 1 < 50)
        return std::nullopt;
    const QVector<double> t = slice(tAll, first, last), y = slice(yAll, first, last);
    const int n = t.size();
    const QVector<double> ys = SignalMath::savgol(y, 15);

    QVector<int> tops;
    for (int j = 1; j < n - 1; ++j)
        if (t.at(j) > rt - tolerance && t.at(j) < rt + tolerance && ys.at(j) >= ys.at(j - 1) && ys.at(j) > ys.at(j + 1))
            tops.append(j);
    if (tops.isEmpty())
        return std::nullopt;
    const double noise = SignalMath::noise(y);
    QVector<int> strong;
    for (int j : tops) {
        const double floor = std::min(ys.at(std::max(j - 40, 0)), ys.at(std::min(j + 40, n - 1)));
        if (ys.at(j) - floor > 3 * noise)
            strong.append(j);
    }
    if (!strong.isEmpty())
        tops = strong;
    int p = tops.first();
    for (int j : tops)
        if (std::abs(t.at(j) - rt) < std::abs(t.at(p) - rt))
            p = j;

    // O mais proximo da posicao prevista nem sempre e' o pico certo: a
    // previsao (indice de retencao entre n-alcanos, IS) erra algumas
    // centesimas de min, e uma bossa de linha de base pode ficar um fio mais
    // perto que o pico verdadeiro (caso OFOU1114: pristano de 2,5e6 a 0,037
    // min do previsto perdeu para uma bossa de 1,7e5 a 0,038 min). Se ha um
    // pico bem mais saliente na janela (>= 5x a saliencia do escolhido),
    // fica com ele. So para Pr/Ph: nos n-alcanos a janela estreita ja basta
    // e trocar de pico em sinal fraco de cauda so traria ruido.
    if (preferProminent && tops.size() > 1) {
        auto prominence = [&](int j) {
            return ys.at(j) - std::min(ys.at(std::max(j - 40, 0)), ys.at(std::min(j + 40, n - 1)));
        };
        int best = p;
        for (int j : tops)
            if (prominence(j) > prominence(best))
                best = j;
        if (best != p && prominence(best) >= 5.0 * std::max(prominence(p), 1.0))
            p = best;
    }

    int a, b;
    if (left && right) {
        a = std::max(SignalMath::searchSorted(t, t.at(p) - *left - 0.005), 0);
        b = std::min(SignalMath::searchSorted(t, t.at(p) + *right + 0.005), n - 1);
    } else {
        const int w = static_cast<int>(0.22 / SignalMath::medianStep(t));
        a = std::max(p - w, 0);
        b = std::min(p + w, n - 1);
    }
    const QVector<double> yv = SignalMath::savgol(y, 41);
    const int lo = std::max(p - 25, 0), hi = std::min(p + 26, n);
    int pv = lo;
    for (int i = lo; i < hi; ++i)
        if (yv.at(i) > yv.at(pv))
            pv = i;
    int e = pv, d = pv;
    while (e > a && yv.at(e - 1) <= yv.at(e))
        --e;
    while (d < b && yv.at(d + 1) <= yv.at(d))
        ++d;

    PeakFit fit;
    fit.rt = t.at(p);
    fit.start = t.at(e);
    fit.end = t.at(d);
    fit.area = SignalMath::areaAboveLine(t, y, e, d) * kAreaFactor;
    fit.height = SignalMath::heightAboveLine(t, y, e, d, p);
    fit.sn = fit.height / std::max(noise, 1e-9);
    fit.expected = rt;
    return fit;
}

double FidPeakIntegrator::internalStandardShift(const QVector<double> &t, const QVector<double> &y)
{
    // Nas amostras o IS e' o pico dominante e isolado entre 27,6 e 28,3 min;
    // nos oleos de referencia ele e' pequeno e colado no nC20 - ai vale o
    // maximo local mais proximo do tempo esperado.
    const QVector<double> ys = SignalMath::savgol(y, 15);
    QVector<int> idx;
    QVector<double> seg;
    for (int i = 0; i < t.size(); ++i)
        if (t.at(i) > 27.6 && t.at(i) < 28.3) {
            idx.append(i);
            seg.append(ys.at(i));
        }
    if (!idx.isEmpty()) {
        const double p5 = SignalMath::percentile(seg, 5);
        for (double &v : seg)
            v -= p5;
        const int k = static_cast<int>(std::max_element(seg.begin(), seg.end()) - seg.begin());
        double others = -1e300;
        bool hasOthers = false;
        for (int i = 0; i < seg.size(); ++i)
            if (i < std::max(k - 60, 0) || i >= k + 60) {
                others = std::max(others, seg.at(i));
                hasOthers = true;
            }
        if (hasOthers && seg.at(k) > 3 * others)
            return t.at(idx.at(k)) - kIsRt;
    }
    const auto ref = integratePeak(t, y, kIsRt, 0.06, std::nullopt, std::nullopt);
    return (ref && ref->height > 0) ? ref->rt - kIsRt : 0.0;
}

IntegrationResult FidPeakIntegrator::integrate(const Chromatogram &chromatogram)
{
    IntegrationResult result;
    const QVector<double> &t = chromatogram.time;
    const QVector<double> y = chromatogram.channels.value(Chromatogram::kFidChannel);
    if (t.size() < 100 || y.size() != t.size()) {
        result.warnings << QCoreApplication::translate("FidPeakIntegrator", "Cromatograma FID vazio ou corrompido.");
        return result;
    }
    result.retentionShift = internalStandardShift(t, y);
    const QVector<double> dominant = dominantPeakTimes(t, y);
    const SeriesAlignment series = alkaneSeriesAlignment(dominant);
    // Discordancia entre a reta da serie e o IS nas pontas da corrida
    // (nC12 ~ 13 min, nC35 ~ 46 min); abaixo de 0,05 min o IS ja' acerta.
    const double disagreement = std::max(std::abs(series.offset - 15.0 * series.slope - result.retentionShift),
        std::abs(series.offset + 18.0 * series.slope - result.retentionShift));
    const bool realign = series.matches >= kMinSeriesMatches && disagreement > 0.05
        && series.matches >= alkaneMatches(dominant, result.retentionShift, 0.0) + kMinGain;
    if (realign) {
        result.retentionShift = series.offset + series.slope * (kIsRt - 28.0);
        result.warnings << QCoreApplication::translate("FidPeakIntegrator",
            "tempos de retenção deslocados %1 min (escala %2%) e não explicados pelo padrão interno - possível "
            "troca ou corte de coluna; picos identificados pela série de n-alcanos (%3 casados) - conferir")
                               .arg(series.offset, 0, 'f', 2)
                               .arg(series.slope * 100, 0, 'f', 1)
                               .arg(series.matches);
    }

    // n-Alcanos primeiro: no realinhamento, Pr/Ph/IS dependem deles.
    const QVector<FidReferencePeak> &refs = ProfileReference::fidPeaks();
    QVector<std::optional<PeakFit>> fits(refs.size());
    QMap<double, double> observed;  // t_ref -> t medido
    for (int i = 0; i < refs.size(); ++i) {
        const FidReferencePeak &ref = refs.at(i);
        if (realign && !ref.name.startsWith(QLatin1String("nC")))
            continue;
        const double pos = realign ? ref.rt + series.offset + series.slope * (ref.rt - 28.0) : ref.rt + result.retentionShift;
        fits[i] = integratePeak(t, y, pos, 0.08, ref.left, ref.right, isIsoprenoid(ref.name));
        if (fits[i] && fits[i]->sn >= kMinSignalToNoise && std::abs(fits[i]->rt - pos) < 0.05)
            observed.insert(ref.rt, fits[i]->rt);
    }
    for (int i = 0; realign && i < refs.size(); ++i) {
        const FidReferencePeak &ref = refs.at(i);
        if (ref.name.startsWith(QLatin1String("nC")))
            continue;
        double pos = retentionIndexPosition(ref.rt, observed);
        if (pos < 0)
            pos = ref.rt + series.offset + series.slope * (ref.rt - 28.0);
        fits[i] = integratePeak(t, y, pos, 0.04, ref.left, ref.right, isIsoprenoid(ref.name));
    }

    for (int i = 0; i < refs.size(); ++i) {
        const FidReferencePeak &ref = refs.at(i);
        const auto &fit = fits.at(i);
        IntegratedCompound compound;
        compound.name = compound.storedName = ref.name;
        compound.family = ProfileReference::fidFamily(ref.name);
        if (fit) {
            compound.peak = *fit;
            compound.hasPeak = true;
        }
        const bool contaminant = ref.name == QLatin1String("nC10");
        if (fit && fit->sn >= kMinSignalToNoise && !contaminant) {
            compound.status = IntegratedCompound::Quantified;
        } else {
            compound.status = IntegratedCompound::NotDetected;
            compound.note = contaminant ? QStringLiteral("contaminante do solvente")
                                        : QStringLiteral("S/N %1 < 10").arg(fit ? fit->sn : 0.0, 0, 'f', 0);
        }
        result.compounds.append(compound);
    }
    addEnvelope(t, y, result);
    return result;
}
