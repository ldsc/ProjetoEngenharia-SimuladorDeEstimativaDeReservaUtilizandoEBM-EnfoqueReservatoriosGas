#ifndef OILREPOSITORY_H
#define OILREPOSITORY_H

#include "Oil.h"

#include <QString>
#include <QVector>

class QSqlQuery;

// Camada de acesso a dados de Oil - converte operacoes sobre amostras em
// comandos SQL via DatabaseManager. Dicionario de classes: Capitulo 4 da
// monografia; estrutura: uml/classes.puml.
//
// Ownership: os Oil* retornados aqui (getOilById/getAllOils/...) sao
// alocados com "new" - o chamador e responsavel por liberar. OilService
// (proxima classe da Fase 1) e quem envolve isso em std::shared_ptr<Oil>
// pro cache, conforme convencoes do projeto; esta classe fica fiel ao Oil* que o
// uml/classes.puml declara.
class OilRepository
{
public:
    OilRepository() = default;

    bool saveOil(Oil &oil);
    bool updateOil(const Oil &oil);
    bool deleteOil(int id);

    Oil *getOilById(int id);
    QVector<Oil *> getAllOils();
    QVector<Oil *> getOilsByCountry(const QString &country);
    QVector<Oil *> getOilsByType(const QString &type);

    int getTotalCount();
    bool oilExists(int id);

    // Ultima mensagem de erro (vazio se a operacao anterior teve sucesso).
    // O uml/classes.puml so declara lastError como atributo privado; este
    // getter e o minimo pra ele servir de algo pra quem chama a classe.
    QString lastError() const { return m_lastError; }

private:
    // Executa query ja preparada/com binds feitos; em falha, guarda o erro
    // em m_lastError e retorna false. Em sucesso, limpa m_lastError. Reusado
    // por quase todo metodo publico pra nao repetir o mesmo if/else.
    bool execChecked(QSqlQuery &query);

    void bindOilFields(QSqlQuery &query, const Oil &oil) const;
    Oil *oilFromQuery(const QSqlQuery &query) const;
    QVector<Oil *> fetchOils(QSqlQuery &query);

    QString m_lastError;
};

#endif // OILREPOSITORY_H
