// Metadados de uma injecao (readMetadata/yearFromFileName) de
// ChemStationReader. Separado de ChemStationReader.cpp so por tamanho de
// arquivo (convencoes do projeto: ~150 linhas).
#include "ChemStationReader.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QRegularExpression>

namespace {
QString field(const QString &text, const QString &key)
{
    // [ \t]* (nao \s*) depois do ":" - \s* atravessava a quebra de linha
    // e, com o campo vazio ("Operator   :"), devolvia a linha seguinte
    // inteira ("Acquired On : 19 Nov 2012 ...") como operador.
    const QRegularExpression re(QStringLiteral("(?m)^[ \\t]*") + key + QStringLiteral("[ \\t]*:?[ \\t]*:[ \\t]*(.*)$"));
    const QRegularExpressionMatch match = re.match(text);
    return match.hasMatch() ? match.captured(1).trimmed() : QString();
}

QString readText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromLatin1(file.readAll().replace('\0', QByteArray()));
}

// String do cabecalho do DATA.MS: 1o byte = tamanho, depois os caracteres.
QString headerString(const QByteArray &bytes, int offset)
{
    if (offset >= bytes.size())
        return {};
    const int length = static_cast<uchar>(bytes.at(offset));
    return QString::fromLatin1(bytes.mid(offset + 1, length)).trimmed();
}

// String UTF-16 do cabecalho do .ch formato 179 (FID1A.ch): 1o byte =
// numero de caracteres, depois 2 bytes por caractere (mesmos offsets do
// pacote "rainbow", parse_ch).
QString utf16HeaderString(const QByteArray &bytes, int offset)
{
    if (offset >= bytes.size())
        return {};
    const int length = static_cast<uchar>(bytes.at(offset));
    const QByteArray raw = bytes.mid(offset + 1, 2 * length);
    return QString::fromUtf16(reinterpret_cast<const char16_t *>(raw.constData()), raw.size() / 2).trimmed();
}

// "28 Aug 2012  10:18" (FID/Percent Report) ou " 9 Oct 14  11:31 am" (MS).
QDateTime parseDate(const QString &raw)
{
    const QString text = raw.simplified();
    const QLocale c = QLocale::c();
    for (const QString &format : {QStringLiteral("d MMM yyyy HH:mm"), QStringLiteral("d MMM yy h:mm ap"),
             QStringLiteral("d MMM yy h:mm AP"), QStringLiteral("d MMM yyyy h:mm ap")}) {
        QDateTime dt = c.toDateTime(text, format);
        if (dt.isValid()) {
            if (dt.date().year() < 1970)
                dt = dt.addYears(100);
            return dt;
        }
    }
    return {};
}
}

int ChemStationReader::yearFromFileName(const QString &fileName)
{
    static const QRegularExpression re(QStringLiteral("^[A-Za-z0-9]*[A-Za-z]{2}\\d+(\\d{2})\\.D$"),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = re.match(fileName);
    if (!match.hasMatch())
        return 0;
    const int yy = match.captured(1).toInt();
    return yy <= QDate::currentDate().year() % 100 ? 2000 + yy : 0;
}

std::optional<ChromatogramRun> ChemStationReader::readMetadata(const QString &dPath)
{
    const QDir dir(dPath);
    ChromatogramRun run;
    run.fileName = dir.dirName();
    run.sourcePath = dir.absolutePath();
    if (dir.exists(QStringLiteral("FID1A.ch"))) {
        run.technique = QStringLiteral("FID");
        const QString info = readText(dir.filePath(QStringLiteral("fileinfo.txt")));
        run.sampleName = field(info, QStringLiteral("Sample Name"));
        run.operatorName = field(info, QStringLiteral("Operator"));
        run.acquiredAt = parseDate(field(info, QStringLiteral("Acquired On")));
        run.method = field(info, QStringLiteral("Method File"));
        run.instrument = field(info, QStringLiteral("Instrument"));
        // Sem fileinfo.txt (a maioria das pastas antigas do LabGeo): os
        // mesmos campos estao no cabecalho do proprio FID1A.ch (formato
        // 179). Sem isto o nome da amostra virava o nome do arquivo
        // (OFSE0616) e brancos nao eram reconhecidos pelo nome.
        QFile ch(dir.filePath(QStringLiteral("FID1A.ch")));
        const QByteArray head = ch.open(QIODevice::ReadOnly) ? ch.read(0xC00) : QByteArray();
        if (head.startsWith(QByteArray("\x03" "179", 4))) {
            if (run.sampleName.isEmpty())
                run.sampleName = utf16HeaderString(head, 0x35A);
            if (run.operatorName.isEmpty())
                run.operatorName = utf16HeaderString(head, 0x758);
            if (!run.acquiredAt.isValid())
                run.acquiredAt = parseDate(utf16HeaderString(head, 0x957));
            if (run.method.isEmpty())
                run.method = utf16HeaderString(head, 0xA0E);
        }
    } else if (dir.exists(QStringLiteral("DATA.MS"))) {
        run.technique = QStringLiteral("MS");
        QFile file(dir.filePath(QStringLiteral("DATA.MS")));
        const QByteArray head = file.open(QIODevice::ReadOnly) ? file.read(0x200) : QByteArray();
        run.sampleName = headerString(head, 0x18);
        run.operatorName = headerString(head, 0x94);
        run.acquiredAt = parseDate(headerString(head, 0xB2));
        run.method = headerString(head, 0xE4);
        const QString report = readText(dir.filePath(QStringLiteral("Percent Report.txt")));
        if (run.sampleName.isEmpty())
            run.sampleName = field(report, QStringLiteral("Sample"));
        if (run.operatorName.isEmpty())
            run.operatorName = field(report, QStringLiteral("Operator"));
        if (!run.acquiredAt.isValid())
            run.acquiredAt = parseDate(field(report, QStringLiteral("Acq On")));
        run.instrument = QStringLiteral("GC-MS");
        run.fraction = fractionFromName(run.sampleName, run.method);
    } else {
        return std::nullopt;
    }
    if (run.sampleName.isEmpty())
        run.sampleName = run.fileName.chopped(2);
    run.method = QFileInfo(QString(run.method).replace(QLatin1Char('\\'), QLatin1Char('/'))).fileName();
    run.analysisYear = yearFromFileName(run.fileName);
    if (run.analysisYear == 0 && run.acquiredAt.isValid())
        run.analysisYear = run.acquiredAt.date().year();
    return run;
}
