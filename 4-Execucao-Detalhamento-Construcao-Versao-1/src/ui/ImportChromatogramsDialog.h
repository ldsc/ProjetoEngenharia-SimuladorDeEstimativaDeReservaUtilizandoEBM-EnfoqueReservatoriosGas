#ifndef IMPORTCHROMATOGRAMSDIALOG_H
#define IMPORTCHROMATOGRAMSDIALOG_H

#include <QDialog>

class BatchImportWorker;
struct ImportReport;
class ProfileIntegrationService;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QThread;

// "Importar pasta de cromatogramas": o usuario aponta a pasta do
// computador do GC-FID/GC-MS (com subpastas, centenas de .D) e o programa
// identifica as amostras, registra todas as injecoes com operador e data,
// integra as escolhidas e grava compostos e razoes. Leitura e integracao
// rodam numa QThread (BatchImportWorker) com barra de progresso e botao
// Cancelar; a gravacao no banco vem depois, na thread principal
// (ProfileIntegrationService::persist), numa transacao so. Aceita tambem
// arquivos do equipamento (FID1A.ch, data.ms): entra a pasta .D de cada um.
// ImportChromatogramsDialogTarget.cpp: escolha de arquivos e modo "anexar
// a uma amostra" (ficha da amostra).
class ImportChromatogramsDialog : public QDialog
{
    Q_OBJECT

public:
    ImportChromatogramsDialog(ProfileIntegrationService *integrationService, QWidget *parent = nullptr);
    ~ImportChromatogramsDialog() override;

    // Para abrir ja com a pasta preenchida (e iniciar sozinho, se start).
    void setFolder(const QString &folder, bool start = false);
    // Ficha da amostra: tudo o que for lido entra NESTA amostra, qualquer
    // que seja o nome gravado no equipamento (com mais de um nome na
    // selecao, o usuario escolhe quais sao dela).
    void setTargetOil(int oilId, const QString &oilName);

private slots:
    void onBrowse();
    void onBrowseFiles();
    void onStart();
    void onCancel();
    void onProgress(int done, int total, const QString &label);
    void onWorkerFinished();

private:
    void log(const QString &line);
    QStringList roots() const;
    bool retarget(ImportReport &report);

    ProfileIntegrationService *m_integrationService;
    QLabel *m_intro;
    QLineEdit *m_folderEdit;
    QProgressBar *m_progress;
    QLabel *m_statusLabel;
    QPlainTextEdit *m_log;
    QPushButton *m_startButton;
    QPushButton *m_cancelButton;
    QPushButton *m_closeButton;
    QThread *m_thread = nullptr;
    BatchImportWorker *m_worker = nullptr;
    int m_targetOilId = -1;
    QString m_targetOilName;
};

#endif // IMPORTCHROMATOGRAMSDIALOG_H
