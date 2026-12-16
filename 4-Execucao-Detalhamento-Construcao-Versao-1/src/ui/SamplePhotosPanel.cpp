#include "SamplePhotosPanel.h"

#include "ChromatogramsWidget.h"
#include "SampleGroupService.h"

#include <QComboBox>
#include <QDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

SamplePhotosPanel::SamplePhotosPanel(SampleGroupService *groupService, QWidget *parent)
    : QWidget(parent)
    , m_groupService(groupService)
{
    auto *layout = new QVBoxLayout(this);
    auto *note = new QLabel(tr("Perfil de cromatograma: escolha o sinal antes de anexar, e a imagem aparece nesse "
                               "sinal na aba Cromatogramas. Foto de campo: \"Sem sinal\". Duplo clique amplia."), this);
    note->setWordWrap(true);
    layout->addWidget(note);
    auto *row = new QHBoxLayout();
    row->addWidget(new QLabel(tr("Sinal da imagem:"), this));
    m_traceCombo = new QComboBox(this);
    m_traceCombo->addItem(tr("Sem sinal (foto de campo)"));
    for (const auto &option : ChromatogramsWidget::traceOptions())
        m_traceCombo->addItem(option.label);
    row->addWidget(m_traceCombo, 1);
    auto *add = new QPushButton(tr("Anexar imagem..."), this);
    auto *remove = new QPushButton(tr("Remover"), this);
    connect(add, &QPushButton::clicked, this, &SamplePhotosPanel::onAdd);
    connect(remove, &QPushButton::clicked, this, &SamplePhotosPanel::onRemove);
    row->addWidget(add);
    row->addWidget(remove);
    layout->addLayout(row);
    m_list = new QListWidget(this);
    m_list->setViewMode(QListView::IconMode);
    m_list->setIconSize(QSize(260, 180));
    m_list->setResizeMode(QListView::Adjust);
    m_list->setWordWrap(true);
    connect(m_list, &QListWidget::itemDoubleClicked, this, &SamplePhotosPanel::onOpen);
    layout->addWidget(m_list, 1);
}

void SamplePhotosPanel::setOil(int oilId)
{
    m_oilId = oilId;
    reload();
}

void SamplePhotosPanel::reload()
{
    m_list->clear();
    if (m_oilId < 0)
        return;
    for (const OilPhoto &photo : m_groupService->getPhotos(m_oilId)) {
        QPixmap pixmap;
        pixmap.loadFromData(photo.image);
        auto *item = new QListWidgetItem(
            QIcon(pixmap.scaled(520, 360, Qt::KeepAspectRatio, Qt::SmoothTransformation)), photo.caption, m_list);
        item->setData(Qt::UserRole, photo.id);
        item->setData(Qt::UserRole + 1, photo.image);
        item->setToolTip(photo.caption);
    }
}

void SamplePhotosPanel::onAdd()
{
    if (m_oilId < 0)
        emit needsSavedOil();
    if (m_oilId < 0)
        return;
    const QStringList paths = QFileDialog::getOpenFileNames(this, tr("Imagens da amostra"), QString(),
        tr("Imagens (*.jpg *.jpeg *.png *.JPG *.JPEG *.PNG)"));
    QString tag;
    if (m_traceCombo->currentIndex() > 0) {
        const auto option = ChromatogramsWidget::traceOptions().value(m_traceCombo->currentIndex() - 1);
        tag = SampleGroupService::traceTag(option.technique, option.fraction, option.channel) + QLatin1Char(' ');
    }
    for (const QString &path : paths)
        if (!m_groupService->addPhoto(m_oilId, path, tag + QFileInfo(path).fileName()))
            QMessageBox::warning(this, tr("Imagem"), m_groupService->lastError());
    reload();
    emit dataChanged();
}

void SamplePhotosPanel::onRemove()
{
    const QListWidgetItem *item = m_list->currentItem();
    if (!item)
        return;
    m_groupService->deletePhoto(item->data(Qt::UserRole).toInt());
    reload();
    emit dataChanged();
}

void SamplePhotosPanel::onOpen(QListWidgetItem *item)
{
    QDialog view(this);
    view.setWindowTitle(item->text());
    view.resize(1000, 700);
    auto *layout = new QVBoxLayout(&view);
    auto *scroll = new QScrollArea(&view);
    auto *label = new QLabel(&view);
    QPixmap pixmap;
    pixmap.loadFromData(item->data(Qt::UserRole + 1).toByteArray());
    label->setPixmap(pixmap.width() < 960 ? pixmap.scaledToWidth(960, Qt::SmoothTransformation) : pixmap);
    scroll->setWidget(label);
    layout->addWidget(scroll);
    view.exec();
}
