#include "OilSheetDialog.h"

#include "AddOilDialog.h"
#include "Oil.h"
#include "OilService.h"
#include "SamplePhotosPanel.h"
#include "SampleRatiosPanel.h"
#include "SampleRunsPanel.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

OilSheetDialog::OilSheetDialog(OilService *oilService, GeochemistryService *geochemistryService,
    ProfileIntegrationService *integrationService, SampleGroupService *groupService, std::shared_ptr<Oil> oil,
    QWidget *parent)
    : QDialog(parent)
    , m_oilService(oilService)
    , m_oil(std::move(oil))
{
    resize(1100, 760);
    auto *layout = new QVBoxLayout(this);
    m_header = new QLabel(this);
    m_header->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 600;"));
    layout->addWidget(m_header);
    m_tabs = new QTabWidget(this);
    m_form = new AddOilDialog(oilService, m_oil, m_tabs);
    m_form->setEmbedded();
    m_runs = new SampleRunsPanel(integrationService, geochemistryService, groupService, m_tabs);
    m_photos = new SamplePhotosPanel(groupService, m_tabs);
    m_ratios = new SampleRatiosPanel(geochemistryService, m_tabs);
    m_tabs->addTab(m_form, tr("Ficha"));
    m_tabs->addTab(m_runs, tr("Cromatogramas"));
    m_tabs->addTab(m_photos, tr("Perfis e fotos"));
    m_tabs->addTab(m_ratios, tr("Razões e compostos"));
    layout->addWidget(m_tabs, 1);
    connect(m_runs, &SampleRunsPanel::needsSavedOil, this, &OilSheetDialog::ensureSaved);
    connect(m_photos, &SamplePhotosPanel::needsSavedOil, this, &OilSheetDialog::ensureSaved);
    connect(m_runs, &SampleRunsPanel::dataChanged, this, &OilSheetDialog::reloadPanels);
    connect(m_photos, &SamplePhotosPanel::dataChanged, this, &OilSheetDialog::reloadPanels);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Save)->setText(tr("Salvar ficha"));
    buttons->button(QDialogButtonBox::Close)->setText(tr("Fechar"));
    connect(buttons, &QDialogButtonBox::accepted, this, &OilSheetDialog::onSave);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    layout->addWidget(buttons);
    reloadPanels();
}

void OilSheetDialog::setCurrentTab(Tab tab)
{
    m_tabs->setCurrentIndex(tab);
}

void OilSheetDialog::onSave()
{
    if (m_form->save()) {
        m_oil = m_form->savedOil();
        reloadPanels();
        m_header->setText(m_header->text() + tr("  ✓ salva"));
    }
}

// Cadastro novo: anexar cromatograma ou imagem precisa da amostra no banco.
void OilSheetDialog::ensureSaved()
{
    if (m_oil)
        return;
    if (QMessageBox::question(this, tr("Salvar a ficha"),
            tr("Para anexar, a amostra precisa estar salva. Salvar a ficha agora?"))
        != QMessageBox::Yes)
        return;
    if (m_form->save()) {
        m_oil = m_form->savedOil();
        reloadPanels();
    }
}

void OilSheetDialog::reloadPanels()
{
    if (m_oil)
        m_oil = m_oilService->getOilById(m_oil->id());
    const int id = m_oil ? m_oil->id() : -1;
    m_runs->setOil(id, m_oil ? m_oil->name() : QString());
    m_photos->setOil(id);
    m_ratios->setOil(id);
    updateHeader();
}

void OilSheetDialog::updateHeader()
{
    setWindowTitle(m_oil ? tr("Ficha - %1").arg(m_oil->name()) : tr("Nova amostra"));
    m_header->setText(m_oil ? tr("%1 — %2 · %3").arg(m_oil->name(), m_oil->type(), m_oil->status())
                            : tr("Nova amostra (preencha a ficha e salve)"));
}
