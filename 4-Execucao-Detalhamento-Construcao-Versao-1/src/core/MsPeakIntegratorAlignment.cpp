// Integracao de um pico e alinhamento de tempo (global e por grupo de
// ions) de MsPeakIntegrator. Separado de MsPeakIntegrator.cpp so por
// tamanho de arquivo (convencoes do projeto: ~150 linhas).
#include "MsPeakIntegrator.h"

#include "SignalMath.h"

#include <algorithm>
#include <cmath>

std::optional<PeakFit> MsPeakIntegrator::integratePeak(const QVector<double> &t, const QVector<double> &y, double pos,
    double left, double right, double tolerance, bool doublet)
{
    const int n = y.size();
    const double dt = SignalMath::medianStep(t);
    int p = -1;
    for (int j = 1; j < n - 1; ++j) {
        if (t.at(j) > pos - tolerance && t.at(j) < pos + tolerance && y.at(j) >= y.at(j - 1) && y.at(j) > y.at(j + 1)
            && (p < 0 || std::abs(t.at(j) - pos) < std::abs(t.at(p) - pos)))
            p = j;
    }
    if (p < 0)
        return std::nullopt;
    const double ref = doublet ? pos : t.at(p);  // dupleto: janela em torno da posicao prevista
    const int a = std::max(SignalMath::searchSorted(t, ref - left - dt), 0);
    const int b = std::min(SignalMath::searchSorted(t, ref + right + dt), n - 1);
    int e = p, d = p;
    while (e > a && y.at(e - 1) <= y.at(e))
        --e;
    while (d < b && y.at(d + 1) <= y.at(d))
        ++d;
    if (doublet) {
        // Vale raso ate o topo vizinho (acima de metade do menor dos dois
        // picos): a integracao segue ate o proximo vale verdadeiro.
        const double base = std::min(y.at(e), y.at(d));
        for (int step : {1, -1}) {
            const int lim = step == 1 ? b : a;
            int i = step == 1 ? d : e;
            while (true) {
                int j = i;
                while ((j + step - lim) * step <= 0 && y.at(j + step) >= y.at(j))
                    j += step;
                if (j == i)
                    break;
                int k = j;
                while ((k + step - lim) * step <= 0 && y.at(k + step) <= y.at(k))
                    k += step;
                if (y.at(i) - base > 0.5 * std::min(y.at(p) - base, y.at(j) - base))
                    i = k;
                else
                    break;
            }
            (step == 1 ? d : e) = i;
        }
    }
    if (d - e < 2)
        return std::nullopt;

    PeakFit fit;
    fit.start = t.at(e);
    fit.end = t.at(d);
    fit.area = SignalMath::areaAboveLine(t, y, e, d) * kAreaFactor;
    fit.height = SignalMath::heightAboveLine(t, y, e, d, p);
    fit.rt = t.at(p);
    if (p > 0 && p < n - 1) {  // topo abaixo de um ciclo: parabola pelos 3 pontos
        const double den = y.at(p - 1) - 2 * y.at(p) + y.at(p + 1);
        if (den < 0)
            fit.rt = t.at(p) + 0.5 * (y.at(p - 1) - y.at(p + 1)) / den * dt;
    }
    fit.sn = fit.height / std::max(SignalMath::noise(y), 1e-9);
    fit.expected = pos;
    return fit;
}

void MsPeakIntegrator::globalAlignment(const QVector<double> &t, const QMap<int, QVector<double>> &channels,
    const QVector<MsReferenceCompound> &compounds, double &a, double &b, double &tm)
{
    QVector<double> rts;
    for (const auto &c : compounds)
        rts.append(c.rt0);
    tm = SignalMath::median(rts);
    struct Line { double rt; const QVector<double> *y; double base; double top; };
    QVector<Line> lines;
    for (const auto &c : compounds) {
        if (!channels.contains(c.ion))
            continue;
        const QVector<double> &y = channels.constFind(c.ion).value();
        QVector<double> window;
        for (int i = 0; i < t.size(); ++i)
            if (t.at(i) > c.rt0 - 0.35 && t.at(i) < c.rt0 + 0.35)
                window.append(y.at(i));
        if (window.size() < 5)
            continue;
        const double base = SignalMath::percentile(window, 10);
        const double top = *std::max_element(window.begin(), window.end()) - base;
        if (top > 0)
            lines.append({c.rt0, &y, base, top});
    }
    double best = -1.0;
    a = b = 0.0;
    for (int ib = 0; ib < 13; ++ib) {
        const double bb = -0.003 + ib * 0.0005;
        for (int ia = 0; ia < 67; ++ia) {
            const double aa = -0.25 + ia * 0.0075;
            double score = 0.0;
            for (const Line &l : lines)
                score += (SignalMath::interp(l.rt + aa + bb * (l.rt - tm), t, *l.y) - l.base) / l.top;
            if (score > best) {
                best = score;
                a = aa;
                b = bb;
            }
        }
    }
}

double MsPeakIntegrator::groupRefinement(const QVector<double> &t, const QMap<int, QVector<double>> &channels,
    const QVector<const MsReferenceCompound *> &group, const Shift &shift)
{
    struct Line { double pos; const QVector<double> *y; double base; double top; };
    QVector<Line> lines;
    for (const MsReferenceCompound *c : group) {
        const QVector<double> &y = channels.constFind(c->ion).value();
        const double pos = shift(*c);
        QVector<double> window;
        for (int i = 0; i < t.size(); ++i)
            if (t.at(i) > pos - 0.2 && t.at(i) < pos + 0.2)
                window.append(y.at(i));
        if (window.size() < 5)
            continue;
        const double base = SignalMath::percentile(window, 10);
        const double top = *std::max_element(window.begin(), window.end()) - base;
        if (top > 0)
            lines.append({pos, &y, base, top});
    }
    if (lines.isEmpty())
        return 0.0;
    double best = -1e300, bestD = 0.0;
    for (int i = 0; i < 65; ++i) {
        const double d = -0.08 + i * 0.0025;
        double score = 0.0;
        for (const Line &l : lines)
            score += (SignalMath::interp(l.pos + d, t, *l.y) - l.base) / l.top;
        if (score > best) {
            best = score;
            bestD = d;
        }
    }
    return bestD;
}
