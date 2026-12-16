#ifndef SIGNALMATH_H
#define SIGNALMATH_H

#include <QVector>

// Operacoes numericas sobre sinais de cromatograma usadas pela integracao
// automatica (FidPeakIntegrator/MsPeakIntegrator). Cada funcao reproduz o
// comportamento da funcao numpy/scipy equivalente usada nos scripts de
// integracao do artigo (Artigo MPB/02_analises/cromatogramas/
// quantificar_fid.py e quantificar_ms.py) - a validacao das areas contra
// esses scripts depende disso, entao a semantica de borda (percentil com
// interpolacao linear, mediana de tamanho par, savgol "interp", filtros
// com borda "reflect") foi copiada de proposito, nao simplificada.
//
// Funcoes estaticas sem estado (mesmo padrao de NumberParser).
class SignalMath
{
public:
    // np.median (tamanho par = media dos dois do meio). Vazio -> 0.
    static double median(QVector<double> values);
    // np.percentile, metodo "linear" (padrao do numpy), q em [0, 100].
    static double percentile(QVector<double> values, double q);
    // np.interp: interpolacao linear, valor das pontas fora da faixa.
    // xs crescente.
    static double interp(double x, const QVector<double> &xs, const QVector<double> &ys);
    // np.searchsorted(side="left"): primeiro i com xs[i] >= value.
    static int searchSorted(const QVector<double> &xs, double value);
    // Ruido robusto do detector: mediana(|diferencas sucessivas|) x 1,4826.
    static double noise(const QVector<double> &y);
    // Mediana do passo de tempo.
    static double medianStep(const QVector<double> &t);
    // scipy.signal.savgol_filter(y, window, 2) com mode="interp" (padrao):
    // convolucao no miolo, polinomio ajustado na primeira/ultima janela.
    static QVector<double> savgol(const QVector<double> &y, int window);
    // scipy.ndimage.grey_opening(y, size) (erosao + dilatacao) e
    // uniform_filter1d(y, size), ambos com borda "reflect".
    static QVector<double> greyOpening(const QVector<double> &y, int size);
    static QVector<double> uniformFilter(const QVector<double> &y, int size);
    // Area de pico com base reta ligando o primeiro e o ultimo ponto de
    // [first, last], parte negativa cortada (np.clip), tempo em segundos.
    static double areaAboveLine(const QVector<double> &t, const QVector<double> &y, int first, int last);
    // Altura de y[peak] acima da reta entre (t[first], y[first]) e
    // (t[last], y[last]).
    static double heightAboveLine(const QVector<double> &t, const QVector<double> &y, int first, int last,
        int peak);
};

#endif // SIGNALMATH_H
