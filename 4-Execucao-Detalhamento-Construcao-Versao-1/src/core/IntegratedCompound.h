#ifndef INTEGRATEDCOMPOUND_H
#define INTEGRATEDCOMPOUND_H

#include <QString>
#include <QStringList>
#include <QVector>

// Pico achado pela integracao automatica (FidPeakIntegrator/
// MsPeakIntegrator), antes da classificacao. Tempos em min; area na
// unidade do ChemStation; sn = altura / ruido do detector.
struct PeakFit
{
    double rt = 0.0;
    double start = 0.0;
    double end = 0.0;
    double area = 0.0;
    double height = 0.0;
    double sn = 0.0;
    double expected = 0.0;  // posicao prevista onde o pico foi procurado
};

// Resultado de um composto depois da classificacao - o que vira
// CompoundMeasurement no banco (ProfileIntegrationService).
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// status segue a convencao do artigo (catalogo_razoes.py):
//   Quantified    -> area valida;
//   NotDetected   -> "n.d.": abaixo do limite de quantificacao (S/N < 10)
//                    ou sem pico no tempo do composto (gravado com area 0);
//   NotIdentified -> "n.i.": pico existe mas a identificacao falhou (ex.:
//                    Pr/Ph no m/z 183 sem assinatura de isoprenoide) - nao
//                    vai para o banco.
struct IntegratedCompound
{
    enum Status { Quantified, NotDetected, NotIdentified };

    QString name;
    QString storedName;
    QString family;
    QString fraction;
    Status status = NotDetected;
    PeakFit peak;
    bool hasPeak = false;
    QString note;
};

struct IntegrationResult
{
    QVector<IntegratedCompound> compounds;
    double retentionShift = 0.0;
    QStringList warnings;
};

#endif // INTEGRATEDCOMPOUND_H
