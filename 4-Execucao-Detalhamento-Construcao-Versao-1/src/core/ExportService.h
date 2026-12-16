#ifndef EXPORTSERVICE_H
#define EXPORTSERVICE_H

#include "Oil.h"

#include <QJsonObject>
#include <QString>
#include <QVector>
#include <memory>

class ComparisonService;
class StatisticsService;

// Exportacao de dados e relatorios do sistema. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// comparisonService/statisticsService nao sao donos (mesmo padrao de
// sempre) - usados so pelos relatorios de comparacao/estatistico
// (exportComparisonReport/exportStatisticalReport), pra calcular os
// dados reais em vez de so formatar os oleos crus. Decisao tomada com o
// usuario antes de implementar - o uml/classes.puml original nao
// desenhava essa dependencia (corrigido neste commit).
class ExportService
{
public:
    explicit ExportService(ComparisonService *comparisonService, StatisticsService *statisticsService);

    bool exportOilsToCSV(const QVector<std::shared_ptr<Oil>> &oils, const QString &path);
    bool exportOilsToJSON(const QVector<std::shared_ptr<Oil>> &oils, const QString &path);

    // PDF via QPrintSupport (QTextDocument::print), ver ExportServicePdf.cpp.
    // Paginacao automatica - nao precisa controlar quebra de pagina na mao.
    bool exportOilsToPDF(const QVector<std::shared_ptr<Oil>> &oils, const QString &path);
    bool exportComparisonReport(const Oil &o1, const Oil &o2, const QString &path);
    bool exportStatisticalReport(const QVector<std::shared_ptr<Oil>> &oils, const QString &path);

    // Texto legivel (portugues) com os dados de uma amostra - usado tanto
    // isolado quanto como bloco dos relatorios em PDF.
    QString formatOilAsText(const Oil &oil) const;

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

private:
    // Definidos em ExportServiceMapping.cpp - mesma classe, so separado
    // por tamanho de arquivo (convencoes do projeto: ~150 linhas), mesmo padrao de
    // OilRepository/OilRepositoryMapping.
    static QStringList oilToCsvFields(const Oil &oil);
    static QJsonObject oilToJson(const Oil &oil);
    static QString csvEscape(const QString &field);
    static QStringList exportColumns();

    // Definidos em ExportServicePdf.cpp - mesmo motivo de separacao.
    bool printHtmlToPdf(const QString &html, const QString &path);
    QString comparisonReportHtml(const Oil &o1, const Oil &o2) const;
    QString statisticsReportHtml(const QVector<std::shared_ptr<Oil>> &oils) const;

    ComparisonService *m_comparisonService;
    StatisticsService *m_statisticsService;
    QString m_lastError;
};

#endif // EXPORTSERVICE_H
