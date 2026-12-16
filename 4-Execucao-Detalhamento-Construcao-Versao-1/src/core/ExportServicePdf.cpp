// Relatorios em PDF (QPrintSupport) para ExportService. Separado de
// ExportService.cpp so por tamanho de arquivo (convencoes do projeto: ~150 linhas) -
// mesma classe, so a metade "PDF/QTextDocument" isolada da metade
// "CSV/JSON".
//
// Atencao: QTextDocument::print()/QPrinter precisam de um QApplication
// (nao basta QCoreApplication) - sem isso da segfault na inicializacao de
// fontes, mesmo exportando pra arquivo sem nenhuma janela na tela. Isso
// nao afeta a MainWindow (main.cpp ja usa QApplication), mas morde quem
// tentar chamar exportOilsToPDF/exportComparisonReport/
// exportStatisticalReport de um CLI/teste com QCoreApplication.
#include "ExportService.h"
#include "ComparisonResult.h"
#include "ComparisonService.h"
#include "StatisticsData.h"
#include "StatisticsService.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QPrinter>
#include <QTextDocument>

bool ExportService::printHtmlToPdf(const QString &html, const QString &path)
{
    const QFileInfo pathInfo(path);
    if (!pathInfo.dir().exists()) {
        m_lastError = QCoreApplication::translate("ExportService",
            "Diretório de destino não existe: %1").arg(pathInfo.dir().path());
        return false;
    }

    // QTextDocument::print() pagina automaticamente conforme o conteudo -
    // nao precisa controlar quebra de pagina manualmente (diferente de
    // desenhar direto com QPainter).
    QTextDocument document;
    document.setHtml(html);

    QPrinter printer;
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(path);
    document.print(&printer);

    const QFileInfo resultInfo(path);
    if (!resultInfo.exists() || resultInfo.size() == 0) {
        m_lastError = QCoreApplication::translate("ExportService", "Falha ao gerar o PDF em %1.").arg(path);
        return false;
    }

    m_lastError.clear();
    return true;
}

bool ExportService::exportOilsToPDF(const QVector<std::shared_ptr<Oil>> &oils, const QString &path)
{
    QStringList blocks;
    blocks << QStringLiteral("<h1>Relatório de Amostras</h1>");
    for (const auto &oil : oils)
        blocks << QStringLiteral("<pre>%1</pre><hr>").arg(formatOilAsText(*oil).toHtmlEscaped());

    return printHtmlToPdf(blocks.join(QLatin1Char('\n')), path);
}

bool ExportService::exportComparisonReport(const Oil &o1, const Oil &o2, const QString &path)
{
    if (!m_comparisonService) {
        m_lastError = QCoreApplication::translate("ExportService", "ComparisonService não configurado.");
        return false;
    }
    return printHtmlToPdf(comparisonReportHtml(o1, o2), path);
}

bool ExportService::exportStatisticalReport(const QVector<std::shared_ptr<Oil>> &oils, const QString &path)
{
    if (!m_statisticsService) {
        m_lastError = QCoreApplication::translate("ExportService", "StatisticsService não configurado.");
        return false;
    }
    return printHtmlToPdf(statisticsReportHtml(oils), path);
}

QString ExportService::comparisonReportHtml(const Oil &o1, const Oil &o2) const
{
    const ComparisonResult result = m_comparisonService->compareOils(o1, o2);

    QStringList lines;
    lines << QStringLiteral("<h1>Relatório de Comparação</h1>");
    lines << QStringLiteral("<pre>%1</pre>").arg(formatOilAsText(o1).toHtmlEscaped());
    lines << QStringLiteral("<pre>%1</pre>").arg(formatOilAsText(o2).toHtmlEscaped());
    lines << QStringLiteral("<h2>Resultado</h2>");
    if (result.sufficient)
        lines << QStringLiteral("<p>Similaridade de cadastro: %1% — %2 "
                                "(critérios usados: %3; não usa biomarcadores)</p>")
            .arg(result.similarity * 100.0, 0, 'f', 1)
            .arg(result.classification.toHtmlEscaped())
            .arg(result.criteria);
    else
        lines << QStringLiteral("<p>Similaridade de cadastro não calculada: dados insuficientes "
                                "(critérios disponíveis: %1).</p>")
            .arg(result.criteria);

    lines << QStringLiteral("<ul>");
    for (auto it = result.differences.constBegin(); it != result.differences.constEnd(); ++it)
        lines << QStringLiteral("<li>%1: %2</li>").arg(it.key().toHtmlEscaped()).arg(it.value(), 0, 'f', 1);
    lines << QStringLiteral("</ul>");
    lines << QStringLiteral("<p><i>A similaridade é um apoio à interpretação e não comprova a origem; "
                            "a conclusão cabe ao especialista.</i></p>");

    return lines.join(QLatin1Char('\n'));
}

namespace {
QString statsBlock(const QString &title, const StatisticsData &stats)
{
    if (stats.count == 0)
        return QStringLiteral("<h2>%1</h2><p>Sem amostras com esse dado informado.</p>").arg(title);

    return QStringLiteral(
        "<h2>%1</h2><ul>"
        "<li>Média: %2</li><li>Desvio padrão: %3</li>"
        "<li>Mínimo: %4</li><li>Máximo: %5</li>"
        "<li>Amostras consideradas: %6</li></ul>")
        .arg(title)
        .arg(stats.mean, 0, 'f', 1)
        .arg(stats.stdDev, 0, 'f', 1)
        .arg(stats.min, 0, 'f', 1)
        .arg(stats.max, 0, 'f', 1)
        .arg(stats.count);
}

QString distributionBlock(const QString &title, const QMap<QString, int> &distribution)
{
    QStringList items;
    for (auto it = distribution.constBegin(); it != distribution.constEnd(); ++it) {
        const QString label = it.key().isEmpty() ? QStringLiteral("(sem valor)") : it.key();
        items << QStringLiteral("<li>%1: %2</li>").arg(label.toHtmlEscaped()).arg(it.value());
    }
    return QStringLiteral("<h2>%1</h2><ul>%2</ul>").arg(title, items.join(QLatin1Char('\n')));
}
}

QString ExportService::statisticsReportHtml(const QVector<std::shared_ptr<Oil>> &oils) const
{
    QStringList sections;
    sections << QStringLiteral("<h1>Relatório Estatístico</h1>");
    sections << statsBlock(QStringLiteral("Grau API"), m_statisticsService->calculateAPIGravityStats(oils));
    sections << statsBlock(QStringLiteral("Profundidade (m)"), m_statisticsService->calculateDepthStats(oils));
    sections << distributionBlock(QStringLiteral("Distribuição por País"), m_statisticsService->getCountryDistribution(oils));
    sections << distributionBlock(QStringLiteral("Distribuição por Tipo"), m_statisticsService->getTypeDistribution(oils));
    sections << distributionBlock(QStringLiteral("Distribuição por Status"), m_statisticsService->getStatusDistribution(oils));

    return sections.join(QLatin1Char('\n'));
}
