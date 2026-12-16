#ifndef MERGEOILPREVIEW_H
#define MERGEOILPREVIEW_H

#include <QString>

// Resumo leve de uma amostra num banco externo, usado por
// MergeService::previewOils() antes de decidir o que mesclar - so os
// campos uteis pra exibir/escolher numa lista, sem carregar BLOBs de
// cromatograma nem os demais campos de Oil (evita ler dado pesado so
// pra montar uma previa). Dicionario de classes: Capitulo 4 da
// monografia.
//
// Struct de dados pura (estereotipo <<struct>> no uml/classes.puml) -
// mesma convencao de OilFilter/DatabaseProfile.
struct MergeOilPreview
{
    // Id no banco EXTERNO - nao tem relacao com o id que a amostra vai
    // ganhar no banco atual apos a mesclagem (autoincrement novo).
    int id = 0;
    QString name;
    QString country;
    QString basin;
    QString formation;
    QString type;
    QString status;
};

#endif // MERGEOILPREVIEW_H
