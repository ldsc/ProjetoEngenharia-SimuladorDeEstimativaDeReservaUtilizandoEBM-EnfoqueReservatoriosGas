#ifndef FIDPEAKINTEGRATOR_H
#define FIDPEAKINTEGRATOR_H

#include "Chromatogram.h"
#include "IntegratedCompound.h"

#include <QMap>

#include <optional>

// Integracao automatica do GC-FID (oleo total) - porte para C++ de
// quantificar_fid.py (Artigo MPB/02_analises/cromatogramas/), calibrado no
// molde A4 (C6P1, diferenca mediana de 0,6% contra a integracao manual):
//   - n-C9 a n-C40, Pr, Ph e padrao interno (IS), procurados a +-0,08 min
//     do tempo esperado (tempos do C6P1 corrigidos pelo deslocamento do IS);
//   - topo no sinal suavizado (Savitzky-Golay 15 pontos), limites no
//     primeiro vale de cada lado (suavizacao de 41 pontos), sem passar da
//     largura usada a mao no A4; base reta ligando os vales;
//   - area total 10-60 min acima do percentil 0,5 da corrida; resolvidos =
//     o que fica acima da "corcova" (abertura morfologica de 0,5 min);
//     UCM = total - resolvidos;
//   - S/N < 10 -> n.d.; nC10 sempre n.d. (contaminante do solvente, aparece
//     em 28 de 56 brancos).
// Coluna trocada/cortada: se a serie de n-alcanos casa melhor com a
// tabela por uma reta (deslocamento + escala) do que pelo IS, os n-alcanos
// sao procurados nessa reta e Pr/Ph/IS pelo indice de retencao entre os
// vizinhos (FidPeakIntegratorAlignment.cpp); a corrida ganha um aviso.
// Diferenca deliberada do script: Pr/Ph/nC17/nC18 abaixo do limite NAO
// sao forcados - decisao do artigo de 29/09/2026 (valor de traco vira n.d.
// em todo o trabalho).
class FidPeakIntegrator
{
public:
    static constexpr double kAreaFactor = 10.021;  // unidade do arquivo -> ChemStation
    static constexpr double kMinSignalToNoise = 10.0;

    static IntegrationResult integrate(const Chromatogram &chromatogram);

    // Subida da linha de base no fim da corrida (fracao do sinal maximo):
    // injecao ruim = valor alto. Usado para escolher entre repeticoes.
    static double baselineDrift(const Chromatogram &chromatogram);

    // Reta t = t_ref + offset + slope (t_ref - 28) que melhor casa a serie
    // nC12-nC35 com os topos dominantes da corrida.
    struct SeriesAlignment
    {
        double offset = 0.0;
        double slope = 0.0;
        int matches = 0;
    };
    static QVector<double> dominantPeakTimes(const QVector<double> &t, const QVector<double> &y);
    static int alkaneMatches(const QVector<double> &dominant, double offset, double slope);
    static SeriesAlignment alkaneSeriesAlignment(const QVector<double> &dominant);

private:
    static constexpr int kMinGain = 3;  // n-alcanos a mais para trocar o IS pela serie
    static constexpr int kMinSeriesMatches = 12;  // de 24 (nC12-nC35); menos que isso = branco/combustivel leve

    // Fonte: FidPeakIntegratorAlignment.cpp. -1 fora da faixa medida.
    static double retentionIndexPosition(double refRt, const QMap<double, double> &observedAlkanes);
    static std::optional<PeakFit> integratePeak(const QVector<double> &t, const QVector<double> &y, double rt,
        double tolerance, std::optional<double> left, std::optional<double> right, bool preferProminent = false);
    static double internalStandardShift(const QVector<double> &t, const QVector<double> &y);
    static void addEnvelope(const QVector<double> &t, const QVector<double> &y, IntegrationResult &result);
};

#endif // FIDPEAKINTEGRATOR_H
