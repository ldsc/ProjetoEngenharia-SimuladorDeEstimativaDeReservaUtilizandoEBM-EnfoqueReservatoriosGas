#ifndef REFERENCELIBRARY_H
#define REFERENCELIBRARY_H

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>

// Perfil cromatografico recortado do livro (src/core/dados/perfis). A
// legenda comeca com a marca do sinal (SampleGroupService::traceTag), para
// a grade de fotos da aba Cromatogramas mostrar o perfil do sinal escolhido.
struct ReferenceProfile
{
    QString trace;     // "FID", "F1 m/z 191", "F1 m/z 217"
    QString resource;  // ":/dados/perfis/p394_gc.png"
    QString caption;
};

// Oleo de referencia publicado no Biomarker Guide (Peters et al. 2005):
// uma folha "O.I.L.S." da GeoMark no capitulo 18 do v. 2, ou uma linha de
// tabela com dados de oleos individuais (v. 1 e v. 2).
struct ReferenceOil
{
    int volume = 2;
    int page = 0;              // pagina do PDF do volume
    QString figure;            // folha GeoMark: "18.75"
    QString table;             // tabela: "16.2", ou "13.9; 16.2" (vazio nas folhas)
    QString country;
    QString basin;
    QString field;
    QString age;
    QString formation;         // reservatorio (campo "Formation" da folha)
    QString sourceRock;        // rocha geradora, da legenda da figura
    QString legacyName;        // nome do registro antigo no banco (importacao de ago/2026)
    QString legacyFormation;
    QString type = QStringLiteral("Óleo cru");   // Oil::validTypes()
    QString status = QStringLiteral("Fresco");  // so na criacao do oleo
    std::optional<double> depth;                // m
    std::optional<double> latitude;             // folhas GeoMark
    std::optional<double> longitude;
    std::optional<double> api;
    QVector<ReferenceProfile> profiles;
    QHash<QString, double> properties;  // S, V, Ni, %Sat, %Aro, %NSO, d13C
    QHash<QString, double> ratios;      // ja com os nomes do BiomarkerRatioCatalog

    QString name() const;
    QString purpose() const;  // finalidade gravada em OilRatio::name
};

// Biblioteca de referencia embutida no programa, fixa (so muda com o
// programa):
//   - src/core/dados/biblioteca_geomark.csv: as 53 folhas GeoMark do
//     cap. 18 do v. 2, transcritas e conferidas em 03/10/2026 (cabecalho -
//     profundidade, LAT/LONG, poco - em 09/10/2026). Substitui
//     oils_peters2005.csv, cujos valores estavam deslocados de uma folha;
//   - src/core/dados/perfis: GC de oleo total, m/z 191 e m/z 217 recortados
//     de cada folha (p<pagina>_gc/191/217.png) e os perfis das tabelas
//     (Apendices A-C do cap. 14; Fig. 7.27 do v. 1);
//   - src/core/dados/biblioteca_tabelas.csv: os 65 oleos (e derivados) das
//     tabelas com amostras individuais dos dois volumes, conferidos em
//     09/10/2026 - v. 1: Tab. 7.5 (Sable Island E-48), 7.6 (Smackover) e
//     10.7 (derrame do Lachine Canal); v. 2: Tab. 13.9 + 16.2 (Monterey,
//     Santa Maria) e 14.1 + 14.2 (Republica Tcheca). Os valores estao como
//     impressos, numa coluna "nome=valor;..."; a conversao fica aqui.
//
// As razoes da folha sao convertidas para os nomes do catalogo, para a
// busca de origem comparar com as amostras integradas: iguais (Tr22/Tr21,
// Tr24/Tr23, Tr26/Tr25, Tet24/Tr23, H29/H30, H31R/H30, Gam/H31R,
// H35S/H34S, %C27-29, Pr/Ph do GC de oleo total) e convertidas
// (Ts/Tm -> Ts/(Ts+Tm); C29 20S/R -> C29αα 20S/(20S+20R); Gam/H30 =
// GA/C31R x C31R/H). As demais ficam com o nome GeoMark ("GeoMark C28/H").
// Nas tabelas, o mesmo: percentuais com definicao igual a do catalogo viram
// fracao (%20S -> C29αα 20S/(20S+20R), %ββ, %22S -> H32S/(S+R), %Ts;
// %βα -> M30/H30 = βα/(100 - βα)), as de mesma definicao mudam so o nome
// (Pristane/phytane -> Pr/Ph (FID), ...) e as demais ficam com o nome da
// tabela precedido de "Biomarker Guide".
class ReferenceLibrary
{
public:
    static const QVector<ReferenceOil> &oils();
    static QString citation();
    static QStringList comparableRatios();
};

#endif // REFERENCELIBRARY_H
