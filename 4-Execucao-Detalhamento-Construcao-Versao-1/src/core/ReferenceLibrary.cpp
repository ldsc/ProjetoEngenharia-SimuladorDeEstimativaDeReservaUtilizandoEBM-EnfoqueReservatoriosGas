#include "ReferenceLibrary.h"

#include <QFile>
#include <QTextStream>

namespace {
QStringList splitCsv(const QString &line)
{
    QStringList out;
    QString cell;
    bool quoted = false;
    for (int i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (quoted && c == QLatin1Char('"') && i + 1 < line.size() && line.at(i + 1) == QLatin1Char('"')) {
            cell += c;
            ++i;
        } else if (c == QLatin1Char('"')) {
            quoted = !quoted;
        } else if (c == QLatin1Char(',') && !quoted) {
            out << cell;
            cell.clear();
        } else {
            cell += c;
        }
    }
    out << cell;
    return out;
}

// coluna do CSV -> razao do catalogo (mesma definicao na folha)
const QList<QPair<const char *, const char *>> kSame = {{"c22_c21", "Tr22/Tr21"}, {"c24_c23", "Tr24/Tr23"},
    {"c26_c25", "Tr26/Tr25"}, {"tet_c23", "Tet24/Tr23"}, {"c29_h", "H29/H30"}, {"c31r_h", "H31R/H30"},
    {"ga_c31r", "Gam/H31R"}, {"c35s_c34s", "H35S/H34S"}, {"pc27", "%C27"}, {"pc28", "%C28"}, {"pc29", "%C29"},
    {"pr_ph", "Pr/Ph (FID)"}, {"pr_nc17", "Pr/nC17 (FID)"}, {"ph_nc18", "Ph/nC18 (FID)"}};
const QList<QPair<const char *, const char *>> kGeoMarkOnly = {{"c19_c23", "C19/C23"}, {"c27t_c27", "C27T/C27"},
    {"c28_h", "C28/H"}, {"c30x_h", "C30X/H"}, {"ol_h", "OL/H"}, {"ster_terp", "Ster/Terp"},
    {"rearr_reg", "Rearr/Reg"}, {"c29d_h", "C29D/H"}, {"dm_h", "DM/H"}, {"nc27_nc17", "n-C27/n-C17"}, {"cpi", "CPI"}};
const QList<QPair<const char *, const char *>> kProperties = {{"enxofre_pct", "S (%)"}, {"v_ppm", "V (ppm)"},
    {"ni_ppm", "Ni (ppm)"}, {"sat_pct", "%Sat"}, {"aro_pct", "%Aro"}, {"nso_pct", "%NSO"},
    {"d13c_sat", "δ13C saturados (‰)"}, {"d13c_aro", "δ13C aromáticos (‰)"}};

// tabela (biblioteca_tabelas.csv) -> razao do catalogo
const QList<QPair<const char *, const char *>> kTableSame = {{"%C27", "%C27"}, {"%C28", "%C28"}, {"%C29", "%C29"},
    {"Pristane/phytane", "Pr/Ph (FID)"}, {"Pristane/nC17", "Pr/nC17 (FID)"}, {"Phytane/nC18", "Ph/nC18 (FID)"},
    {"C30 moretane/hopane", "M30/H30"}, {"C27R/C28R TAS", "C27R/C28R TAS"}, {"C2-DBT/C2-P", "ΣC2-D/ΣC2-P"},
    {"(3+2)/(4+9+1)-MP", "(3+2)/(9/4+1)-MP"}};
const QList<QPair<const char *, const char *>> kTablePercent = {{"%20S", "C29αα 20S/(20S+20R)"},
    {"%20S/(20S+20R)", "C29αα 20S/(20S+20R)"}, {"%ββ", "C29ββ/(ββ+αα)"}, {"%ββ/(ββ+αα)", "C29ββ/(ββ+αα)"},
    {"%22S", "H32S/(S+R)"}, {"%22S/(22S+22R)", "H32S/(S+R)"}, {"%Ts", "Ts/(Ts+Tm)"}};

// Linhas de dados de um CSV da biblioteca (comentarios "#" fora), por
// nome de coluna.
QVector<QHash<QString, QString>> readCsv(const QString &path)
{
    QVector<QHash<QString, QString>> rows;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return rows;
    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QStringList header;
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.startsWith(QLatin1Char('#')) || line.trimmed().isEmpty())
            continue;
        const QStringList cells = splitCsv(line);
        if (header.isEmpty()) {
            header = cells;
            continue;
        }
        QHash<QString, QString> row;
        for (int i = 0; i < header.size() && i < cells.size(); ++i)
            row.insert(header.at(i), cells.at(i).trimmed());
        rows.append(row);
    }
    return rows;
}

std::optional<double> toNumber(const QString &text)
{
    bool ok = false;
    const double v = text.toDouble(&ok);
    return ok ? std::optional<double>(v) : std::nullopt;
}

void readCommon(const QHash<QString, QString> &row, ReferenceOil &oil)
{
    oil.page = row.value(QStringLiteral("pagina_pdf")).toInt();
    oil.country = row.value(QStringLiteral("pais"));
    oil.basin = row.value(QStringLiteral("bacia"));
    oil.field = row.value(QStringLiteral("campo"));
    oil.age = row.value(QStringLiteral("idade"));
    oil.formation = row.value(QStringLiteral("formacao_reservatorio"));
    oil.sourceRock = row.value(QStringLiteral("rocha_geradora"));
    oil.api = toNumber(row.value(QStringLiteral("api")));
    oil.depth = toNumber(row.value(QStringLiteral("profundidade_m")));
}

QString source(const ReferenceOil &oil)
{
    return oil.table.isEmpty() ? QStringLiteral("Biomarker Guide v. 2, Fig. %1 (GeoMark)").arg(oil.figure)
                               : QStringLiteral("Biomarker Guide v. %1").arg(oil.volume);
}

void addProfile(ReferenceOil &oil, const QString &trace, const QString &description, const QString &file)
{
    const QString resource = QStringLiteral(":/dados/perfis/") + file;
    if (!QFile::exists(resource))
        return;
    oil.profiles.append({trace, resource,
        QStringLiteral("[%1] %2 - %3").arg(trace, description, source(oil))});
}

ReferenceOil fromSheet(const QHash<QString, QString> &row)
{
    auto number = [&](const char *key) { return toNumber(row.value(QString::fromLatin1(key))); };
    ReferenceOil oil;
    readCommon(row, oil);
    oil.figure = row.value(QStringLiteral("figura"));
    oil.legacyName = row.value(QStringLiteral("nome_antigo"));
    oil.legacyFormation = row.value(QStringLiteral("formacao_antiga"));
    oil.latitude = number("latitude");
    oil.longitude = number("longitude");
    addProfile(oil, QStringLiteral("FID"), QStringLiteral("GC de óleo total"), QStringLiteral("p%1_gc.png").arg(oil.page));
    addProfile(oil, QStringLiteral("F1 m/z 191"), QStringLiteral("Terpanos"), QStringLiteral("p%1_191.png").arg(oil.page));
    addProfile(oil, QStringLiteral("F1 m/z 217"), QStringLiteral("Esteranos"), QStringLiteral("p%1_217.png").arg(oil.page));
    for (const auto &p : kProperties)
        if (const auto v = number(p.first))
            oil.properties.insert(QString::fromUtf8(p.second), *v);
    for (const auto &p : kSame)
        if (const auto v = number(p.first))
            oil.ratios.insert(QString::fromUtf8(p.second), *v);
    for (const auto &p : kGeoMarkOnly)
        if (const auto v = number(p.first))
            oil.ratios.insert(QStringLiteral("GeoMark ") + QString::fromUtf8(p.second), *v);
    if (const auto v = number("ts_tm"))
        oil.ratios.insert(QStringLiteral("Ts/(Ts+Tm)"), *v / (1.0 + *v));
    if (const auto v = number("c29_20s_r"))
        oil.ratios.insert(QStringLiteral("C29αα 20S/(20S+20R)"), *v / (1.0 + *v));
    if (const auto ga = number("ga_c31r"), c31 = number("c31r_h"); ga && c31)
        oil.ratios.insert(QStringLiteral("Gam/H30"), *ga * *c31);
    return oil;
}

ReferenceOil fromTable(const QHash<QString, QString> &row)
{
    ReferenceOil oil;
    readCommon(row, oil);
    oil.volume = row.value(QStringLiteral("volume")).toInt();
    oil.table = row.value(QStringLiteral("tabela"));
    oil.type = row.value(QStringLiteral("tipo"));
    oil.status = row.value(QStringLiteral("status"));
    for (const QString &item : row.value(QStringLiteral("perfis")).split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        const QStringList parts = item.split(QLatin1Char('|'));
        if (parts.size() == 3)
            addProfile(oil, parts[0].trimmed(), parts[1].trimmed(), parts[2].trimmed());
    }
    if (const auto v = toNumber(row.value(QStringLiteral("enxofre_pct"))))
        oil.properties.insert(QStringLiteral("S (%)"), *v);
    const QStringList pairs = row.value(QStringLiteral("razoes")).split(QLatin1Char(';'), Qt::SkipEmptyParts);
    for (const QString &pair : pairs) {
        const int eq = pair.lastIndexOf(QLatin1Char('='));
        const QString key = pair.left(eq).trimmed();
        const auto value = toNumber(pair.mid(eq + 1));
        if (eq <= 0 || !value)
            continue;
        auto lookup = [&](const QList<QPair<const char *, const char *>> &map) -> QString {
            for (const auto &p : map)
                if (key == QString::fromUtf8(p.first))
                    return QString::fromUtf8(p.second);
            return {};
        };
        if (key.startsWith(QStringLiteral("δ13C")))
            oil.properties.insert(key, *value);
        else if (const QString same = lookup(kTableSame); !same.isEmpty())
            oil.ratios.insert(same, *value);
        else if (const QString pct = lookup(kTablePercent); !pct.isEmpty())
            oil.ratios.insert(pct, *value / 100.0);
        else if (key == QStringLiteral("%βα"))
            oil.ratios.insert(QStringLiteral("M30/H30"), *value / (100.0 - *value));
        else
            oil.ratios.insert(QStringLiteral("Biomarker Guide ") + key, *value);
    }
    return oil;
}

QVector<ReferenceOil> load()
{
    QVector<ReferenceOil> oils;
    for (const auto &row : readCsv(QStringLiteral(":/dados/biblioteca_geomark.csv")))
        oils.append(fromSheet(row));
    for (const auto &row : readCsv(QStringLiteral(":/dados/biblioteca_tabelas.csv")))
        oils.append(fromTable(row));
    return oils;
}
}

QString ReferenceOil::name() const
{
    return QStringLiteral("%1 - %2, %3 (Peters et al. 2005)").arg(country, basin, field);
}

QString ReferenceOil::purpose() const
{
    return table.isEmpty() ? QStringLiteral("Biomarker Guide (GeoMark)")
                           : QStringLiteral("Biomarker Guide v. %1, Tab. %2").arg(volume).arg(table);
}

const QVector<ReferenceOil> &ReferenceLibrary::oils()
{
    static const QVector<ReferenceOil> kOils = load();
    return kOils;
}

QString ReferenceLibrary::citation()
{
    return QStringLiteral("Peters, Walters & Moldowan (2005), The Biomarker Guide, v. 1 e 2 (folhas GeoMark O.I.L.S. e tabelas)");
}

QStringList ReferenceLibrary::comparableRatios()
{
    return {QStringLiteral("Tr22/Tr21"), QStringLiteral("Tr24/Tr23"), QStringLiteral("Tr26/Tr25"),
        QStringLiteral("Tet24/Tr23"), QStringLiteral("Ts/(Ts+Tm)"), QStringLiteral("H29/H30"),
        QStringLiteral("H31R/H30"), QStringLiteral("Gam/H31R"), QStringLiteral("Gam/H30"), QStringLiteral("H35S/H34S"),
        QStringLiteral("%C27"), QStringLiteral("%C28"), QStringLiteral("%C29"), QStringLiteral("C29αα 20S/(20S+20R)")};
}
