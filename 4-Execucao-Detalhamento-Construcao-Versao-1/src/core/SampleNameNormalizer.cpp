#include "SampleNameNormalizer.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>

namespace {
// Convencoes do LabGeo usadas no artigo (extrair_cromatogramas.py).
const QSet<QString> &beaches()
{
    static const QSet<QString> kBeaches = {QStringLiteral("PIAC"), QStringLiteral("PGAC"), QStringLiteral("PPAC"),
        QStringLiteral("GABZ"), QStringLiteral("IFMC"), QStringLiteral("PVSQ"), QStringLiteral("MBSQ"),
        QStringLiteral("POCF")};
    return kBeaches;
}

const QHash<QString, QString> &references()
{
    static const QHash<QString, QString> kRefs = {
        {QStringLiteral("C5P1"), QStringLiteral("COCBC5P1")}, {QStringLiteral("C5P2"), QStringLiteral("COCBC5P2")},
        {QStringLiteral("C5P3"), QStringLiteral("COCBC5P3")}, {QStringLiteral("C6P1"), QStringLiteral("COCBC6P1")},
        {QStringLiteral("A1"), QStringLiteral("COCBC5P1")}, {QStringLiteral("A2"), QStringLiteral("COCBC5P2")},
        {QStringLiteral("A3"), QStringLiteral("COCBC5P3")}, {QStringLiteral("A4"), QStringLiteral("COCBC6P1")},
        {QStringLiteral("BCCMPPG"), QStringLiteral("COCBCMPPG")}, {QStringLiteral("BCCMPBG"), QStringLiteral("COCBCMPPG")},
        {QStringLiteral("BCCMPMG"), QStringLiteral("COCBCMPPG")}, {QStringLiteral("BCSOL25"), QStringLiteral("COSOL25")},
        {QStringLiteral("BCPOTRN"), QStringLiteral("COPOTRN")}, {QStringLiteral("BCPOTS2"), QStringLiteral("COPOTS2")},
        {QStringLiteral("BCSEALSR"), QStringLiteral("COSEALSR")}, {QStringLiteral("BCSEALPL"), QStringLiteral("COSEALPL")},
        {QStringLiteral("BCSEALPL41"), QStringLiteral("COSEALPL41")}, {QStringLiteral("BCESSM"), QStringLiteral("COESSM")},
        {QStringLiteral("BCSANSAP"), QStringLiteral("COSANSAP")}, {QStringLiteral("BCSANLUL"), QStringLiteral("COSANLUL")},
        {QStringLiteral("BCSANPOS"), QStringLiteral("COSANPOS")}, {QStringLiteral("BCRECMIR"), QStringLiteral("CORECMIR")},
    };
    return kRefs;
}
}

QString SampleNameNormalizer::code(const QString &equipmentName)
{
    const QString n = equipmentName.toUpper();
    QString suffix;
    if (n.contains(QRegularExpression(QStringLiteral("\\bIN\\b|\\(IN\\)"))))
        suffix = QStringLiteral("in");
    else if (n.contains(QRegularExpression(QStringLiteral("\\bEX\\b|\\(EX\\)"))))
        suffix = QStringLiteral("ex");
    QString clean = n;
    clean.replace(QRegularExpression(QStringLiteral(
        "\\(.*?\\)|\\bF[12]\\b|OC$|\\bOC\\b|\\bSIM\\b|FUL+S* ?SCAN|REPETI\\S*|\\bIN\\b|\\bEX\\b")), QStringLiteral(" "));
    clean.remove(QRegularExpression(QStringLiteral("[^A-Z0-9]")));
    if (clean.isEmpty())
        return equipmentName.trimmed();
    if (references().contains(clean))
        return references().value(clean);
    static const QRegularExpression pattern(QStringLiteral("^(BR|TB|B|T)(\\d{2})([A-Z]{4})(\\d{2})?(\\d{2})(\\d{2})$"));
    const QRegularExpressionMatch m = pattern.match(clean);
    if (!m.hasMatch())
        return clean + suffix;
    QString beach = m.captured(3);
    if (!beaches().contains(beach)) {  // erro de digitacao (GPAC -> PGAC): mesmo conjunto de letras
        QString sorted = beach;
        std::sort(sorted.begin(), sorted.end());
        QStringList candidates;
        for (const QString &b : beaches()) {
            QString s = b;
            std::sort(s.begin(), s.end());
            if (s == sorted)
                candidates << b;
        }
        if (candidates.size() == 1)
            beach = candidates.first();
    }
    if (beach == QLatin1String("MBAR"))  // Massambaba saiu de Araruama (23/09/2026)
        beach = QStringLiteral("MBSQ");
    return m.captured(1).left(1) + m.captured(2) + beach + m.captured(5) + m.captured(6) + suffix;
}

bool SampleNameNormalizer::isBlank(const QString &equipmentName, const QString &fileName)
{
    static const QRegularExpression re(QStringLiteral("BRANCO|BLANK|SOLVENTE|SOLVENT"), QRegularExpression::CaseInsensitiveOption);
    return fileName.startsWith(QLatin1String("Branco"), Qt::CaseInsensitive) || re.match(equipmentName).hasMatch();
}

bool SampleNameNormalizer::isAnalyticalStandard(const QString &name)
{
    static const QRegularExpression re(QStringLiteral("(?<!COM)PADRAO|ANDROSTANO|STANDARD"),
        QRegularExpression::CaseInsensitiveOption);
    return re.match(name).hasMatch();
}

bool SampleNameNormalizer::isFullScan(const QString &equipmentName, const QString &method)
{
    static const QRegularExpression re(QStringLiteral("FUL+S* ?SCAN|SCAN"), QRegularExpression::CaseInsensitiveOption);
    return re.match(method).hasMatch() || (re.match(equipmentName).hasMatch() && !equipmentName.toUpper().contains(QLatin1String("SIM")));
}

bool SampleNameNormalizer::isRepetition(const QString &equipmentName)
{
    return equipmentName.toUpper().contains(QLatin1String("REPETI"));
}

QString SampleNameNormalizer::suggestedType(const QString &code)
{
    if (code.startsWith(QLatin1String("CO")))
        return QStringLiteral("Óleo cru");
    if (code.contains(QRegularExpression(QStringLiteral("^[BT]\\d{2}[A-Z]{4}\\d{4}"))))
        return QStringLiteral("Derramado");
    return QStringLiteral("Outro");
}

QString SampleNameNormalizer::typeFromName(const QString &name)
{
    // Codigos saem sem espacos e em maiusculas ("1616DM1580T500PPM",
    // "BLEND2D750PPM"): "PPM" depois de algarismo, ou "DM" + 3-4 algarismos.
    static const QRegularExpression demulsifier(QStringLiteral("\\dPPM|DM-?\\d{3,4}"),
        QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression sourceRock(QStringLiteral("ROCHA|XISTO|FOLHELHO|SHALE"),
        QRegularExpression::CaseInsensitiveOption);
    // Resíduo de praia "TB" + numero (TB01PCVBA040123, TB02PPBA): bola de
    // alcatrao/residuo, como os B/T + numero de suggestedType().
    static const QRegularExpression tarball(QStringLiteral("^TB\\d{2}[A-Z]"), QRegularExpression::CaseInsensitiveOption);
    const QString n = name.simplified();
    if (tarball.match(n).hasMatch())
        return QStringLiteral("Derramado");
    if (demulsifier.match(n).hasMatch() && !n.toUpper().startsWith(QLatin1String("CO")))
        return QStringLiteral("Desemulsificante");
    if (sourceRock.match(n).hasMatch())
        return QStringLiteral("Rocha geradora");
    return {};
}

QString SampleNameNormalizer::basinForCode(const QString &code)
{
    static const QList<QPair<QString, QString>> kBasins = {
        {QStringLiteral("COCBC"), QStringLiteral("Campos")}, {QStringLiteral("COESSM"), QStringLiteral("Espírito Santo")},
        {QStringLiteral("COPOT"), QStringLiteral("Potiguar")}, {QStringLiteral("COREC"), QStringLiteral("Recôncavo")},
        {QStringLiteral("COSAN"), QStringLiteral("Santos")}, {QStringLiteral("COSEAL"), QStringLiteral("Sergipe-Alagoas")},
        {QStringLiteral("COSOL"), QStringLiteral("Solimões")}};
    for (const auto &entry : kBasins)
        if (code.startsWith(entry.first))
            return entry.second;
    return {};
}
