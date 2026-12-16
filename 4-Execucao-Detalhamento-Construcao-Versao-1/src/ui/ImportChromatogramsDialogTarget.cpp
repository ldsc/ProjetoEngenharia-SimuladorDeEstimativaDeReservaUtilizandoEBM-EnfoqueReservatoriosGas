// Escolha de arquivos do equipamento e modo "anexar a uma amostra" de
// ImportChromatogramsDialog (ficha da amostra). Separado de
// ImportChromatogramsDialog.cpp so por tamanho de arquivo (convencoes do projeto).
#include "ImportChromatogramsDialog.h"

#include "BatchImportWorker.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

void ImportChromatogramsDialog::setTargetOil(int oilId, const QString &oilName)
{
    m_targetOilId = oilId;
    m_targetOilName = oilName;
    setWindowTitle(tr("Anexar cromatogramas a %1").arg(oilName));
    m_folderEdit->clear();
    m_intro->setText(tr("Escolha a pasta .D da injeção (ou uma pasta com várias .D) ou os arquivos do "
                          "equipamento (FID1A.ch, data.ms). Tudo entra na amostra \"%1\", qualquer que seja o "
                          "nome gravado no equipamento: a melhor injeção de cada técnica é integrada e as razões "
                          "diagnósticas são recalculadas.")
                         .arg(oilName));
}

QStringList ImportChromatogramsDialog::roots() const
{
    QStringList out;
    for (const QString &part : m_folderEdit->text().split(QLatin1Char(';'), Qt::SkipEmptyParts))
        if (!part.trimmed().isEmpty())
            out << part.trimmed();
    return out;
}

void ImportChromatogramsDialog::onBrowseFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(this, tr("Arquivos do equipamento"), roots().value(0),
        tr("Cromatogramas (*.ch *.CH *.ms *.MS);;Todos os arquivos (*)"));
    QStringList folders;
    for (const QString &file : files) {
        const QString dir = QFileInfo(file).absolutePath();
        if (!folders.contains(dir))
            folders << dir;
    }
    if (!folders.isEmpty())
        m_folderEdit->setText(folders.join(QStringLiteral("; ")));
}

// Todas as amostras lidas viram a amostra-alvo. Com mais de um nome de
// equipamento na selecao, pergunta quais sao desta amostra.
bool ImportChromatogramsDialog::retarget(ImportReport &report)
{
    if (report.samples.isEmpty())
        return false;
    QVector<ImportedSample> chosen = report.samples;
    if (report.samples.size() > 1) {
        QDialog ask(this);
        ask.setWindowTitle(tr("Quais injeções são de %1?").arg(m_targetOilName));
        auto *layout = new QVBoxLayout(&ask);
        layout->addWidget(new QLabel(tr("A seleção tem injeções de mais de uma amostra (pelo nome gravado no "
                                        "equipamento). Marque as que são de \"%1\":").arg(m_targetOilName), &ask));
        auto *list = new QListWidget(&ask);
        for (const ImportedSample &sample : report.samples) {
            auto *item = new QListWidgetItem(tr("%1 (%2 injeções)").arg(sample.code).arg(sample.runs.size()), list);
            item->setCheckState(sample.code.compare(m_targetOilName, Qt::CaseInsensitive) == 0 ? Qt::Checked
                                                                                                : Qt::Unchecked);
        }
        layout->addWidget(list);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &ask);
        connect(buttons, &QDialogButtonBox::accepted, &ask, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &ask, &QDialog::reject);
        layout->addWidget(buttons);
        if (ask.exec() != QDialog::Accepted)
            return false;
        chosen.clear();
        for (int i = 0; i < list->count(); ++i)
            if (list->item(i)->checkState() == Qt::Checked)
                chosen << report.samples.at(i);
    }
    for (ImportedSample &sample : chosen) {
        log(tr("%1 → %2").arg(sample.code, m_targetOilName));
        sample.code = m_targetOilName;
    }
    report.samples = chosen;
    return !chosen.isEmpty();
}
