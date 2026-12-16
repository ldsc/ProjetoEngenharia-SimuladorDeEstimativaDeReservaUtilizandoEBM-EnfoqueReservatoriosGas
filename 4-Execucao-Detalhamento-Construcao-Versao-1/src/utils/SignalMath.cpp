#include "SignalMath.h"

#include <algorithm>
#include <cmath>
#include <deque>

namespace {
// Indice com borda "reflect" do scipy.ndimage (d c b a | a b c d | d c b a).
int reflectIndex(int i, int n)
{
    while (i < 0 || i >= n)
        i = (i < 0) ? -i - 1 : 2 * n - i - 1;
    return i;
}

// Filtro de minimo (isMax = false) ou maximo, janela centrada de tamanho
// size (impar), borda "reflect" - O(n) com fila monotonica.
QVector<double> extremumFilter(const QVector<double> &y, int size, bool isMax)
{
    const int n = y.size();
    const int half = size / 2;
    QVector<double> out(n);
    std::deque<int> window;
    auto value = [&](int k) { return y.at(reflectIndex(k, n)); };
    auto worse = [&](double a, double b) { return isMax ? a <= b : a >= b; };
    for (int k = -half; k < n + half; ++k) {
        while (!window.empty() && worse(value(window.back()), value(k)))
            window.pop_back();
        window.push_back(k);
        const int center = k - half;
        if (center < 0)
            continue;
        while (window.front() < center - half)
            window.pop_front();
        out[center] = value(window.front());
    }
    return out;
}

// Ajuste quadratico por minimos quadrados de ys[first..first+count) em
// x = 0..count-1, avaliado em x - mesmo que np.polyfit + np.polyval.
QVector<double> quadraticFitAt(const QVector<double> &ys, int first, int count, const QVector<int> &xs)
{
    const double xc = (count - 1) / 2.0;
    double s[5] = {0, 0, 0, 0, 0}, b[3] = {0, 0, 0};
    for (int i = 0; i < count; ++i) {
        const double x = i - xc, v = ys.at(first + i);
        double p = 1.0;
        for (int k = 0; k < 5; ++k) {
            s[k] += p;
            if (k < 3)
                b[k] += p * v;
            p *= x;
        }
    }
    // Sistema normal 3x3 [s0 s1 s2; s1 s2 s3; s2 s3 s4] c = b (Cramer).
    const double m[3][3] = {{s[0], s[1], s[2]}, {s[1], s[2], s[3]}, {s[2], s[3], s[4]}};
    auto det3 = [](const double a[3][3]) {
        return a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1])
            - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
            + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
    };
    const double d = det3(m);
    double c[3];
    for (int col = 0; col < 3; ++col) {
        double mc[3][3];
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 3; ++k)
                mc[r][k] = (k == col) ? b[r] : m[r][k];
        c[col] = det3(mc) / d;
    }
    QVector<double> out;
    for (int x : xs) {
        const double u = x - xc;
        out.append(c[0] + c[1] * u + c[2] * u * u);
    }
    return out;
}
}

double SignalMath::median(QVector<double> values)
{
    if (values.isEmpty())
        return 0.0;
    std::sort(values.begin(), values.end());
    const int n = values.size();
    return (n % 2) ? values.at(n / 2) : 0.5 * (values.at(n / 2 - 1) + values.at(n / 2));
}

double SignalMath::percentile(QVector<double> values, double q)
{
    if (values.isEmpty())
        return 0.0;
    std::sort(values.begin(), values.end());
    const double rank = q / 100.0 * (values.size() - 1);
    const int lo = static_cast<int>(std::floor(rank));
    const int hi = std::min(lo + 1, static_cast<int>(values.size()) - 1);
    return values.at(lo) + (rank - lo) * (values.at(hi) - values.at(lo));
}

double SignalMath::interp(double x, const QVector<double> &xs, const QVector<double> &ys)
{
    if (xs.isEmpty())
        return 0.0;
    if (x <= xs.first())
        return ys.first();
    if (x >= xs.last())
        return ys.last();
    const int i = static_cast<int>(std::upper_bound(xs.begin(), xs.end(), x) - xs.begin());
    const double dx = xs.at(i) - xs.at(i - 1);
    return dx == 0.0 ? ys.at(i) : ys.at(i - 1) + (x - xs.at(i - 1)) / dx * (ys.at(i) - ys.at(i - 1));
}

int SignalMath::searchSorted(const QVector<double> &xs, double value)
{
    return static_cast<int>(std::lower_bound(xs.begin(), xs.end(), value) - xs.begin());
}

double SignalMath::noise(const QVector<double> &y)
{
    QVector<double> diffs;
    diffs.reserve(y.size());
    for (int i = 1; i < y.size(); ++i)
        diffs.append(std::abs(y.at(i) - y.at(i - 1)));
    return median(diffs) * 1.4826;
}

double SignalMath::medianStep(const QVector<double> &t)
{
    QVector<double> steps;
    for (int i = 1; i < t.size(); ++i)
        steps.append(t.at(i) - t.at(i - 1));
    return median(steps);
}

QVector<double> SignalMath::savgol(const QVector<double> &y, int window)
{
    const int n = y.size(), m = window / 2;
    if (n < window)
        return y;
    QVector<double> coeff(window);
    const double den = (2.0 * m + 1) * (4.0 * m * m + 4.0 * m - 3);
    for (int j = -m; j <= m; ++j)
        coeff[j + m] = (3.0 * (3.0 * m * m + 3.0 * m - 1) - 15.0 * j * j) / den;
    QVector<double> out(n);
    for (int i = m; i < n - m; ++i) {
        double acc = 0.0;
        for (int j = -m; j <= m; ++j)
            acc += coeff.at(j + m) * y.at(i + j);
        out[i] = acc;
    }
    QVector<int> head, tail;
    for (int i = 0; i < m; ++i) {
        head.append(i);
        tail.append(window - m + i);
    }
    const QVector<double> h = quadraticFitAt(y, 0, window, head);
    const QVector<double> t = quadraticFitAt(y, n - window, window, tail);
    for (int i = 0; i < m; ++i) {
        out[i] = h.at(i);
        out[n - m + i] = t.at(i);
    }
    return out;
}

QVector<double> SignalMath::greyOpening(const QVector<double> &y, int size)
{
    return extremumFilter(extremumFilter(y, size, false), size, true);
}

QVector<double> SignalMath::uniformFilter(const QVector<double> &y, int size)
{
    const int n = y.size(), half = size / 2;
    QVector<double> out(n);
    double acc = 0.0;
    for (int k = -half; k <= half; ++k)
        acc += y.at(reflectIndex(k, n));
    for (int i = 0; i < n; ++i) {
        out[i] = acc / size;
        acc += y.at(reflectIndex(i + half + 1, n)) - y.at(reflectIndex(i - half, n));
    }
    return out;
}

double SignalMath::areaAboveLine(const QVector<double> &t, const QVector<double> &y, int first, int last)
{
    const double t0 = t.at(first), t1 = t.at(last), y0 = y.at(first), y1 = y.at(last);
    auto base = [&](double x) { return t1 == t0 ? y0 : y0 + (x - t0) / (t1 - t0) * (y1 - y0); };
    double area = 0.0;
    for (int i = first + 1; i <= last; ++i) {
        const double a = std::max(y.at(i - 1) - base(t.at(i - 1)), 0.0);
        const double b = std::max(y.at(i) - base(t.at(i)), 0.0);
        area += 0.5 * (a + b) * (t.at(i) - t.at(i - 1)) * 60.0;
    }
    return area;
}

double SignalMath::heightAboveLine(const QVector<double> &t, const QVector<double> &y, int first, int last,
    int peak)
{
    const QVector<double> xs = {t.at(first), t.at(last)};
    const QVector<double> ys = {y.at(first), y.at(last)};
    return y.at(peak) - interp(t.at(peak), xs, ys);
}
