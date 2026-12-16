#ifndef FIGUREAXIS_H
#define FIGUREAXIS_H

#include <QString>
#include <QVector>

#include <algorithm>
#include <cmath>

// Eixo numerico (linear ou log10) dos paineis de FigureRenderer - so
// cabecalho, uso interno da renderizacao.
struct FigureAxis
{
    double min = 0.0, max = 1.0;
    bool log = false;

    // Faixa a partir dos valores (finitos; > 0 no log) com folga de 8%.
    static FigureAxis fromValues(QVector<double> values, bool log)
    {
        FigureAxis axis;
        axis.log = log;
        values.erase(std::remove_if(values.begin(), values.end(),
                         [log](double v) { return !std::isfinite(v) || (log && v <= 0); }),
            values.end());
        if (values.isEmpty())
            return axis.log ? FigureAxis{0.1, 10, true} : axis;
        double lo = *std::min_element(values.begin(), values.end());
        double hi = *std::max_element(values.begin(), values.end());
        if (log) {
            lo = std::log10(lo);
            hi = std::log10(hi);
        }
        if (hi - lo < 1e-12) {
            lo -= 0.5;
            hi += 0.5;
        }
        const double pad = 0.08 * (hi - lo);
        lo -= pad;
        hi += pad;
        axis.min = log ? std::pow(10.0, lo) : lo;
        axis.max = log ? std::pow(10.0, hi) : hi;
        return axis;
    }

    double fraction(double v) const
    {
        if (log)
            return (std::log10(std::max(v, 1e-300)) - std::log10(min)) / (std::log10(max) - std::log10(min));
        return (v - min) / (max - min);
    }

    bool contains(double v) const { return std::isfinite(v) && v >= min - 1e-12 && v <= max + 1e-12 && (!log || v > 0); }

    QVector<double> ticks() const
    {
        QVector<double> t;
        if (log) {
            const int a = static_cast<int>(std::floor(std::log10(min))), b = static_cast<int>(std::ceil(std::log10(max)));
            const bool fine = b - a <= 2;
            for (int k = a; k <= b; ++k)
                for (double m : fine ? QVector<double>{1, 2, 5} : QVector<double>{1}) {
                    const double v = m * std::pow(10.0, k);
                    if (v >= min && v <= max)
                        t.append(v);
                }
            return t;
        }
        const double raw = (max - min) / 5.0;
        const double mag = std::pow(10.0, std::floor(std::log10(raw)));
        const double norm = raw / mag;
        const double step = (norm < 1.5 ? 1 : norm < 3 ? 2 : norm < 7 ? 5 : 10) * mag;
        for (double v = std::ceil(min / step) * step; v <= max + step * 1e-9; v += step)
            t.append(std::abs(v) < step * 1e-9 ? 0.0 : v);
        return t;
    }

    static QString label(double v) { return QString::number(v, 'g', 3); }
};

#endif // FIGUREAXIS_H
