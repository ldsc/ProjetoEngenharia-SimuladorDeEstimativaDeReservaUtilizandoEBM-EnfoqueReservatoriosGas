#ifndef OILSERVICE_H
#define OILSERVICE_H

#include "Oil.h"
#include "OilFilter.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QVector>
#include <memory>

class OilRepository;

// Gerencia o ciclo de vida das amostras de oleo, combinando um cache em
// memoria com a persistencia via OilRepository. Dicionario de classes:
// Capitulo 4 da monografia; estrutura: uml/classes.puml.
//
// Cache com std::shared_ptr<Oil>, nao Oil* cru (convencoes do projeto) - e nao e so o
// atributo interno oilsCache: os metodos publicos que devolvem amostras do
// cache (getOilById/getAllOils/searchOils/getOilsFiltered) tambem devolvem
// shared_ptr<Oil>, senao quem chama esses metodos (a interface) guardaria
// um ponteiro que fica pendurado no primeiro refreshCache() depois.
//
// updateOil() atualiza o Oil do cache no lugar (via *ponteiro = oil), em
// vez de troca-lo por um shared_ptr novo - assim qualquer shared_ptr que a
// interface ja tenha guardado de uma chamada anterior reflete a alteracao
// automaticamente, sem precisar buscar de novo.
//
// QObject (unico Q_OBJECT hoje em core/ - resto do dominio e Qt-flavored
// C++ mas nao QObject) so pra emitir oilsChanged(): antes, so as 4 abas
// com botao "Atualizar" (Biblioteca/Mapa/Estatisticas/Dashboard) refletiam
// mudanca de oleo, e mesmo essas so sob clique manual - as outras 5
// (Comparar/Classificacao/Perfil Geoquimico/Relatorios/Analise
// Multivariada) so atualizavam numa troca de banco (MainWindow::
// refreshAllTabs(), MainWindowRefresh.cpp). Um oleo cadastrado na
// Biblioteca nao aparecia no combo de Comparar ate reiniciar o programa -
// bug real, achado rodando com banco grande (58+ amostras). Ponto unico de
// emissao aqui (em vez de instrumentar cada callsite nos widgets) porque
// OilService::addOil/updateOil/deleteOil ja e o unico lugar por onde toda
// mutacao de Oil passa, inclusive a que ClassificationWidget faz via
// updateOil() - MergeService e excecao deliberada (escreve direto via SQL,
// bypassando o cache; MainWindow::onMergeDatabase() ja chama
// refreshAllTabs() explicitamente depois, MainWindowMenuBar.cpp).
class OilService : public QObject
{
    Q_OBJECT

public:
    // repository nao e dono - quem cria o OilService e responsavel pelo
    // ciclo de vida do OilRepository (mesma relacao "usa" do uml/classes.puml).
    explicit OilService(OilRepository *repository, QObject *parent = nullptr);

    void loadCache();
    void refreshCache();

    // Rele a amostra id do banco e atualiza o Oil do cache no lugar (mesmo
    // shared_ptr, igual updateOil()), SEM emitir oilsChanged(). Para quem
    // grava campos de Oil por fora deste servico - hoje so
    // GeochemistryService::setOilImage(), que anexa FID/MS: sem isto o cache
    // ficava com a imagem antiga, e editar a amostra pela Biblioteca
    // (AddOilDialog restaura as imagens a partir do cache) apagava o
    // cromatograma recem-anexado. Sem sinal de proposito: repopular as abas
    // faria o Perfil Geoquimico perder a amostra selecionada, e nenhuma aba
    // exibe as imagens a partir do cache. Nada a fazer (true) se o cache
    // ainda nao foi carregado ou se id nao esta nele; false so se a leitura
    // falhar.
    bool reloadOil(int id);

    bool addOil(Oil &oil);
    bool updateOil(const Oil &oil);
    bool deleteOil(int id);

    std::shared_ptr<Oil> getOilById(int id);
    QVector<std::shared_ptr<Oil>> getAllOils();
    QVector<std::shared_ptr<Oil>> searchOils(const QString &term);
    QVector<std::shared_ptr<Oil>> getOilsFiltered(const OilFilter &filter);

    QVector<QString> getAvailableCountries();

    // Grafia canonica de um pais digitado: sem diferenca de caixa, acento ou
    // espacos extras; sinonimo conhecido entre idiomas vira a grafia do
    // projeto ("Brasil" -> "Brazil" - paises em ingles, igual aos demais do
    // banco); se ja existir no cache um pais equivalente, devolve a grafia
    // gravada; senao, o proprio texto sem espacos extras. addOil()/updateOil()
    // aplicam isto antes de gravar - antes "Brasil" (31 amostras do TCC) e
    // "Brazil" (3 de Peters) apareciam como dois paises nas Estatisticas.
    QString canonicalCountry(const QString &country);
    QVector<QString> getAvailableTypes();
    QVector<QString> getAvailableStatuses();
    QVector<QString> getAvailableBasins();
    QVector<QString> getAvailableFormations();

    // Ver racional em OilRepository::lastError() - mesmo caso aqui.
    QString lastError() const { return m_lastError; }

signals:
    // Emitido ao fim de addOil()/updateOil()/deleteOil() bem-sucedidos.
    // MainWindow conecta direto a refreshAllTabs() (MainWindowMenuBar.cpp)
    // - toda aba com refresh() passa a se atualizar sozinha, nao so numa
    // troca de banco. Reentrancia e segura: os 3 metodos so emitem depois
    // de ja terem atualizado m_oilsCache/m_cacheIndexById, entao um
    // refreshCache() disparado sincronamente pelo slot (conexao direta,
    // mesma thread) so re-busca do banco um estado que ja inclui a
    // mudanca - nao ha nada pendente pra corromper.
    void oilsChanged();

private:
    bool matchesFilter(const Oil &oil, const OilFilter &filter) const;
    QVector<QString> distinctValues(QString (Oil::*getter)() const) const;

    OilRepository *m_repository;
    QVector<std::shared_ptr<Oil>> m_oilsCache;
    bool m_cacheLoaded = false;
    QMap<int, int> m_cacheIndexById;
    QString m_lastError;
};

#endif // OILSERVICE_H
