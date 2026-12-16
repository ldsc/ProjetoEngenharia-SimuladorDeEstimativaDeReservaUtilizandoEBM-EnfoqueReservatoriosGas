// Razoes de tipo de oleo (cru x refinado), intemperismo/biodegradacao e
// benzohopanos de BiomarkerRatioCatalog (defs() de catalogo_razoes.py),
// mais RES/UCM do GC-FID. Separado de BiomarkerRatioCatalog.cpp por ser so
// dado.
#include "BiomarkerRatioCatalog.h"

#include <cmath>
#include <limits>

namespace {
QStringList one(const char *name)
{
    return {QString::fromUtf8(name)};
}

QStringList list(std::initializer_list<const char *> names)
{
    QStringList out;
    for (const char *n : names)
        out << QString::fromUtf8(n);
    return out;
}

const QString kF2 = QStringLiteral("F2");
const QString kFid = QStringLiteral("FID");

double oep(const RatioInputs &x, const char *a, const char *b, const char *mid, const char *c, const char *d)
{
    const double den = 4 * x.s(list({c, d}));
    if (!std::isfinite(den) || den == 0)
        return std::numeric_limits<double>::quiet_NaN();
    return (x.s(list({a, b})) + 6 * x.s(one(mid))) / den;
}
}

void BiomarkerRatioCatalog::addTypeAndWeathering(QVector<BiomarkerRatio> &out)
{
    QString purpose;
    auto add = [&](const char *name, const char *def, const char *ions, const char *refs,
                   std::function<double(const RatioInputs &)> fn) {
        out.append({QString::fromUtf8(name), purpose, QString::fromUtf8(def), QString::fromUtf8(ions),
            QString::fromUtf8(refs), fn});
    };
    using R = const RatioInputs &;
    const QStringList mp = list({"3MP", "2MP", "9MP", "1MP"});

    purpose = oilTypePurpose();
    add("Ant/(Ant+P)", "anthracene/(anthracene + phenanthrene)", "178", "M24, R22", [](R x) { return x.r(one("Ant"), list({"Ant", "Ph"}), kF2); });
    add("2-MA/ΣMP", "2-methylanthracene/(2-MA + 3-, 2-, 9/4- and 1-MP)", "192", "M24, N25, R22",
        [mp](R x) { return x.r(one("2MA"), QStringList{QStringLiteral("2MA")} + mp, kF2); });
    add("(3+2)/(9/4+1)-MP", "(3-MP + 2-MP)/(9/4-MP + 1-MP)", "192", "M24, N25, L23", [](R x) { return x.r(list({"3MP", "2MP"}), list({"9MP", "1MP"}), kF2); });
    add("2-MA/3-MP", "2-methylanthracene/3-MP", "192", "N25", [](R x) { return x.r(one("2MA"), one("3MP"), kF2); });
    add("2-MA/1-MP", "2-methylanthracene/1-MP", "192", "N25", [](R x) { return x.r(one("2MA"), one("1MP"), kF2); });
    add("2-MA/(2+3-MP)", "2-methylanthracene/(2-MP + 3-MP)", "192", "N25", [](R x) { return x.r(one("2MA"), list({"2MP", "3MP"}), kF2); });
    add("2-MA/(9/4+1-MP)", "2-methylanthracene/(9/4-MP + 1-MP)", "192", "N25", [](R x) { return x.r(one("2MA"), list({"9MP", "1MP"}), kF2); });
    add("(2/3+1)-MDBT/4-MDBT", "(2/3-MDBT + 1-MDBT)/4-MDBT", "198", "R22", [](R x) { return x.r(list({"1/3-MDBT", "1-MDBT"}), one("4-MDBT"), kF2); });

    purpose = QStringLiteral("Intemperismo e biodegradação");
    add("nC18/Ph", "n-C18/phytane, m/z 85", "85", "M24, N25", [](R x) { return x.r(one("nC18"), one("Ph")); });
    add("TAR", "(nC27 + nC29 + nC31)/(nC15 + nC19), m/z 85", "85", "IG, N25", [](R x) { return x.r(list({"nC27", "nC29", "nC31"}), list({"nC15", "nC19"})); });
    add("OEP(1)", "(nC21 + 6 nC23 + nC25)/(4 nC22 + 4 nC24)", "85", "Peters et al. 2005", [](R x) { return oep(x, "nC21", "nC25", "nC23", "nC22", "nC24"); });
    add("OEP(2)", "(nC25 + 6 nC27 + nC29)/(4 nC26 + 4 nC28)", "85", "Peters et al. 2005", [](R x) { return oep(x, "nC25", "nC29", "nC27", "nC26", "nC28"); });
    add("H30/Pr", "C30 hopane/pristane (m/z 183)", "191/183", "N25", [](R x) { return x.r(one("H30αβ"), one("Pr (m/z 183)")); });
    add("H30/Ph", "C30 hopane/phytane (m/z 183)", "191/183", "N25, L23", [](R x) { return x.r(one("H30αβ"), one("Ph (m/z 183)")); });
    add("nC18/H30", "n-C18/C30 hopane", "85/191", "IG", [](R x) { return x.r(one("nC18"), one("H30αβ")); });
    add("Pr/H30", "pristane/C30 hopane (m/z 183)", "183/191", "N25", [](R x) { return x.r(one("Pr (m/z 183)"), one("H30αβ")); });
    add("Ph/H30", "phytane/C30 hopane (m/z 183)", "183/191", "N25", [](R x) { return x.r(one("Ph (m/z 183)"), one("H30αβ")); });
    add("9-MP/3-MP", "9/4-MP/3-MP", "192", "N25, L23", [](R x) { return x.r(one("9MP"), one("3MP"), kF2); });
    add("9-MP/2-MP", "9/4-MP/2-MP", "192", "N25, L23", [](R x) { return x.r(one("9MP"), one("2MP"), kF2); });
    add("C1-N/C2-N", "(2-MN + 1-MN)/ΣC2-naphthalenes", "142/156", "M24",
        [](R x) { return x.r(list({"2MN", "1MN"}), list({"C2-N 1", "C2-N 2", "C2-N 3", "C2-N 4", "C2-N 5", "C2-N 6"}), kF2); });
    add("C20/C28R TAS", "C20 TAS/C28 20R TAS", "231", "N25", [](R x) { return x.r(one("C20 TAS"), one("C28 20R TAS"), kF2); });
    add("C28S/C28R TAS", "C28 20S/C28 20R TAS", "231", "N25", [](R x) { return x.r(one("C28 20S TAS"), one("C28 20R TAS"), kF2); });
    add("C27R/C28R TAS", "C27 20R/C28 20R TAS", "231", "N25", [](R x) { return x.r(one("C27 20R TAS"), one("C28 20R TAS"), kF2); });
    add("C20/C21 TAS", "C20/C21 TAS", "231", "N25", [](R x) { return x.r(one("C20 TAS"), one("C21 TAS"), kF2); });
    for (const char *n : {"C20 TAS", "C26 20S TAS", "C28 20S TAS", "C27 20R TAS", "C28 20R TAS"}) {
        const QString num = QString::fromUtf8(n);
        QString shortName = num;
        shortName.remove(QStringLiteral(" TAS")).replace(QStringLiteral(" 20S"), QStringLiteral("S"))
            .replace(QStringLiteral(" 20R"), QStringLiteral("R"));
        out.append({QStringLiteral("%1/(C26R+C27S) TAS").arg(shortName), purpose,
            QStringLiteral("%1/(C26 20R + C27 20S TAS)").arg(num), QStringLiteral("231"),
            QStringLiteral("N25%1").arg(num.startsWith(QLatin1String("C28 20S")) ? QStringLiteral(", M24") : QString()),
            [num](R x) { return x.r({num}, {QStringLiteral("C26 20R + C27 20S TAS")}, kF2); }});
    }
    add("RES/UCM (FID)", "resolved/unresolved complex mixture, GC-FID (IS excluded)", "FID", "IG",
        [](R x) {
            const double is = x.s(one("IS"), kFid);
            return x.r(list({"RES"}), list({"UCM"}), kFid) - (std::isfinite(is) ? is / x.s(one("UCM"), kFid) : 0.0);
        });

    purpose = QStringLiteral("Benzohopanos");
    const QStringList bh = list({"C32 benzohopano", "C33 benzohopano", "C34 benzohopano", "C35 benzohopano"});
    add("C32/C33 BH", "C32/C33 benzohopanes", "191 (F2)", "IG", [bh](R x) { return x.r({bh.at(0)}, {bh.at(1)}, kF2); });
    add("C34/C32 BH", "C34/C32 benzohopanes", "191 (F2)", "IG", [bh](R x) { return x.r({bh.at(2)}, {bh.at(0)}, kF2); });
    add("C35/C32 BH", "C35/C32 benzohopanes", "191 (F2)", "IG", [bh](R x) { return x.r({bh.at(3)}, {bh.at(0)}, kF2); });
    for (int k = 0; k < 4; ++k)
        out.append({QStringLiteral("C%1/ΣBH").arg(32 + k), purpose, QStringLiteral("C%1/ΣC32–C35 benzohopanes").arg(32 + k),
            QStringLiteral("191 (F2)"), QStringLiteral("IG"), [bh, k](R x) { return x.r({bh.at(k)}, bh, kF2); }});
}
