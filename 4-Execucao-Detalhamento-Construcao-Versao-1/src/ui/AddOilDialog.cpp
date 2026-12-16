#include "AddOilDialog.h"

#include "Oil.h"
#include "OilService.h"
#include "ThemeManager.h"

#include <QComboBox>
#include <QCompleter>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace {
// Sentinela dos QDoubleSpinBox opcionais (depth/apiGravity em Oil.h sao
// optional<double>) - valor minimo mostra o texto especial em vez de um
// checkbox separado. Qualquer valor acima do minimo conta como informado.
const double kNotInformedSentinel = -1.0;

// Mesma ideia pro ano de descoberta (int puro em Oil.h, 0 = nao informado -
// convencao ja seguida por Biblioteca/Exportacao/Comparar). O minimo do
// spinbox mostra "Nao informado"; antes o minimo era 1900 e um ano 0 virava
// 1900 na tela - e era gravado assim ao salvar sem mexer no campo.
const int kFirstDiscoveryYear = 1900;
const int kYearNotInformedSentinel = kFirstDiscoveryYear - 1;

void setupOptionalSpin(QDoubleSpinBox *spin, double maxValue, const QString &notInformedText)
{
    spin->setRange(kNotInformedSentinel, maxValue);
    spin->setDecimals(1);
    spin->setSpecialValueText(notInformedText);
    spin->setValue(kNotInformedSentinel);
}

// Achado C2 da auditoria: QComboBox nao editavel ignora setCurrentText()
// com texto fora da lista e continua no item 0 - salvar sem mexer no campo
// gravava esse item no lugar do valor real da amostra. Aqui o valor que a
// amostra ja tem entra na lista (depois de um separador) antes de ser
// selecionado, qualquer que seja - fora do dominio, caixa diferente, vazio.
// Nao faz o valor passar na validacao: onSaveClicked() ainda recusa salvar
// um tipo/status invalido, so que agora avisando em vez de trocar calado.
void selectPreservingValue(QComboBox *combo, const QString &value)
{
    int index = combo->findText(value, Qt::MatchExactly | Qt::MatchCaseSensitive);
    if (index < 0) {
        combo->insertSeparator(combo->count());
        combo->addItem(value);
        index = combo->count() - 1;
    }
    combo->setCurrentIndex(index);
}
}

AddOilDialog::AddOilDialog(OilService *oilService, std::shared_ptr<Oil> oilToEdit, QWidget *parent)
    : QDialog(parent)
    , m_oilService(oilService)
    , m_editingOil(std::move(oilToEdit))
    , m_nameEdit(nullptr)
    , m_countryEdit(nullptr)
    , m_basinEdit(nullptr)
    , m_formationEdit(nullptr)
    , m_typeCombo(nullptr)
    , m_statusCombo(nullptr)
    , m_yearSpin(nullptr)
    , m_depthSpin(nullptr)
    , m_apiSpin(nullptr)
    , m_latitudeSpin(nullptr)
    , m_longitudeSpin(nullptr)
{
    setWindowTitle(m_editingOil ? tr("Editar Amostra") : tr("Nova Amostra"));
    setupUi();
    if (m_editingOil)
        populateFromOil(*m_editingOil);
}

void AddOilDialog::setupUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(ThemeManager::spacingLG(), ThemeManager::spacingLG(),
        ThemeManager::spacingLG(), ThemeManager::spacingLG());
    layout->setSpacing(ThemeManager::spacing());

    auto *form = new QFormLayout();
    form->setSpacing(ThemeManager::spacingXS());

    m_nameEdit = new QLineEdit(this);
    form->addRow(tr("Nome*:"), m_nameEdit);

    m_countryEdit = new QLineEdit(this);
    // Autocompleta com os paises ja cadastrados - junto com
    // OilService::canonicalCountry() ao salvar, evita a mesma nacao em duas
    // grafias ("Brasil" x "Brazil").
    QStringList countries;
    for (const QString &country : m_oilService->getAvailableCountries())
        countries.append(country);
    auto *countryCompleter = new QCompleter(countries, m_countryEdit);
    countryCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    countryCompleter->setFilterMode(Qt::MatchContains);
    m_countryEdit->setCompleter(countryCompleter);
    form->addRow(tr("País:"), m_countryEdit);

    m_basinEdit = new QLineEdit(this);
    form->addRow(tr("Bacia:"), m_basinEdit);

    m_formationEdit = new QLineEdit(this);
    form->addRow(tr("Formação:"), m_formationEdit);

    m_typeCombo = new QComboBox(this);
    // DE PROPOSITO fora do tr() (Fase 11, Planejamento.md - achado feito ao
    // preencher o .ts em ingles, fora da auditoria original das 45 strings):
    // currentText() e gravado direto em Oil::setType() (onSaveClicked()
    // abaixo) e comparado de volta em populateFromOil() via
    // setCurrentText(oil.type()) - dado persistido no banco, nao texto de
    // tela. Traduzir mudaria o que fica salvo e quebraria o
    // setCurrentText() pra registros ja existentes - mesma classe de risco
    // ja registrada pra Oil::status(), CorrelationDialog::selectedBase() e
    // o combo Origem (FID/MS) de GeochemistryTableWidget.
    m_typeCombo->addItems(Oil::validTypes());
    form->addRow(tr("Tipo:"), m_typeCombo);

    m_statusCombo = new QComboBox(this);
    // Mesmo motivo do m_typeCombo acima - currentText() vira Oil::setStatus().
    // Cadastro de amostra nova exige classificacao explicita, entao
    // Oil::pendingStatus() so e' oferecido em modo edicao (depois de um
    // separador). Preservar o valor que a amostra ja tem NAO depende disto
    // - e' selectPreservingValue(), em populateFromOil(), pra qualquer valor.
    for (const QString &status : Oil::validStatuses()) {
        if (status != Oil::pendingStatus())
            m_statusCombo->addItem(status);
    }
    if (m_editingOil) {
        m_statusCombo->insertSeparator(m_statusCombo->count());
        m_statusCombo->addItem(Oil::pendingStatus());
    }
    form->addRow(tr("Status:"), m_statusCombo);

    m_yearSpin = new QSpinBox(this);
    m_yearSpin->setRange(kYearNotInformedSentinel, 2100);
    m_yearSpin->setSpecialValueText(tr("Não informado"));
    // Cadastro novo comeca sem ano, igual Profundidade/Grau API - o ano
    // corrente como padrao tambem virava dado ao salvar sem mexer.
    m_yearSpin->setValue(kYearNotInformedSentinel);
    form->addRow(tr("Ano de descoberta:"), m_yearSpin);

    m_depthSpin = new QDoubleSpinBox(this);
    setupOptionalSpin(m_depthSpin, 15000.0, tr("Não informado"));
    m_depthSpin->setSuffix(tr(" m"));
    form->addRow(tr("Profundidade:"), m_depthSpin);

    m_apiSpin = new QDoubleSpinBox(this);
    setupOptionalSpin(m_apiSpin, 100.0, tr("Não informado"));
    m_apiSpin->setSuffix(QStringLiteral("°"));
    form->addRow(tr("Grau API:"), m_apiSpin);

    // Nao optional em Oil.h (double simples) - 0.0/0.0 ja e "sem
    // localizacao" pra StaticMapView, entao nao precisa de sentinela.
    m_latitudeSpin = new QDoubleSpinBox(this);
    m_latitudeSpin->setRange(-90.0, 90.0);
    m_latitudeSpin->setDecimals(4);
    form->addRow(tr("Latitude:"), m_latitudeSpin);

    m_longitudeSpin = new QDoubleSpinBox(this);
    m_longitudeSpin->setRange(-180.0, 180.0);
    m_longitudeSpin->setDecimals(4);
    form->addRow(tr("Longitude:"), m_longitudeSpin);

    layout->addLayout(form);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    m_buttons->button(QDialogButtonBox::Save)->setText(tr("Salvar"));
    connect(m_buttons, &QDialogButtonBox::accepted, this, &AddOilDialog::onSaveClicked);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttons);
}

void AddOilDialog::populateFromOil(const Oil &oil)
{
    m_nameEdit->setText(oil.name());
    m_countryEdit->setText(oil.country());
    m_basinEdit->setText(oil.basin());
    m_formationEdit->setText(oil.formation());
    selectPreservingValue(m_typeCombo, oil.type());
    selectPreservingValue(m_statusCombo, oil.status());
    m_yearSpin->setValue(oil.discoveryYear() >= kFirstDiscoveryYear
        ? oil.discoveryYear()
        : kYearNotInformedSentinel);
    m_depthSpin->setValue(oil.depth().value_or(kNotInformedSentinel));
    m_apiSpin->setValue(oil.apiGravity().value_or(kNotInformedSentinel));
    m_latitudeSpin->setValue(oil.latitude());
    m_longitudeSpin->setValue(oil.longitude());
}

Oil AddOilDialog::buildOilFromForm() const
{
    Oil oil;
    oil.setName(m_nameEdit->text().trimmed());
    oil.setCountry(m_countryEdit->text().trimmed());
    oil.setBasin(m_basinEdit->text().trimmed());
    oil.setFormation(m_formationEdit->text().trimmed());
    oil.setType(m_typeCombo->currentText());
    oil.setStatus(m_statusCombo->currentText());
    oil.setDiscoveryYear(m_yearSpin->value() > kYearNotInformedSentinel ? m_yearSpin->value() : 0);
    oil.setDepth(m_depthSpin->value() > kNotInformedSentinel
        ? std::optional<double>(m_depthSpin->value())
        : std::nullopt);
    oil.setApiGravity(m_apiSpin->value() > kNotInformedSentinel
        ? std::optional<double>(m_apiSpin->value())
        : std::nullopt);
    oil.setLatitude(m_latitudeSpin->value());
    oil.setLongitude(m_longitudeSpin->value());
    return oil;
}

void AddOilDialog::setEmbedded()
{
    m_embedded = true;
    setWindowFlags(Qt::Widget);
    m_buttons->hide();
}

void AddOilDialog::reject()
{
    if (!m_embedded)
        QDialog::reject();
}

void AddOilDialog::onSaveClicked()
{
    if (save())
        accept();
}

bool AddOilDialog::save()
{
    Oil oil = buildOilFromForm();
    if (oil.name().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Dados incompletos"), tr("Informe ao menos o nome da amostra."));
        return false;
    }
    // So acontece com valor preservado por selectPreservingValue() - os
    // itens normais dos combos ja vem de Oil::validTypes()/validStatuses().
    if (!oil.isValid()) {
        QMessageBox::warning(this, tr("Valor fora do domínio"),
            tr("A amostra tem tipo \"%1\" e status \"%2\", e ao menos um deles não é um "
               "valor válido. O valor original foi mantido na tela para você decidir: "
               "escolha um item da lista antes de salvar.")
                .arg(oil.type(), oil.status()));
        return false;
    }

    bool ok = false;
    if (m_editingOil) {
        oil.setId(m_editingOil->id());
        oil.setCreatedAt(m_editingOil->createdAt());
        // Cromatogramas nao fazem parte deste formulario (ver cabecalho) -
        // buildOilFromForm() devolve fidImage/msImage vazios. Como
        // OilRepository::updateOil() regrava as 14 colunas sem excecao,
        // salvar sem restaurar aqui apagaria os BLOBs de FID/MS da amostra
        // (bug real: editar qualquer campo destruia os dois cromatogramas).
        // Restaura so o que ja estava gravado - amostra que nunca recebeu
        // imagem continua salvando vazio. A gestao em si continua no
        // GeochemistryTableWidget, este dialogo so nao pode apagar.
        oil.setFidImage(m_editingOil->fidImage());
        oil.setMsImage(m_editingOil->msImage());
        ok = m_oilService->updateOil(oil);
    } else {
        oil.setCreatedAt(QDateTime::currentDateTime());
        ok = m_oilService->addOil(oil);
    }

    if (!ok) {
        QMessageBox::warning(this, tr("Erro ao salvar"), m_oilService->lastError());
        return false;
    }
    m_editingOil = m_oilService->getOilById(oil.id());
    return true;
}
