#ifndef REFERENCELIBRARYSERVICE_H
#define REFERENCELIBRARYSERVICE_H

#include <QString>
#include <QStringList>

class GeochemistryService;
class Oil;
struct ReferenceOil;
class OilService;
class SampleGroupService;

struct LibraryInstallSummary
{
    int created = 0;
    int updated = 0;
    int ratios = 0;
    int profiles = 0;
    QStringList errors;
};

// Grava no banco os oleos da biblioteca de referencia (ReferenceLibrary:
// 53 folhas GeoMark + 65 amostras de tabelas) como amostras comuns, com o
// tipo da fonte (Natural; Derramado e Combustivel no Lachine Canal) e as razoes
// ja nos nomes do catalogo - assim entram nos graficos, na PCA e na busca
// de origem. Reaplicar nao duplica: o oleo e' achado pelo nome novo ou
// pelo registro antigo (nome + formacao da importacao de ago/2026, cujos
// valores estavam deslocados de uma folha). As razoes manuais antigas do
// oleo sao apagadas antes (havia formulas repetidas com valores de
// folhas diferentes). Com o SampleGroupService, grava tambem os perfis
// (GC, m/z 191, m/z 217) como fotos da amostra, trocando as fotos da
// biblioteca ja gravadas (legenda com "Biomarker Guide" e marca de sinal);
// as fotos do usuario ficam.
class ReferenceLibraryService
{
public:
    ReferenceLibraryService(OilService *oilService, GeochemistryService *geochemistryService,
        SampleGroupService *groupService = nullptr);

    // Grava todos os oleos da biblioteca de novo.
    LibraryInstallSummary install();
    // Chamado ao abrir o banco (MainWindow): grava so os oleos que faltam
    // ou que estao diferentes da biblioteca embutida (dados, razoes da
    // biblioteca, perfis). Banco novo recebe tudo; oleo apagado volta; uma
    // versao nova do programa atualiza a biblioteca sozinha.
    LibraryInstallSummary ensureInstalled();
    static bool isLibraryOil(const QString &oilName);
    static bool isLibraryPhoto(const QString &caption);

private:
    LibraryInstallSummary run(bool force);
    bool isCurrent(const ReferenceOil &ref, const Oil &oil);

    OilService *m_oilService;
    GeochemistryService *m_geochemistryService;
    SampleGroupService *m_groupService;
};

#endif // REFERENCELIBRARYSERVICE_H
