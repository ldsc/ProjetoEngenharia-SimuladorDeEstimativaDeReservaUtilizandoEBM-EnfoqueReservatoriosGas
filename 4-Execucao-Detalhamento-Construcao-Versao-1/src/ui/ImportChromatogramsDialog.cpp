#include "ImportChromatogramsDialog.h"

#include "BatchImportWorker.h"
#include "ProfileIntegrationService.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QThread>
#include <QVBoxLayout>

namespace {
const QString kLastFolderKey = QStringLiteral("import/lastChromatogramFolder");
}

ImportChromatogramsDialog::ImportChromatogramsDialog(ProfileIntegrationService *integrationService, QWidget *parent)
    : QDialog(parent)
    , m_integrationService(integrationService)
{
    setWindowTitle(tr("Importar pasta de cromatogramas"));
    resize(760, 520);
    auto *layout = new QVBoxLayout(this);
    m_intro = new QLabel(tr("Escolha a pasta do computador do GC-FID/GC-MS. Todas as pastas .D (inclusive em "
                                "subpastas) são lidas: a amostra é reconhecida pelo nome gravado no equipamento, "
                                "cada injeção fica registrada com operador e data, a melhor injeção de cada amostra "
                                "é integrada e as razões diagnósticas são calculadas. Brancos e full scan só ficam "
                                "registrados. Reimportar a mesma pasta atualiza, não duplica."), this);
    m_intro->setWordWrap(true);
    layout->addWidget(m_intro);
    auto *row = new QHBoxLayout();
    m_folderEdit = new QLineEdit(QSettings().value(kLastFolderKey).toString(), this);
    auto *browse = new QPushButton(tr("Pasta..."), this);
    connect(browse, &QPushButton::clicked, this, &ImportChromatogramsDialog::onBrowse);
    auto *files = new QPushButton(tr("Arquivos..."), this);
    files->setToolTip(tr("Arquivos do equipamento (FID1A.ch, data.ms...): entra a pasta .D de cada um."));
    connect(files, &QPushButton::clicked, this, &ImportChromatogramsDialog::onBrowseFiles);
    row->addWidget(m_folderEdit, 1);
    row->addWidget(browse);
    row->addWidget(files);
    layout->addLayout(row);
    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 1);
    m_progress->setValue(0);
    layout->addWidget(m_progress);
    m_statusLabel = new QLabel(this);
    layout->addWidget(m_statusLabel);
    m_log = new QPlainTextEdit(this);
    m_log->setReadOnly(true);
    layout->addWidget(m_log, 1);
    auto *buttons = new QHBoxLayout();
    buttons->addStretch();
    m_startButton = new QPushButton(tr("Importar"), this);
    m_cancelButton = new QPushButton(tr("Cancelar"), this);
    m_closeButton = new QPushButton(tr("Fechar"), this);
    m_cancelButton->setEnabled(false);
    connect(m_startButton, &QPushButton::clicked, this, &ImportChromatogramsDialog::onStart);
    connect(m_cancelButton, &QPushButton::clicked, this, &ImportChromatogramsDialog::onCancel);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::accept);
    buttons->addWidget(m_startButton);
    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_closeButton);
    layout->addLayout(buttons);
}

ImportChromatogramsDialog::~ImportChromatogramsDialog()
{
    if (m_thread) {
        m_worker->cancel();
        m_thread->quit();
        m_thread->wait();
    }
}

void ImportChromatogramsDialog::setFolder(const QString &folder, bool start)
{
    m_folderEdit->setText(folder);
    if (start)
        QMetaObject::invokeMethod(this, &ImportChromatogramsDialog::onStart, Qt::QueuedConnection);
}

void ImportChromatogramsDialog::onBrowse()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Pasta dos cromatogramas"), m_folderEdit->text());
    if (!dir.isEmpty())
        m_folderEdit->setText(dir);
}

void ImportChromatogramsDialog::log(const QString &line)
{
    m_log->appendPlainText(line);
}

void ImportChromatogramsDialog::onStart()
{
    const QStringList folders = roots();
    for (const QString &folder : folders)
        if (!QDir(folder).exists()) {
            m_statusLabel->setText(tr("Pasta não encontrada: %1").arg(folder));
            return;
        }
    if (folders.isEmpty()) {
        m_statusLabel->setText(tr("Escolha uma pasta que exista."));
        return;
    }
    const QString folder = folders.join(QStringLiteral("; "));
    if (m_targetOilId < 0)
        QSettings().setValue(kLastFolderKey, folder);
    m_startButton->setEnabled(false);
    m_closeButton->setEnabled(false);
    m_cancelButton->setEnabled(true);
    m_log->clear();
    log(tr("Lendo %1 ...").arg(folder));
    m_thread = new QThread(this);
    m_worker = new BatchImportWorker(folders);
    m_worker->moveToThread(m_thread);
    connect(m_thread, &QThread::started, m_worker, &BatchImportWorker::run);
    connect(m_worker, &BatchImportWorker::progress, this, &ImportChromatogramsDialog::onProgress, Qt::QueuedConnection);
    connect(m_worker, &BatchImportWorker::finished, this, &ImportChromatogramsDialog::onWorkerFinished, Qt::QueuedConnection);
    connect(m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    m_thread->start();
}

void ImportChromatogramsDialog::onCancel()
{
    if (m_worker)
        m_worker->cancel();
    m_statusLabel->setText(tr("Cancelando..."));
}

void ImportChromatogramsDialog::onProgress(int done, int total, const QString &label)
{
    m_progress->setRange(0, std::max(total, 1));
    m_progress->setValue(done);
    m_statusLabel->setText(label);
}

void ImportChromatogramsDialog::onWorkerFinished()
{
    ImportReport report = m_worker->report();
    m_thread->quit();
    m_thread->wait();
    m_thread->deleteLater();
    m_thread = nullptr;
    m_worker = nullptr;
    m_cancelButton->setEnabled(false);
    if (report.cancelled) {
        log(tr("Importação cancelada - nada foi gravado no banco."));
        m_statusLabel->setText(tr("Cancelado."));
        m_startButton->setEnabled(true);
        m_closeButton->setEnabled(true);
        return;
    }
    log(tr("%1 pastas .D encontradas; %2 brancos ignorados; %3 amostras reconhecidas.")
            .arg(report.foldersFound).arg(report.blanks).arg(report.samples.size()));
    if (m_targetOilId >= 0 && !retarget(report)) {
        log(tr("Nada foi anexado."));
        m_statusLabel->setText(tr("Nada anexado."));
        m_startButton->setEnabled(true);
        m_closeButton->setEnabled(true);
        return;
    }
    m_statusLabel->setText(tr("Gravando no banco..."));
    ImportSummary summary;
    QElapsedTimer timer;
    timer.start();
    const bool ok = m_integrationService->persist(report, summary, [this](int done, int total) {
        m_progress->setRange(0, std::max(total, 1));
        m_progress->setValue(done);
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    });
    if (!ok) {
        log(tr("ERRO ao gravar (nada foi gravado): %1").arg(m_integrationService->lastError()));
    } else {
        log(tr("Amostras novas: %1 · atualizadas: %2").arg(summary.samplesCreated).arg(summary.samplesUpdated));
        if (!summary.typesSuggested.isEmpty()) {
            QStringList parts;
            for (auto it = summary.typesSuggested.constBegin(); it != summary.typesSuggested.constEnd(); ++it)
                parts << QStringLiteral("%1 %2").arg(it.value()).arg(it.key());
            log(tr("Tipo sugerido pelos cromatogramas (amostras novas fora do padrão de código): %1 - confira na aba "
                   "Classificação.")
                    .arg(parts.join(QStringLiteral(", "))));
        }
        log(tr("Injeções registradas: %1 · integradas: %2 · razões registradas: %3")
                .arg(summary.runsRegistered).arg(summary.runsIntegrated).arg(summary.ratiosRegistered));
        if (report.duplicates > 0)
            log(tr("Cópias idênticas ignoradas: %1 (só a primeira de cada foi importada).").arg(report.duplicates));
        if (!summary.similarities.isEmpty()) {
            log(tr("Semelhança com o banco (razões de biomarcadores; %1 amostras novas com GC-MS integrado) - só "
                   "indicação, o tipo e a bacia não são alterados:").arg(summary.similarities.size()));
            for (const QString &line : summary.similarities)
                log(QStringLiteral("  - ") + line);
        }
        for (const QString &m : report.messages)
            log(tr("Aviso: %1").arg(m));
        if (!summary.warnings.isEmpty()) {
            log(tr("Avisos da integração (%1):").arg(summary.warnings.size()));
            for (const QString &w : summary.warnings)
                log(QStringLiteral("  - ") + w);
        }
    }
    m_progress->setValue(m_progress->maximum());
    m_statusLabel->setText(ok ? tr("Concluído em %1 s.").arg(timer.elapsed() / 1000.0, 0, 'f', 1) : tr("Falhou."));
    m_startButton->setEnabled(true);
    m_closeButton->setEnabled(true);
}
