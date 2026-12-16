#include "BatchImportWorker.h"

#include "ChemStationReader.h"
#include "ChromatogramTrace.h"
#include "FidPeakIntegrator.h"
#include "MsPeakIntegrator.h"
#include "SampleNameNormalizer.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QDirIterator>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>

#include <cmath>
#include <tuple>

namespace {
int sequenceNumber(const QString &fileName)
{
    static const QRegularExpression re(QStringLiteral("[A-Za-z]{2}(\\d+)\\d{2}\\.D$"), QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(fileName);
    return m.hasMatch() ? m.captured(1).toInt() : 0;
}

// Arquivos de dados da corrida (FID: .CH; MS: .MS) - o que define se duas
// pastas .D sao a mesma corrida copiada.
QStringList dataFiles(const QString &folder)
{
    QStringList out;
    const QFileInfoList list = QDir(folder).entryInfoList({QStringLiteral("*.ch"), QStringLiteral("*.ms")}, QDir::Files, QDir::Name);
    for (const QFileInfo &f : list)
        out << f.absoluteFilePath();
    return out;
}

qint64 dataSize(const QStringList &files)
{
    qint64 n = 0;
    for (const QString &f : files)
        n += QFileInfo(f).size();
    return n;
}

QByteArray contentHash(const QStringList &files)
{
    QCryptographicHash h(QCryptographicHash::Md5);
    for (const QString &name : files) {
        QFile f(name);
        if (f.open(QIODevice::ReadOnly))
            h.addData(&f);
    }
    return h.result();
}
}

BatchImportWorker::BatchImportWorker(const QString &folder, QObject *parent)
    : BatchImportWorker(QStringList{folder}, parent)
{
}

BatchImportWorker::BatchImportWorker(const QStringList &roots, QObject *parent)
    : QObject(parent)
    , m_roots(roots)
{
}

void BatchImportWorker::run()
{
    QStringList folders;
    for (const QString &root : m_roots) {
        if (root.endsWith(QLatin1String(".D"), Qt::CaseInsensitive))
            folders << QDir::cleanPath(root);
        QDirIterator it(root, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            if (path.endsWith(QLatin1String(".D"), Qt::CaseInsensitive))
                folders << QDir::cleanPath(path);
        }
    }
    folders.sort();
    folders.removeDuplicates();
    m_report.foldersFound = folders.size();

    QMap<QString, int> sampleIndex;
    // Copias da mesma corrida em pastas diferentes: chave tecnica|nome|tamanho,
    // e so em caso de colisao compara o conteudo (md5) - barato no caso comum.
    QHash<QString, QStringList> seen;
    for (int i = 0; i < folders.size() && !m_cancel; ++i) {
        emit progress(i, folders.size() * 2, tr("Lendo %1").arg(QFileInfo(folders.at(i)).fileName()));
        const auto meta = ChemStationReader::readMetadata(folders.at(i));
        if (!meta)
            continue;
        const QStringList files = dataFiles(folders.at(i));
        const QString dupKey = QStringLiteral("%1|%2|%3").arg(meta->technique, meta->fileName.toUpper()).arg(dataSize(files));
        bool duplicate = false;
        if (seen.contains(dupKey)) {
            const QByteArray mine = contentHash(files);
            for (const QString &other : seen.value(dupKey))
                if (contentHash(dataFiles(other)) == mine) {
                    ++m_report.duplicates;
                    m_report.messages << tr("Cópia idêntica ignorada: %1 (igual a %2)").arg(folders.at(i), other);
                    duplicate = true;
                    break;
                }
        }
        if (duplicate)
            continue;
        // Mesmo nome e tecnica com conteudo diferente: entra, mas avisa.
        const QString nameKey = QStringLiteral("nome|%1|%2").arg(meta->technique, meta->fileName.toUpper());
        if (seen.contains(nameKey))
            m_report.messages << tr("Mesmo nome, conteúdo diferente: %1 (e %2) - conferir qual vale")
                                     .arg(folders.at(i), seen.value(nameKey).first());
        seen[nameKey].append(folders.at(i));
        seen[dupKey].append(folders.at(i));
        ImportedRun imported;
        imported.run = *meta;
        if (SampleNameNormalizer::isBlank(meta->sampleName, meta->fileName)) {
            ++m_report.blanks;
            continue;
        }
        if (meta->technique == QLatin1String("FID")) {
            QString error;
            const auto chrom = ChemStationReader::read(folders.at(i), &error);
            if (chrom)
                imported.run.baselineDrift = FidPeakIntegrator::baselineDrift(*chrom);
            else {
                imported.skipped = true;
                imported.run.notes = error;
            }
        } else if (SampleNameNormalizer::isFullScan(meta->sampleName, meta->method)) {
            imported.skipped = true;
            imported.run.notes = tr("varredura completa (full scan) - não integrada");
        }
        const QString code = SampleNameNormalizer::code(meta->sampleName);
        if (!sampleIndex.contains(code)) {
            sampleIndex.insert(code, m_report.samples.size());
            m_report.samples.append({code, {}});
        }
        m_report.samples[sampleIndex.value(code)].runs.append(imported);
    }
    if (!m_cancel)
        chooseInjections();
    if (!m_cancel)
        integrateSelected();
    m_report.cancelled = m_cancel;
    emit finished();
}

void BatchImportWorker::chooseInjections()
{
    for (ImportedSample &sample : m_report.samples) {
        QMap<QString, int> best;  // tecnica|fracao -> indice da escolhida
        auto key = [](const ImportedRun &r) {
            const bool fid = r.run.technique == QLatin1String("FID");
            const int drift = fid && r.run.baselineDrift ? -static_cast<int>(std::lround(*r.run.baselineDrift * 100)) : 0;
            const int repetition = fid ? 0 : int(SampleNameNormalizer::isRepetition(r.run.sampleName));
            return std::make_tuple(r.run.analysisYear, drift, repetition, sequenceNumber(r.run.fileName),
                r.run.acquiredAt.toSecsSinceEpoch());
        };
        for (int i = 0; i < sample.runs.size(); ++i) {
            const ImportedRun &r = sample.runs.at(i);
            if (r.skipped)
                continue;
            const QString group = r.run.technique + QLatin1Char('|') + r.run.fraction;
            if (!best.contains(group) || key(r) > key(sample.runs.at(best.value(group))))
                best.insert(group, i);
        }
        for (int i : best)
            sample.runs[i].run.isSelected = true;
    }
}

void BatchImportWorker::integrateSelected()
{
    int total = 0, done = 0;
    for (const ImportedSample &s : m_report.samples)
        for (const ImportedRun &r : s.runs)
            total += r.run.isSelected;
    for (ImportedSample &sample : m_report.samples) {
        for (ImportedRun &imported : sample.runs) {
            if (m_cancel)
                return;
            if (!imported.run.isSelected)
                continue;
            emit progress(m_report.foldersFound + done * m_report.foldersFound / std::max(total, 1),
                m_report.foldersFound * 2, tr("Integrando %1 (%2 %3)").arg(sample.code, imported.run.technique,
                                               imported.run.fraction));
            ++done;
            QString error;
            const auto chrom = ChemStationReader::read(imported.run.sourcePath, &error);
            if (!chrom) {
                imported.run.notes = error;
                m_report.messages << QStringLiteral("%1: %2").arg(imported.run.fileName, error);
                continue;
            }
            imported.result = chrom->isFid ? FidPeakIntegrator::integrate(*chrom) : MsPeakIntegrator::integrate(*chrom);
            imported.run.trace = ChromatogramTrace::encode(*chrom);
            imported.integrated = true;
            if (chrom->isFid && imported.run.baselineDrift && *imported.run.baselineDrift > 0.3)
                imported.result.warnings << tr("deriva de linha de base alta (%1) - conferir a injeção")
                                                .arg(*imported.run.baselineDrift, 0, 'f', 2);
            imported.run.notes = imported.result.warnings.join(QStringLiteral("; "));
        }
    }
}
