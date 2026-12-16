#ifndef PROFILEREFERENCE_H
#define PROFILEREFERENCE_H

#include <QString>
#include <QVector>
#include <optional>

// Tabelas de referencia da integracao automatica (tempos de retencao e
// janelas de integracao), copiadas dos scripts do artigo
// (Artigo MPB/02_analises/cromatogramas/):
//   - GC-MS: tempos_retencao_MS.csv (padrao PF1, planilha "Tempos de
//     Retencao e Razoes (GC-MS2) 01-06-26.xlsx") + tempos_calibracao_MS.csv
//     (correcao mediana composto a composto medida nas 58 amostras);
//   - GC-FID: RT e JANELA_A4 de quantificar_fid.py (molde A4, C6P1).
// family vira CompoundMeasurement::category - e' o que deixa cada
// biomarcador "separado" por familia/fragmentograma no Perfil Geoquimico.
//
// Funcoes estaticas sem estado (mesmo padrao de NumberParser).
struct MsReferenceCompound
{
    QString name;        // nome interno (o do script e do catalogo de razoes)
    QString storedName;  // nome gravado no banco (sem colisao entre ions/fracoes)
    int ion = 0;
    QString fraction;    // "F1" ou "F2"
    double rt0 = 0.0;    // tempo do PF1 (alinhamento global)
    double rt = 0.0;     // tempo calibrado (posicao esperada)
    double left = 0.0;   // largura da janela antes do topo (min)
    double right = 0.0;  // depois do topo (min)
    QString family;
};

struct FidReferencePeak
{
    QString name;
    double rt = 0.0;
    std::optional<double> left;
    std::optional<double> right;
};

class ProfileReference
{
public:
    static const QVector<MsReferenceCompound> &msCompounds();
    static QVector<MsReferenceCompound> msCompounds(const QString &fraction);
    static const QVector<FidReferencePeak> &fidPeaks();
    static QString fidFamily(const QString &peakName);
};

#endif // PROFILEREFERENCE_H
