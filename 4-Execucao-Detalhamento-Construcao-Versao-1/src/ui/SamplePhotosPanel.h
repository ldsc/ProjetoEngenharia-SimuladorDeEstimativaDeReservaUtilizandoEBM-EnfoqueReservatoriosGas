#ifndef SAMPLEPHOTOSPANEL_H
#define SAMPLEPHOTOSPANEL_H

#include <QWidget>

class SampleGroupService;
class QComboBox;
class QListWidget;
class QListWidgetItem;

// Aba "Perfis e fotos" da ficha da amostra: fotos de campo e perfis
// (imagens de cromatograma). Ao anexar, o usuario diz de qual sinal e' o
// perfil - a legenda ganha a marca ("[F1 m/z 191] ...") e a imagem aparece
// nesse sinal na aba Cromatogramas e na ficha.
class SamplePhotosPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SamplePhotosPanel(SampleGroupService *groupService, QWidget *parent = nullptr);

    void setOil(int oilId);

signals:
    void needsSavedOil();
    void dataChanged();

private slots:
    void onAdd();
    void onRemove();
    void onOpen(QListWidgetItem *item);

private:
    void reload();

    SampleGroupService *m_groupService;
    QComboBox *m_traceCombo;
    QListWidget *m_list;
    int m_oilId = -1;
};

#endif // SAMPLEPHOTOSPANEL_H
