#include "MsPeakIntegrator.h"

#include "SignalMath.h"

#include <QCoreApplication>

#include <algorithm>
#include <cmath>

namespace {
// Regiao do cromatograma com refinamento proprio (a reta global e'
// ajustada sobretudo nos hopanos e esteranos).
const QVector<QVector<int>> &ionGroups(const QString &fraction)
{
    static const QVector<QVector<int>> kF1 = {{85, 183}, {191}, {217, 259}};
    static const QVector<QVector<int>> kF2 = {{178, 192, 198}, {231}, {191}};
    return fraction == QLatin1String("F2") ? kF2 : kF1;
}

bool isDoublet(const QString &name)
{
    return name == QLatin1String("Tr25") || name == QLatin1String("Tr26") || name == QLatin1String("TPPs");
}

int nearestIndex(const QVector<double> &t, double x)
{
    int best = 0;
    for (int i = 1; i < t.size(); ++i)
        if (std::abs(t.at(i) - x) < std::abs(t.at(best) - x))
            best = i;
    return best;
}
}

IntegrationResult MsPeakIntegrator::integrate(const Chromatogram &chromatogram)
{
    IntegrationResult result;
    const QVector<double> &t = chromatogram.time;
    const auto &ch = chromatogram.channels;
    const QVector<MsReferenceCompound> comps = ProfileReference::msCompounds(chromatogram.fraction);
    const int n = comps.size();
    if (t.size() < 20 || comps.isEmpty()) {
        result.warnings << QCoreApplication::translate("MsPeakIntegrator", "Cromatograma de massas vazio ou corrompido.");
        return result;
    }

    double a = 0, b = 0, tm = 0;
    globalAlignment(t, ch, comps, a, b, tm);
    result.retentionShift = a;
    const Shift global = [=](const MsReferenceCompound &c) { return c.rt + a + b * (c.rt0 - tm); };
    QVector<double> pos0(n);
    for (int i = 0; i < n; ++i)
        pos0[i] = global(comps.at(i));
    for (const QVector<int> &ions : ionGroups(chromatogram.fraction)) {
        QVector<const MsReferenceCompound *> group;
        for (const auto &c : comps)
            if (ions.contains(c.ion) && ch.contains(c.ion))
                group.append(&c);
        const double extra = group.isEmpty() ? 0.0 : groupRefinement(t, ch, group, global);
        for (int i = 0; i < n; ++i)
            if (ions.contains(comps.at(i).ion) && ch.contains(comps.at(i).ion))
                pos0[i] += extra;
    }

    QVector<double> posf = pos0;
    QVector<std::optional<PeakFit>> peaks(n);
    auto fit = [&](int i, double pos, double tol) {
        const auto &c = comps.at(i);
        return integratePeak(t, ch.constFind(c.ion).value(), pos, c.left, c.right, tol, isDoublet(c.name));
    };
    for (int i = 0; i < n; ++i)
        if (ch.contains(comps.at(i).ion))
            peaks[i] = fit(i, pos0.at(i), kTolerance);

    // 2a passada: erro dos picos-ancora interpolado no tempo de cada composto.
    for (int round = 0; round < 6; ++round) {
        struct Anchor { double rt; double err; int ion; double sn; };
        QVector<Anchor> anchors;
        for (int i = 0; i < n; ++i)
            if (peaks.at(i) && peaks.at(i)->sn >= 20 && comps.at(i).ion != 183)
                anchors.append({comps.at(i).rt, peaks.at(i)->rt - pos0.at(i), comps.at(i).ion, peaks.at(i)->sn});
        if (anchors.size() < 3)
            break;
        bool changed = false;
        for (int i = 0; i < n; ++i) {
            const auto &c = comps.at(i);
            if (!ch.contains(c.ion))
                continue;
            QVector<Anchor> same;
            for (const Anchor &an : anchors)
                if (an.ion == c.ion)
                    same.append(an);
            double corr;
            if (same.size() >= 2) {
                std::stable_sort(same.begin(), same.end(), [](const Anchor &x, const Anchor &y) { return x.rt < y.rt; });
                QVector<double> xs, ys;
                for (const Anchor &an : same) {
                    xs.append(an.rt);
                    ys.append(an.err);
                }
                corr = SignalMath::interp(c.rt, xs, ys);
            } else {
                QVector<double> near;
                for (const Anchor &an : anchors)
                    if (std::abs(an.rt - c.rt) <= 2.5 && an.sn >= 50)
                        near.append(an.err);
                if (near.size() < 2)
                    continue;
                corr = SignalMath::median(near);
            }
            const double next = pos0.at(i) + corr;
            if (std::abs(next - posf.at(i)) < 0.004 && peaks.at(i))
                continue;
            const auto pk = fit(i, next, kTolerance);
            const auto before = peaks.at(i);
            posf[i] = next;
            peaks[i] = pk;
            if (bool(before) != bool(pk) || (pk && before && std::abs(pk->rt - before->rt) > 1e-6))
                changed = true;
        }
        if (!changed)
            break;
    }

    if (chromatogram.fraction == QLatin1String("F1"))
        checkAlkaneOrder(comps, peaks, result.warnings);

    // Pr/Ph no m/z 183 ancorados no nC18 (m/z 85): Pr = nC18 - 1,008 min,
    // Ph = nC18 + 0,112 min (medidos no C6P1); tolerancia de 1 ciclo.
    QHash<int, bool> isoprenoid;
    if (chromatogram.fraction == QLatin1String("F1") && ch.contains(183) && ch.contains(85)) {
        auto indexOf = [&](const QString &name) {
            for (int i = 0; i < n; ++i)
                if (comps.at(i).name == name)
                    return i;
            return -1;
        };
        const int i18 = indexOf(QStringLiteral("nC18"));
        if (i18 >= 0 && peaks.at(i18) && peaks.at(i18)->sn >= kMinSignalToNoise)
            for (int i = 0; i < n; ++i)
                if (comps.at(i).ion == 183)
                    peaks[i] = fit(i, peaks.at(i18)->rt
                        + (comps.at(i).name.startsWith(QLatin1String("Pr")) ? -1.008 : 0.112), 0.04);
        QVector<double> alkanes;
        for (const QString &name : {QStringLiteral("nC16"), QStringLiteral("nC18"), QStringLiteral("nC19")}) {
            const int i = indexOf(name);
            if (i >= 0 && peaks.at(i) && peaks.at(i)->sn >= kMinSignalToNoise) {
                const int k = nearestIndex(t, peaks.at(i)->rt);
                alkanes.append(ch[183].at(k) / ch[85].at(k));
            }
        }
        for (int i = 0; i < n; ++i)
            if (comps.at(i).ion == 183 && peaks.at(i)) {
                const int k = nearestIndex(t, peaks.at(i)->rt);
                const double ratio = ch[183].at(k) / std::max(ch[85].at(k), 1e-9);
                isoprenoid[i] = alkanes.isEmpty() || ratio >= 3.0 * SignalMath::median(alkanes);
            }
    }

    resolveCollisions(comps, peaks, posf, result.warnings);

    for (int i = 0; i < n; ++i) {
        const auto &c = comps.at(i);
        std::optional<PeakFit> wide;
        if (ch.contains(c.ion)) {
            // Pico real so um pouco alem da tolerancia (ex.: H30 a 0,09 min):
            // aceito se grande e obvio e nao for de outro composto do ion.
            const auto candidate = fit(i, posf.at(i), 2 * kTolerance);
            bool neighbour = false;
            for (int j = 0; candidate && j < n; ++j)
                if (j != i && comps.at(j).ion == c.ion && peaks.at(j) && std::abs(peaks.at(j)->rt - candidate->rt) < 0.02)
                    neighbour = true;
            if (candidate && candidate->sn >= 50 && !neighbour)
                wide = candidate;
        }
        // O teste de assinatura de isoprenoide nunca chegou a valer no
        // artigo (numpy.bool_ comparado com "is False", achado no porte,
        // 03/10/2026). Ligado, ele derrubaria Pr/Ph do 183 em 27 amostras,
        // inclusive nos oleos de referencia - o limiar de 3x nao separa
        // isoprenoide de n-alcano. Saiu tambem do script; aqui so vira aviso.
        if (isoprenoid.contains(i) && !isoprenoid.value(i))
            result.warnings << QStringLiteral("%1: razão 183/85 parecida com a dos n-alcanos (pode ser n-alcano)")
                                   .arg(c.name);
        const std::optional<bool> iso = std::nullopt;
        result.compounds.append(classify(c, peaks.at(i), wide, iso));
    }
    return result;
}
