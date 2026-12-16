#ifndef MAPVIEW_H
#define MAPVIEW_H

#include <QVector>
#include <memory>

class Oil;

// Interface do mapa de origem das amostras. Classe abstrata pura - sem
// herdar de QObject: quem implementa (StaticMapView, e futuramente
// WebMapView) herda de QWidget pra desenhar/receber eventos, e o Qt nao
// permite duas bases QObject na mesma hierarquia (moc). O sinal de clique
// num ponto (oilClicked) fica declarado em cada implementacao, nao aqui.
//
// Mapa hibrido (Planejamento.md, Fase 6): StaticMapView e o padrao
// (offline, sem depender de imagem de mapa-mundi externa - problema de
// licenca/portabilidade, contra a ideia do banco portatil, convencoes do projeto);
// WebMapView (online, QtWebEngine, opcional) fica pra depois. A escolha
// entre as duas e feita em tempo de execucao conforme conectividade,
// nunca abrindo mao do caminho offline.
class MapView
{
public:
    virtual ~MapView() = default;

    // Oleos sem latitude/longitude preenchida (convencao: ambas 0.0 - ver
    // StaticMapView::plotOils) nao aparecem no mapa; isso nao e erro, so
    // nao ha o que plotar.
    virtual void plotOils(const QVector<std::shared_ptr<Oil>> &oils) = 0;

    virtual void highlightOil(int oilId) = 0;
};

#endif // MAPVIEW_H
