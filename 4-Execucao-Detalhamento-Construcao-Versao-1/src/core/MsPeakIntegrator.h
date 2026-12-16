#ifndef MSPEAKINTEGRATOR_H
#define MSPEAKINTEGRATOR_H

#include "Chromatogram.h"
#include "IntegratedCompound.h"
#include "ProfileReference.h"

#include <QHash>
#include <functional>
#include <optional>

// Integracao automatica do GC-MS (SIM) - porte para C++ de
// quantificar_ms.py (Artigo MPB/02_analises/cromatogramas/), validado
// contra 3.183 integracoes manuais (mediana de 4,4% na area):
//   1. alinhamento global desvio(t) = a + b(t - t_meio) por busca em grade
//      sobre todos os ions da fracao (MsPeakIntegratorAlignment.cpp);
//   2. refinamento constante por grupo de ions (+-0,08 min);
//   3. 2a passada iterativa: o erro dos picos-ancora (S/N >= 20) do mesmo
//      ion e' interpolado no tempo de cada composto (ate 6 voltas);
//   4. Pr/Ph no m/z 183 ancorados no nC18 do m/z 85 (a razao 183/85 so
//      vira aviso - o teste de isoprenoide nao vale, ver o .cpp);
//   4b. ordem nC18/Ph no m/z 85 conferida pelos n-alcanos vizinhos
//      (MsPeakIntegratorClassify.cpp);
//   5. colisao: dois compostos do mesmo ion no mesmo topo -> fica o mais
//      proximo da posicao prevista, o outro vira n.d.;
//   6. classificacao: S/N >= 10 e topo a ate 0,045 min da posicao prevista
//      -> area; senao n.d. (ou area do pico achado com tolerancia dobrada,
//      se ele for grande e obvio, S/N >= 50).
// Topo no sinal sem suavizacao (picos de 3-5 pontos, ciclo de 0,037 min),
// refinado por parabola; dupletos (Tr25, Tr26, TPPs) integrados inteiros;
// base reta vale a vale.
// Fora do porte, de proposito: o aprendizado de posicao pela integracao
// manual do Igor e a reintegracao pontual do B02PIAC1023 (especificos do
// conjunto do artigo), e os valores de traco forcados (viraram n.d. no
// artigo em 29/09/2026).
class MsPeakIntegrator
{
public:
    static constexpr double kAreaFactor = 10.0;
    static constexpr double kMinSignalToNoise = 10.0;
    static constexpr double kTolerance = 0.06;
    static constexpr double kMaxOffset = 0.045;

    static IntegrationResult integrate(const Chromatogram &chromatogram);

private:
    using Shift = std::function<double(const MsReferenceCompound &)>;

    static std::optional<PeakFit> integratePeak(const QVector<double> &t, const QVector<double> &y, double pos,
        double left, double right, double tolerance, bool doublet);
    static void globalAlignment(const QVector<double> &t, const QMap<int, QVector<double>> &channels,
        const QVector<MsReferenceCompound> &compounds, double &a, double &b, double &tm);
    static double groupRefinement(const QVector<double> &t, const QMap<int, QVector<double>> &channels,
        const QVector<const MsReferenceCompound *> &group, const Shift &shift);
    static void checkAlkaneOrder(const QVector<MsReferenceCompound> &compounds, QVector<std::optional<PeakFit>> &peaks,
        QStringList &warnings);
    static void resolveCollisions(const QVector<MsReferenceCompound> &compounds, QVector<std::optional<PeakFit>> &peaks,
        const QVector<double> &positions, QStringList &warnings);
    static IntegratedCompound classify(const MsReferenceCompound &ref, const std::optional<PeakFit> &peak,
        const std::optional<PeakFit> &widePeak, std::optional<bool> isoprenoid);
};

#endif // MSPEAKINTEGRATOR_H
