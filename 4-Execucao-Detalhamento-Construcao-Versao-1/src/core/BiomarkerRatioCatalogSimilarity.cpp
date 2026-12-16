// Razoes de similaridade (radar/PCA) de BiomarkerRatioCatalog - as 33 do
// molde A4 mais as de esteranos usadas nas figuras do artigo. Copiadas de
// defs() em catalogo_razoes.py (mesmas definicoes e fontes: N25 Nascimento
// et al. 2025, M24 Martins et al. 2024, L22 Lima et al. 2022, R22 Reddy et
// al. 2022, Y11 Yim et al. 2011, IG planilhas do laboratorio).
// Separado de BiomarkerRatioCatalog.cpp por ser so dado.
#include "BiomarkerRatioCatalog.h"

namespace {
QStringList st(int carbon)
{
    return {QStringLiteral("Ste%1 αααS").arg(carbon), QStringLiteral("Ste%1 αββR").arg(carbon),
        QStringLiteral("Ste%1 αββS").arg(carbon), QStringLiteral("Ste%1 αααR").arg(carbon)};
}

QStringList bb(int carbon)
{
    return {QStringLiteral("Ste%1 αββR").arg(carbon), QStringLiteral("Ste%1 αββS").arg(carbon)};
}

QStringList one(const char *name)
{
    return {QString::fromUtf8(name)};
}
}

void BiomarkerRatioCatalog::addSimilarity(QVector<BiomarkerRatio> &list)
{
    const QString p = QStringLiteral("Similaridade (radar/PCA)");
    auto add = [&](const char *name, const char *def, const char *ions, const char *refs,
                   std::function<double(const RatioInputs &)> fn) {
        list.append({QString::fromUtf8(name), p, QString::fromUtf8(def), QString::fromUtf8(ions),
            QString::fromUtf8(refs), fn});
    };
    using R = const RatioInputs &;
    add("Tr22/Tr21", "C22/C21 tricyclic terpanes", "191", "M24", [](R x) { return x.r(one("Tr22"), one("Tr21")); });
    add("Tr24/Tr23", "C24/C23 tricyclic terpanes", "191", "M24, N25", [](R x) { return x.r(one("Tr24"), one("Tr23")); });
    add("Tet24/Tr26", "C24 tetracyclic/C26 tricyclic terpane", "191", "N25", [](R x) { return x.r(one("Tet24"), one("Tr26")); });
    add("Tr26/Tr25", "C26/C25 tricyclic terpanes (22S+22R)", "191", "M24, N25, L22", [](R x) { return x.r(one("Tr26"), one("Tr25")); });
    add("Tr29/Tr28", "C29/C28 tricyclic terpanes (22S+22R)", "191", "IG",
        [](R x) { return x.r({QStringLiteral("Tr29R"), QStringLiteral("Tr29S")}, {QStringLiteral("Tr28R"), QStringLiteral("Tr28S")}); });
    add("Ts/(Ts+Tm)", "Ts/(Ts + Tm)", "191", "N25, L22", [](R x) { return x.r(one("Ts"), {QStringLiteral("Ts"), QStringLiteral("Tm")}); });
    add("NH28/H30", "C28 bisnorhopane/C30 hopane", "191", "Peters et al. 2005", [](R x) { return x.r(one("D28/NH28"), one("H30αβ")); });
    add("NH29/H30", "C29 norhopane (+25-norhopane)/C30 hopane", "191", "IG", [](R x) { return x.r(one("D29/NH29/25-NH"), one("H30αβ")); });
    add("H31R/H30", "C31 22R homohopane/C30 hopane", "191", "M24, N25, L22", [](R x) { return x.r(one("H31R"), one("H30αβ")); });
    add("H31S/(S+R)", "C31 homohopane 22S/(22S+22R)", "191", "M24, N25",
        [](R x) { return x.r(one("H31S"), {QStringLiteral("H31S"), QStringLiteral("H31R")}); });
    add("H32S/(S+R)", "C32 homohopane 22S/(22S+22R)", "191", "M24, N25",
        [](R x) { return x.r(one("H32S"), {QStringLiteral("H32S"), QStringLiteral("H32R")}); });
    add("H35S/H34S", "C35/C34 homohopanes (22S)", "191", "M24, N25", [](R x) { return x.r(one("H35S"), one("H34S")); });
    add("M30/H30", "C30 moretane/C30 hopane", "191", "L22", [](R x) { return x.r(one("H30βα/M30"), one("H30αβ")); });
    add("H29/H30", "C29 norhopane/C30 hopane", "191", "M24, N25", [](R x) { return x.r(one("H29αβ"), one("H30αβ")); });
    add("Tr23/H30", "C23 tricyclic terpane/C30 hopane", "191", "N25, L22", [](R x) { return x.r(one("Tr23"), one("H30αβ")); });
    add("Gam/H30", "gammacerane/C30 hopane", "191", "N25, M24, L22", [](R x) { return x.r(one("Gam"), one("H30αβ")); });
    add("C27/C29", "C27/C29 regular steranes (ααα+αββ, S+R)", "217", "N25, R22, L22", [](R x) { return x.r(st(27), st(29)); });
    add("C28/C27", "C28/C27 regular steranes", "217", "IG", [](R x) { return x.r(st(28), st(27)); });
    add("C28/C29", "C28/C29 regular steranes", "217", "IG", [](R x) { return x.r(st(28), st(29)); });
    for (int c : {29, 28, 27}) {
        const QString all = QStringLiteral("C%1 20S/(20S+20R)").arg(c);
        const QString aa = QStringLiteral("C%1αα 20S/(20S+20R)").arg(c);
        const QString b = QStringLiteral("C%1ββ/(ββ+αα)").arg(c);
        const char *refs = c == 29 ? "N25, M24, L22" : "IG";
        list.append({all, p, QStringLiteral("C%1 steranes (ααα+αββ) 20S/(20S+20R)").arg(c), QStringLiteral("217"),
            QString::fromUtf8(refs), [c](R x) {
                return x.r({QStringLiteral("Ste%1 αααS").arg(c), QStringLiteral("Ste%1 αββS").arg(c)}, st(c)); }});
        list.append({aa, p, QStringLiteral("C%1 ααα sterane 20S/(20S+20R)").arg(c), QStringLiteral("217"),
            QString::fromUtf8(c == 29 ? "M24, N25" : "IG"), [c](R x) {
                return x.r({QStringLiteral("Ste%1 αααS").arg(c)},
                    {QStringLiteral("Ste%1 αααS").arg(c), QStringLiteral("Ste%1 αααR").arg(c)}); }});
        list.append({b, p, QStringLiteral("C%1 αββ/(αββ+ααα) steranes").arg(c), QStringLiteral("217"),
            QString::fromUtf8(c == 29 ? "M24, N25" : "IG"), [c](R x) { return x.r(bb(c), st(c)); }});
    }
    for (int c : {27, 28, 29})
        list.append({QStringLiteral("%C%1 ββ").arg(c), p, QStringLiteral("C%1 αββ / (C27+C28+C29 αββ) steranes").arg(c),
            QStringLiteral("217"), QStringLiteral("N25"),
            [c](R x) { return 100 * x.r(bb(c), bb(27) + bb(28) + bb(29)); }});
    add("C28ββ/(C27ββ+C29ββ)", "C28 αββ/(C27 αββ + C29 αββ) steranes", "217", "Y11", [](R x) { return x.r(bb(28), bb(27) + bb(29)); });
    add("C29ββ/(C27ββ+C28ββ)", "C29 αββ/(C27 αββ + C28 αββ) steranes", "217", "Y11", [](R x) { return x.r(bb(29), bb(27) + bb(28)); });
    add("Dia27R/Dia27S", "C27 diasterane 20R/20S", "217", "N25", [](R x) { return x.r(one("DSte27R"), one("DSte27S")); });
    add("Dia27/C27", "C27 diasteranes/C27 regular steranes", "217", "N25",
        [](R x) { return x.r({QStringLiteral("DSte27S"), QStringLiteral("DSte27R")}, st(27)); });
    add("Homopreg/Preg", "homopregnane/pregnane", "217", "Peters et al. 2005", [](R x) { return x.r(one("homopreg"), one("Preg")); });
    add("Hop/Ster", "C30 hopane/C27 ααα regular steranes (20S+20R)", "191/217", "L22, N25",
        [](R x) { return x.r(one("H30αβ"), {QStringLiteral("Ste27 αααS"), QStringLiteral("Ste27 αααR")}); });
    add("TPP/(TPP+Dia27)", "C30 tetracyclic polyprenoids/(TPP + C27 diasteranes), m/z 259", "259", "M24, N25, L22",
        [](R x) { return x.r(one("m/z 259 TPPs"), {QStringLiteral("m/z 259 TPPs"), QStringLiteral("m/z 259 DSte27S"),
                                                     QStringLiteral("m/z 259 DSte27R")}); });
}
