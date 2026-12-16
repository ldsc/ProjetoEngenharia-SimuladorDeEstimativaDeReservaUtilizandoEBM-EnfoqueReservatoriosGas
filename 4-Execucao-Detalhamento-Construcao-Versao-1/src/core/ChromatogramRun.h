#ifndef CHROMATOGRAMRUN_H
#define CHROMATOGRAMRUN_H

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <optional>

// Uma injecao (pasta .D) registrada pela importacao em lote, com os
// metadados gravados pelo proprio ChemStation - para amostras antigas,
// sem planilha, e' o unico registro de quem analisou e quando.
// technique: "FID" ou "MS"; fraction: "F1"/"F2" no MS, vazio no FID.
// trace: sinal comprimido (ChromatogramTrace::encode) - so na injecao
// escolhida (isSelected) da amostra para aquela tecnica/fracao.
//
// Struct de dados pura (estereotipo <<struct>>) - sem metodos.
struct ChromatogramRun
{
    int id = -1;
    int oilId = -1;
    QString technique;
    QString fraction;
    QString fileName;
    QString sourcePath;
    QString sampleName;
    QString operatorName;
    QDateTime acquiredAt;
    // Ano da analise: o do nome do arquivo quando ele segue a convencao do
    // laboratorio (...AB5925.D = 2025), senao o de acquiredAt. O relogio
    // dos equipamentos do LabGeo esta atrasado (injecoes de 2025-2026
    // gravadas como 2012-2014), entao acquiredAt fica so como registro.
    int analysisYear = 0;
    QString method;
    QString instrument;
    std::optional<double> baselineDrift;
    bool isSelected = false;
    QDateTime integratedAt;
    QString notes;
    QByteArray trace;
};

#endif // CHROMATOGRAMRUN_H
