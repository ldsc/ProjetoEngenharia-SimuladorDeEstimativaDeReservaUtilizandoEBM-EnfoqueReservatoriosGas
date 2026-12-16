// Alinhamento pela serie de n-alcanos e indice de retencao de
// FidPeakIntegrator. Separado de FidPeakIntegrator.cpp so por tamanho de
// arquivo (convencoes do projeto: ~150 linhas).
//
// Por que: troca ou corte de coluna (e mudanca de fluxo) desloca todos os
// tempos - nas corridas de 2014 do LabGeo, +0,3 a +0,5 min. O IS e'
// procurado so entre 27,6 e 28,3 min; fora disso o programa pegava outro
// pico como IS e todos os picos saiam trocados (crus classificados como
// combustivel). Aqui a serie de n-alcanos - o "padrao" que todo oleo traz -
// e' casada com a tabela de referencia por uma reta t = t_ref + a +
// b (t_ref - 28) (deslocamento + escala, o que a troca de coluna muda), e
// Pr, Ph e IS saem do indice de retencao (Kovats linear) entre os
// n-alcanos vizinhos medidos na propria corrida.
#include "FidPeakIntegrator.h"

#include "ProfileReference.h"
#include "SignalMath.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double kPivot = 28.0;
constexpr double kMatchTolerance = 0.03;  // topo dominante a +-0,03 min do previsto
constexpr double kDominanceWindow = 0.25;

bool isSeriesAlkane(const FidReferencePeak &ref)
{
    // nC12-nC35: os de antes saem com o solvente ou evaporam; os de depois
    // somem na linha de base de muitos oleos.
    if (!ref.name.startsWith(QLatin1String("nC")))
        return false;
    const int carbons = QStringView(ref.name).mid(2).toInt();
    return carbons >= 12 && carbons <= 35;
}

const QVector<double> &seriesTimes()
{
    static const QVector<double> kTimes = [] {
        QVector<double> times;
        for (const FidReferencePeak &ref : ProfileReference::fidPeaks())
            if (isSeriesAlkane(ref))
                times.append(ref.rt);
        return times;
    }();
    return kTimes;
}
}

QVector<double> FidPeakIntegrator::dominantPeakTimes(const QVector<double> &t, const QVector<double> &y)
{
    // Topos do sinal suavizado que sao o maximo de +-0,25 min e sobem acima
    // de 5x o ruido: nos oleos, sao basicamente os n-alcanos.
    const QVector<double> ys = SignalMath::savgol(y, 15);
    const double noise = SignalMath::noise(y);
    const int w = std::max(1, static_cast<int>(kDominanceWindow / SignalMath::medianStep(t)));
    QVector<double> times;
    for (int i = 1; i < ys.size() - 1; ++i) {
        if (t.at(i) < 10.0 || t.at(i) > 50.0 || ys.at(i) < ys.at(i - 1) || ys.at(i) <= ys.at(i + 1))
            continue;
        const int lo = std::max(i - w, 0), hi = std::min(i + w, static_cast<int>(ys.size()) - 1);
        bool top = true;
        double floor = ys.at(i);
        for (int j = lo; j <= hi && top; ++j) {
            top = j == i || ys.at(j) < ys.at(i);
            floor = std::min(floor, ys.at(j));
        }
        if (top && ys.at(i) - floor > 5 * noise)
            times.append(t.at(i));
    }
    return times;
}

int FidPeakIntegrator::alkaneMatches(const QVector<double> &dominant, double offset, double slope)
{
    int matches = 0;
    for (double rt : seriesTimes()) {
        const double pos = rt + offset + slope * (rt - kPivot);
        const auto it = std::lower_bound(dominant.begin(), dominant.end(), pos - kMatchTolerance);
        if (it != dominant.end() && *it <= pos + kMatchTolerance)
            ++matches;
    }
    return matches;
}

FidPeakIntegrator::SeriesAlignment FidPeakIntegrator::alkaneSeriesAlignment(const QVector<double> &dominant)
{
    // Busca exaustiva: deslocamento de -2 a +2 min, escala de -1,5% a
    // +1,5%; empate fica com o menor deslocamento. A escala fica curta de
    // proposito: o espacamento entre os n-alcanos cai quase em linha reta
    // ao longo da corrida, entao escala de -4% + deslocamento de 1,8 min
    // casa a serie inteira deslocada de UM CARBONO (nC14 no lugar do nC15)
    // - visto nas corridas OFJL..21 (Eliane/Ocimar).
    SeriesAlignment best;
    for (int ib = -6; ib <= 6; ++ib) {
        const double slope = ib * 0.0025;
        for (int ia = -200; ia <= 200; ++ia) {
            const double offset = ia * 0.01;
            const int m = alkaneMatches(dominant, offset, slope);
            if (m > best.matches
                || (m == best.matches && std::abs(offset) + std::abs(slope) < std::abs(best.offset) + std::abs(best.slope))) {
                best.offset = offset;
                best.slope = slope;
                best.matches = m;
            }
        }
    }
    return best;
}

double FidPeakIntegrator::retentionIndexPosition(double refRt, const QMap<double, double> &observedAlkanes)
{
    // Kovats linear: a fracao do intervalo entre os n-alcanos vizinhos na
    // referencia e' mantida na corrida. observedAlkanes: t_ref -> t medido.
    auto after = observedAlkanes.lowerBound(refRt);
    if (after == observedAlkanes.end() || after == observedAlkanes.begin())
        return -1.0;
    auto before = std::prev(after);
    const double fraction = (refRt - before.key()) / (after.key() - before.key());
    return before.value() + fraction * (after.value() - before.value());
}
