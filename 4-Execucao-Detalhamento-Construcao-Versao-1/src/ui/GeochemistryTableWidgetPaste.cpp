// Colagem em bloco (Ctrl+V) de GeochemistryTableWidget. Separado de
// GeochemistryTableWidget.cpp so por tamanho de arquivo (convencoes do projeto: ~150
// linhas) - mesma classe, so a metade "colar do Excel" isolada do resto
// (mesmo padrao de ExportServicePdf.cpp/OilRepositoryMapping.cpp).
#include "GeochemistryTableWidget.h"

#include <QGuiApplication>
#include <QClipboard>
#include <QKeyEvent>
#include <QRegularExpression>
#include <QTableWidget>

bool GeochemistryTableWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_table && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->matches(QKeySequence::Paste)) {
            pasteBlock();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void GeochemistryTableWidget::pasteBlock()
{
    // So as colunas de dados brutos (Ret Time..End Time) aceitam colagem
    // em bloco - Composto e sempre digitado a mao (ver header). Sem uma
    // celula valida selecionada nessa faixa (tabela ainda vazia, por
    // exemplo - nao ha linha nenhuma pra clicar antes do 1o paste), cai
    // pra Ret Time por padrao, em vez de simplesmente nao colar nada.
    const int selectedColumn = m_table->currentColumn();
    const int anchorColumn = (selectedColumn >= ColumnRetentionTime && selectedColumn <= ColumnEndTime)
        ? selectedColumn
        : ColumnRetentionTime;

    const QString clipboardText = QGuiApplication::clipboard()->text();
    if (clipboardText.isEmpty())
        return;

    // Excel copia linhas separadas por quebra de linha e colunas por
    // tabulacao; a ultima linha costuma vir vazia (quebra final) - ignorada.
    static const QRegularExpression kLineBreak(QStringLiteral("\r\n|\n|\r"));
    const QStringList lines = clipboardText.split(kLineBreak);

    for (const QString &line : lines) {
        if (line.trimmed().isEmpty())
            continue;

        const QStringList fields = line.split(QLatin1Char('\t'));

        // Cada linha colada vira uma linha NOVA (nunca sobrescreve uma
        // existente) - Composto fica vazio, usuario identifica depois.
        const int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setItem(row, ColumnCompound, new QTableWidgetItem());

        for (int i = 0; i < fields.size(); ++i) {
            const int column = anchorColumn + i;
            if (column > ColumnEndTime)
                break;
            m_table->setItem(row, column, new QTableWidgetItem(fields.at(i).trimmed()));
        }
    }
}
