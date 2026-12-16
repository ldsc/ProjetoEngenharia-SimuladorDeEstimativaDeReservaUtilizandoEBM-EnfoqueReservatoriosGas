// Tabela lado a lado (amostras em coluna, 1 propriedade por linha) de
// ComparisonWidget - separado de ComparisonWidget.cpp so por tamanho de
// arquivo (convencoes do projeto), mesma classe (mesmo padrao de
// ComparisonWidgetChart.cpp).
#include "ComparisonWidget.h"

#include "Oil.h"

#include <QHeaderView>
#include <QTableWidget>
#include <QTableWidgetItem>

#include <functional>

void ComparisonWidget::buildComparisonTable(const QVector<std::shared_ptr<Oil>> &oils)
{
    // Mesmas propriedades numericas do texto de diferencas da versao
    // anterior (Ano de Descoberta/Grau API/Profundidade), mais os demais
    // atributos descritivos de Oil que fazem sentido lado a lado (fid/ms
    // image e createdAt ficam de fora - BLOB/metadado interno, nao
    // propriedade comparavel). "N/D" pros optional<double> sem valor -
    // nunca 0 (0 seria um valor real, diferente de "nao informado").
    struct Row {
        QString label;
        std::function<QString(const Oil &)> value;
    };
    const QVector<Row> rows = {
        {tr("País"), [](const Oil &o) { return o.country().isEmpty() ? tr("N/D") : o.country(); }},
        {tr("Bacia"), [](const Oil &o) { return o.basin().isEmpty() ? tr("N/D") : o.basin(); }},
        {tr("Formação"), [](const Oil &o) { return o.formation().isEmpty() ? tr("N/D") : o.formation(); }},
        {tr("Tipo"), [](const Oil &o) { return o.type(); }},
        {tr("Status"), [](const Oil &o) { return o.status(); }},
        {tr("Ano de Descoberta"),
            [](const Oil &o) { return o.discoveryYear() > 0 ? QString::number(o.discoveryYear()) : tr("N/D"); }},
        {tr("Profundidade (m)"),
            [](const Oil &o) { return o.depth() ? QString::number(*o.depth(), 'f', 1) : tr("N/D"); }},
        {tr("Grau API"),
            [](const Oil &o) { return o.apiGravity() ? QString::number(*o.apiGravity(), 'f', 1) : tr("N/D"); }},
        {tr("Latitude"), [](const Oil &o) { return QString::number(o.latitude(), 'f', 4); }},
        {tr("Longitude"), [](const Oil &o) { return QString::number(o.longitude(), 'f', 4); }},
    };

    // clear() joga fora cabecalhos tambem (numero de amostras muda a cada
    // clique) - reconstruidos logo em seguida.
    m_comparisonTable->clear();
    m_comparisonTable->setRowCount(rows.size());
    m_comparisonTable->setColumnCount(oils.size());

    QStringList horizontalHeaders;
    for (const auto &oil : oils)
        horizontalHeaders << oil->displayName();
    m_comparisonTable->setHorizontalHeaderLabels(horizontalHeaders);

    QStringList verticalHeaders;
    for (const auto &row : rows)
        verticalHeaders << row.label;
    m_comparisonTable->setVerticalHeaderLabels(verticalHeaders);

    for (int r = 0; r < rows.size(); ++r) {
        for (int c = 0; c < oils.size(); ++c) {
            auto *item = new QTableWidgetItem(rows.at(r).value(*oils.at(c)));
            item->setTextAlignment(Qt::AlignCenter);
            m_comparisonTable->setItem(r, c, item);
        }
    }

    // Mesma correcao ja aplicada no CorrelationDialog (Planejamento.md,
    // Fase 10) - Interactive corta cabecalho longo, ResizeToContents nao.
    m_comparisonTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_comparisonTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
}

void ComparisonWidget::clearComparisonTable()
{
    m_comparisonTable->clear();
    m_comparisonTable->setRowCount(0);
    m_comparisonTable->setColumnCount(0);
}
