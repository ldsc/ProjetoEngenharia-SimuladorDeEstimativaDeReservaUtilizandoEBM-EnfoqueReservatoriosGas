// Cromatograma anexado pelo Perfil Geoquimico e depois apagado ao editar a
// amostra pela Biblioteca - mesma classe de bug do achado C1.
//
// GeochemistryService::setOilImage() (setFidImage/setMsImage, chamado por
// GeochemistryTableWidget) gravava a imagem direto via OilRepository, sem
// passar pelo OilService: o Oil do cache continuava com a imagem antiga e
// nenhum oilsChanged() era emitido. A Biblioteca abre o AddOilDialog com o
// shared_ptr do cache (OilLibraryWidget::onEditRequested ->
// OilService::getOilById), e o dialogo - desde o fix do C1 - restaura
// fidImage/msImage a partir desse objeto antes de OilRepository::updateOil()
// regravar as 14 colunas. Com o cache velho, a imagem recem-anexada era
// sobrescrita pela antiga.
//
// Reproduz o caminho real: cache ja carregado (as abas carregam no inicio),
// anexo pelo servico que a tela usa, edicao pelo dialogo de verdade.
//
// Precisa de Qt Widgets; main() forca a plataforma offscreen.

#include "AddOilDialog.h"
#include "DatabaseManager.h"
#include "GeochemistryRepository.h"
#include "GeochemistryService.h"
#include "Oil.h"
#include "OilRepository.h"
#include "OilService.h"

#include <QApplication>
#include <QByteArray>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QVariant>
#include <QtTest>

#include <memory>

class TestChromatogramAttachCache : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void anexarEDepoisEditarPelaBibliotecaPreservaAImagem_data();
    void anexarEDepoisEditarPelaBibliotecaPreservaAImagem();

private:
    static qint64 tamanhoNoBanco(int oilId, const QString &coluna)
    {
        QSqlQuery query(DatabaseManager::instance().getDatabase());
        query.prepare(QStringLiteral("SELECT length(%1) FROM oils WHERE id = :id").arg(coluna));
        query.bindValue(QStringLiteral(":id"), oilId);
        return query.exec() && query.next() ? query.value(0).toLongLong() : -1;
    }

    // PNG de verdade num arquivo - setOilImage() le o caminho do disco,
    // igual a tela depois do QFileDialog.
    QString criarImagem(const QString &nome, QRgb cor, int lado)
    {
        QImage imagem(lado, lado, QImage::Format_RGB32);
        imagem.fill(cor);
        const QString caminho = m_dir.filePath(nome);
        return imagem.save(caminho, "PNG") ? caminho : QString();
    }

    QTemporaryDir m_dir;
    int m_contador = 0;
};

void TestChromatogramAttachCache::init()
{
    QVERIFY2(m_dir.isValid(), "nao foi possivel criar o diretorio temporario");
    const QString caminho = m_dir.filePath(QStringLiteral("anexo_%1.db").arg(++m_contador));
    QVERIFY2(DatabaseManager::instance().initialize(caminho),
        qPrintable(DatabaseManager::instance().lastError()));
}

void TestChromatogramAttachCache::cleanup()
{
    DatabaseManager::instance().close();
}

void TestChromatogramAttachCache::anexarEDepoisEditarPelaBibliotecaPreservaAImagem_data()
{
    QTest::addColumn<bool>("isFid");
    QTest::addColumn<bool>("comImagemAnterior");
    QTest::newRow("FID, amostra sem imagem") << true << false;
    QTest::newRow("MS, amostra sem imagem") << false << false;
    QTest::newRow("FID, substituindo imagem antiga") << true << true;
}

void TestChromatogramAttachCache::anexarEDepoisEditarPelaBibliotecaPreservaAImagem()
{
    QFETCH(bool, isFid);
    QFETCH(bool, comImagemAnterior);
    const QString coluna = isFid ? QStringLiteral("fid_image") : QStringLiteral("ms_image");

    OilRepository oilRepo;
    OilService oilService(&oilRepo);
    GeochemistryRepository geoRepo;
    GeochemistryService geoService(&geoRepo, &oilRepo, &oilService);

    Oil original;
    original.setName(QStringLiteral("Tarball Prainha 07/2023"));
    original.setType(QStringLiteral("Derramado"));
    original.setStatus(QStringLiteral("Pendente"));
    original.setCreatedAt(QDateTime::currentDateTime());
    if (comImagemAnterior)
        original.setFidImage(QByteArray(64, '\x01'));
    QVERIFY2(oilService.addOil(original), qPrintable(oilService.lastError()));
    const int id = original.id();

    // Cache carregado antes do anexo, como na aplicacao (as abas populam os
    // combos com getAllOils() ao abrir). Referencia guardada desde antes.
    QCOMPARE(oilService.getAllOils().size(), 1);
    const std::shared_ptr<Oil> guardadoAntes = oilService.getOilById(id);

    // Anexo pelo mesmo metodo que GeochemistryTableWidget chama.
    const QString png = criarImagem(QStringLiteral("cromatograma_%1.png").arg(m_contador),
        isFid ? qRgb(20, 120, 200) : qRgb(200, 80, 20), 96);
    QVERIFY(!png.isEmpty());
    const qint64 tamanhoPng = QFileInfo(png).size();
    QVERIFY(tamanhoPng > 64);

    QSignalSpy mudancas(&oilService, &OilService::oilsChanged);
    QVERIFY2(isFid ? geoService.setFidImage(id, png) : geoService.setMsImage(id, png),
        qPrintable(geoService.lastError()));
    QCOMPARE(tamanhoNoBanco(id, coluna), tamanhoPng);

    // Edicao pela Biblioteca: OilLibraryWidget::onEditRequested pega o
    // shared_ptr do cache e abre o dialogo real; muda so o pais.
    AddOilDialog dialogo(&oilService, oilService.getOilById(id));
    QTimer watchdog;
    watchdog.setSingleShot(true);
    connect(&watchdog, &QTimer::timeout, [] {
        if (QWidget *modal = QApplication::activeModalWidget())
            modal->close();
    });
    watchdog.start(3000);
    const QList<QLineEdit *> campos = dialogo.findChildren<QLineEdit *>();
    QVERIFY(campos.size() >= 2);
    campos.at(1)->setText(QStringLiteral("Argentina")); // Nome, Pais, Bacia, Formacao - nessa ordem
    dialogo.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
    watchdog.stop();
    QCOMPARE(dialogo.result(), static_cast<int>(QDialog::Accepted));

    // O ponto do teste: a edicao foi gravada e a imagem recem-anexada
    // sobreviveu (antes do fix, voltava ao tamanho antigo: 0 ou 64 bytes).
    QSqlQuery pais(DatabaseManager::instance().getDatabase());
    QVERIFY(pais.exec(QStringLiteral("SELECT country FROM oils WHERE id = %1").arg(id)) && pais.next());
    QCOMPARE(pais.value(0).toString(), QStringLiteral("Argentina"));
    QCOMPARE(tamanhoNoBanco(id, coluna), tamanhoPng);

    // O cache foi atualizado no lugar: a referencia guardada antes do anexo
    // ve a imagem nova, e o anexo em si nao emitiu oilsChanged() (evita
    // repopular as abas e perder a amostra selecionada no Perfil Geoquimico).
    const QByteArray &noCache = isFid ? guardadoAntes->fidImage() : guardadoAntes->msImage();
    QCOMPARE(static_cast<qint64>(noCache.size()), tamanhoPng);
    QCOMPARE(mudancas.count(), 1); // so o updateOil() da edicao
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QApplication app(argc, argv);
    TestChromatogramAttachCache testCase;
    return QTest::qExec(&testCase, argc, argv);
}

#include "tst_ChromatogramAttachCache.moc"
