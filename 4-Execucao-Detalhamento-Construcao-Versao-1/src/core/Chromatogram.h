#ifndef CHROMATOGRAM_H
#define CHROMATOGRAM_H

#include <QMap>
#include <QString>
#include <QVector>

// Cromatograma bruto lido de uma pasta .D do ChemStation
// (ChemStationReader) - entrada da integracao automatica
// (ProfileIntegrationService).
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
//
// channels: um sinal por canal, todos no mesmo eixo de tempo (min). No FID
// ha um canal so, na chave kFidChannel; no GC-MS (SIM) a chave e' o ion
// (m/z nominal, ex.: 191). fraction: "F1" (saturados) ou "F2" (aromaticos)
// no GC-MS, deduzida do nome da amostra ou do metodo; vazia no FID.
struct Chromatogram
{
    static constexpr int kFidChannel = 0;

    bool isFid = false;
    QString sampleName;
    QString method;
    QString fraction;
    QVector<double> time;
    QMap<int, QVector<double>> channels;
};

#endif // CHROMATOGRAM_H
