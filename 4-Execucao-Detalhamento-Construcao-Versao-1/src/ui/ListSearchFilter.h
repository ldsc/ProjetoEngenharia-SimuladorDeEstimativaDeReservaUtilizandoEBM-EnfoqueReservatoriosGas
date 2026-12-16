#ifndef LISTSEARCHFILTER_H
#define LISTSEARCHFILTER_H

#include <QLineEdit>
#include <QListWidget>
#include <QObject>

// Campo "Buscar amostra..." que esconde as linhas da lista que nao contem
// o texto (sem diferenciar maiusculas). As marcacoes das linhas escondidas
// continuam valendo - so a visao muda. Usado nas listas com checkbox de
// Comparar, Analise Multivariada e Cromatogramas, que com a colecao
// inteira do laboratorio passam de mil amostras.
namespace ListSearchFilter {

inline void apply(QListWidget *list, const QString &text)
{
    const QString needle = text.trimmed();
    for (int row = 0; row < list->count(); ++row) {
        QListWidgetItem *item = list->item(row);
        item->setHidden(!needle.isEmpty() && !item->text().contains(needle, Qt::CaseInsensitive));
    }
}

inline QLineEdit *create(QListWidget *list, QWidget *parent)
{
    auto *edit = new QLineEdit(parent);
    edit->setPlaceholderText(QObject::tr("Buscar amostra..."));
    edit->setClearButtonEnabled(true);
    QObject::connect(edit, &QLineEdit::textChanged, list, [list](const QString &text) { apply(list, text); });
    return edit;
}

} // namespace ListSearchFilter

#endif // LISTSEARCHFILTER_H
