#include "OilService.h"
#include "OilRepository.h"

#include <memory>

OilService::OilService(OilRepository *repository, QObject *parent)
    : QObject(parent)
    , m_repository(repository)
{
}

void OilService::loadCache()
{
    if (!m_cacheLoaded)
        refreshCache();
}

void OilService::refreshCache()
{
    const QVector<Oil *> oils = m_repository->getAllOils();

    m_oilsCache.clear();
    m_cacheIndexById.clear();
    m_oilsCache.reserve(oils.size());

    for (int i = 0; i < oils.size(); ++i) {
        // Adota o Oil* que o OilRepository alocou (contrato de ownership
        // documentado la) direto no shared_ptr - sem copia extra.
        m_oilsCache.append(std::shared_ptr<Oil>(oils[i]));
        m_cacheIndexById.insert(oils[i]->id(), i);
    }

    m_cacheLoaded = true;
    m_lastError = m_repository->lastError();
}

bool OilService::reloadOil(int id)
{
    // Cache ainda nao carregado: a primeira carga ja vai ler o banco atual.
    if (!m_cacheLoaded)
        return true;

    const auto it = m_cacheIndexById.constFind(id);
    if (it == m_cacheIndexById.constEnd())
        return true;

    const std::unique_ptr<Oil> fresh(m_repository->getOilById(id));
    if (!fresh) {
        m_lastError = m_repository->lastError();
        return false;
    }

    // No lugar, nao troca o shared_ptr - mesmo racional de updateOil().
    *m_oilsCache[it.value()] = *fresh;
    m_lastError.clear();
    return true;
}

bool OilService::addOil(Oil &oil)
{
    loadCache();
    oil.setCountry(canonicalCountry(oil.country()));

    if (!m_repository->saveOil(oil)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    m_cacheIndexById.insert(oil.id(), m_oilsCache.size());
    m_oilsCache.append(std::make_shared<Oil>(oil));
    m_lastError.clear();
    emit oilsChanged();
    return true;
}

bool OilService::updateOil(const Oil &edited)
{
    loadCache();

    Oil oil = edited;
    oil.setCountry(canonicalCountry(oil.country()));

    if (!m_repository->updateOil(oil)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    // Atualiza o Oil do cache no lugar (nao troca o shared_ptr): qualquer
    // referencia que a interface ja tenha guardado passa a ver os dados
    // novos automaticamente, sem precisar buscar de novo.
    const auto it = m_cacheIndexById.constFind(oil.id());
    if (it != m_cacheIndexById.constEnd())
        *m_oilsCache[it.value()] = oil;

    m_lastError.clear();
    emit oilsChanged();
    return true;
}

bool OilService::deleteOil(int id)
{
    loadCache();

    if (!m_repository->deleteOil(id)) {
        m_lastError = m_repository->lastError();
        return false;
    }

    const auto it = m_cacheIndexById.constFind(id);
    if (it != m_cacheIndexById.constEnd()) {
        m_oilsCache.removeAt(it.value());

        // Posicoes depois do item removido mudaram - reconstroi o indice
        // inteiro. Cache de laboratorio (poucas centenas de amostras, no
        // maximo), custo desprezivel.
        m_cacheIndexById.clear();
        for (int i = 0; i < m_oilsCache.size(); ++i)
            m_cacheIndexById.insert(m_oilsCache[i]->id(), i);
    }

    m_lastError.clear();
    emit oilsChanged();
    return true;
}

std::shared_ptr<Oil> OilService::getOilById(int id)
{
    loadCache();

    const auto it = m_cacheIndexById.constFind(id);
    if (it == m_cacheIndexById.constEnd())
        return nullptr;
    return m_oilsCache.at(it.value());
}

QVector<std::shared_ptr<Oil>> OilService::getAllOils()
{
    loadCache();
    return m_oilsCache;
}
