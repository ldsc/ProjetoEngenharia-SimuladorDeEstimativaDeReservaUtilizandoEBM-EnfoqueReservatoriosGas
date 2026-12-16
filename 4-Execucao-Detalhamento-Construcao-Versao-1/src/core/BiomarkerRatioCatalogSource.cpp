// Razoes de ambiente deposicional/fonte e de maturidade termica de
// BiomarkerRatioCatalog (defs() de catalogo_razoes.py; AC02 = Abdullah &
// Connan 2002, D96 = Douglas et al. 1996), mais as do GC-FID (razoes() de
// quantificar_fid.py). Separado de BiomarkerRatioCatalog.cpp por ser so dado.
#include "BiomarkerRatioCatalog.h"

#include <cmath>
#include <limits>

namespace {
QStringList one(const char *name)
{
    return {QString::fromUtf8(name)};
}

QStringList st(int carbon)
{
    return {QStringLiteral("Ste%1 αααS").arg(carbon), QStringLiteral("Ste%1 αββR").arg(carbon),
        QStringLiteral("Ste%1 αββS").arg(carbon), QStringLiteral("Ste%1 αααR").arg(carbon)};
}

QStringList numbered(const char *prefix, int count)
{
    QStringList list;
    for (int i = 1; i <= count; ++i)
        list << QStringLiteral("%1 %2").arg(QString::fromUtf8(prefix)).arg(i);
    return list;
}

const QString kF2 = QStringLiteral("F2");
const QString kFid = QStringLiteral("FID");
const QStringList kMp = {QStringLiteral("3MP"), QStringLiteral("2MP"), QStringLiteral("9MP"), QStringLiteral("1MP")};

double mpi1(const RatioInputs &x)
{
    const double den = x.s(one("Ph"), kF2) + x.s({QStringLiteral("9MP"), QStringLiteral("1MP")}, kF2);
    if (!std::isfinite(den) || den == 0)
        return std::numeric_limits<double>::quiet_NaN();
    return 1.5 * x.s({QStringLiteral("2MP"), QStringLiteral("3MP")}, kF2) / den;
}

double cpi(const RatioInputs &x, const QString &f)
{
    const QStringList odd = {QStringLiteral("nC25"), QStringLiteral("nC27"), QStringLiteral("nC29"), QStringLiteral("nC31"), QStringLiteral("nC33")};
    return 0.5 * (x.r(odd, {QStringLiteral("nC24"), QStringLiteral("nC26"), QStringLiteral("nC28"), QStringLiteral("nC30"), QStringLiteral("nC32")}, f)
                  + x.r(odd, {QStringLiteral("nC26"), QStringLiteral("nC28"), QStringLiteral("nC30"), QStringLiteral("nC32"), QStringLiteral("nC34")}, f));
}
}

void BiomarkerRatioCatalog::addSourceAndMaturity(QVector<BiomarkerRatio> &list)
{
    QString purpose;
    auto add = [&](const char *name, const char *def, const char *ions, const char *refs,
                   std::function<double(const RatioInputs &)> fn) {
        list.append({QString::fromUtf8(name), purpose, QString::fromUtf8(def), QString::fromUtf8(ions),
            QString::fromUtf8(refs), fn});
    };
    using R = const RatioInputs &;
    purpose = QStringLiteral("Ambiente deposicional e fonte");
    add("Pr/Ph", "pristane/phytane, m/z 183", "183", "M24, N25, R22, L23", [](R x) { return x.r(one("Pr (m/z 183)"), one("Ph (m/z 183)")); });
    add("Tr21/Tr23", "C21/C23 tricyclic terpanes", "191", "N25, M24", [](R x) { return x.r(one("Tr21"), one("Tr23")); });
    add("Gam/H31R", "gammacerane/C31 22R homohopane", "191", "M24", [](R x) { return x.r(one("Gam"), one("H31R")); });
    add("Tet24/Tr23", "C24 tetracyclic/C23 tricyclic terpane", "191", "M24", [](R x) { return x.r(one("Tet24"), one("Tr23")); });
    add("Tet24/(Tet24+Tr26)", "C24 Tet/(C24 Tet + C26 TT)", "191", "L22", [](R x) { return x.r(one("Tet24"), {QStringLiteral("Tet24"), QStringLiteral("Tr26")}); });
    add("Tr23/(Tr23+H30)", "C23 TT/(C23 TT + C30 hopane)", "191", "L22", [](R x) { return x.r(one("Tr23"), {QStringLiteral("Tr23"), QStringLiteral("H30αβ")}); });
    for (int c : {27, 28, 29})
        list.append({QStringLiteral("%C%1").arg(c), purpose, QStringLiteral("C%1/(C27+C28+C29) regular steranes, %").arg(c),
            QStringLiteral("217"), QStringLiteral("N25, M24"), [c](R x) { return 100 * x.r(st(c), st(27) + st(28) + st(29)); }});
    add("DBT/P", "dibenzothiophene/phenanthrene", "184/178", "M24, AC02", [](R x) { return x.r(one("DBT"), one("Ph"), kF2); });
    add("DBT/(DBT+P)", "DBT/(DBT + phenanthrene)", "184/178", "IG", [](R x) { return x.r(one("DBT"), {QStringLiteral("DBT"), QStringLiteral("Ph")}, kF2); });
    add("ΣC1-D/ΣC1-P", "methyldibenzothiophenes/methylphenanthrenes", "198/192", "D96",
        [](R x) { return x.r({QStringLiteral("4-MDBT"), QStringLiteral("1/3-MDBT"), QStringLiteral("1-MDBT")}, kMp, kF2); });
    add("ΣC2-D/ΣC2-P", "C2-dibenzothiophenes/C2-phenanthrenes", "212/206", "D96",
        [](R x) { return x.r(numbered("C2-DBT", 9), numbered("C2-P", 11), kF2); });
    add("TPP/Dia27", "TPP/C27 diasteranes, m/z 259", "259", "IG",
        [](R x) { return x.r(one("m/z 259 TPPs"), {QStringLiteral("m/z 259 DSte27S"), QStringLiteral("m/z 259 DSte27R")}); });
    add("Pr/Ph (FID)", "pristane/phytane, GC-FID", "FID", "IG", [](R x) { return x.r(one("Pr"), one("Ph"), kFid); });
    add("Pr/nC17 (FID)", "pristane/n-C17, GC-FID", "FID", "IG", [](R x) { return x.r(one("Pr"), one("nC17"), kFid); });
    add("Ph/nC18 (FID)", "phytane/n-C18, GC-FID", "FID", "IG", [](R x) { return x.r(one("Ph"), one("nC18"), kFid); });

    purpose = QStringLiteral("Maturidade térmica");
    add("CPI", "carbon preference index, nC24–nC34 (m/z 85)", "85", "IG, N25", [](R x) { return cpi(x, QStringLiteral("F1")); });
    add("CPI (FID)", "carbon preference index, nC24–nC34 (GC-FID)", "FID", "IG", [](R x) { return cpi(x, kFid); });
    add("MPI-1", "1.5 (2-MP + 3-MP)/(P + 9-MP + 1-MP)", "178/192", "Peters et al. 2005", [](R x) { return mpi1(x); });
    add("Rc (%)", "calculated vitrinite reflectance, 0.60 MPI-1 + 0.40", "178/192", "Peters et al. 2005",
        [](R x) { return 0.6 * mpi1(x) + 0.4; });
    add("4-MDBT/1-MDBT", "methyldibenzothiophene ratio (MDR)", "198", "IG", [](R x) { return x.r(one("4-MDBT"), one("1-MDBT"), kF2); });
}
