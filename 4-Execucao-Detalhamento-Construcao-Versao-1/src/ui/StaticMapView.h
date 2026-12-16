#ifndef STATICMAPVIEW_H
#define STATICMAPVIEW_H

#include "MapView.h"

#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>
#include <memory>

class Oil;
class QMouseEvent;
class QPaintEvent;
class QPainter;

// Implementacao offline (padrao) de MapView - em vez de desenhar sobre
// uma imagem de mapa-mundi, desenha via QPainter puro: contorno de
// continente muito simplificado (Bloco 7, Planejamento.md - so o
// suficiente pra situar visualmente um ponto no mundo, nao pra navegacao
// de precisao) + graticule leve (linha fina, cor clara) a cada 30 graus
// de latitude/longitude, rotulos nos eixos (-180 a 180 / -90 a 90) e os
// oleos como pontos coloridos por tipo (ThemeManager::colorForOilType).
// Evita depender de um arquivo de imagem externo - problema de
// licenca/portabilidade, contra a ideia do banco portatil (convencoes do projeto);
// os contornos de continente vem embutidos como coordenadas no proprio
// codigo (continentOutlines(), StaticMapView.cpp), nao um asset externo.
//
// Projecao equiretangular (a mais simples): x = (longitude+180)/360 *
// largura; y = (90-latitude)/180 * altura.
//
// Sem diagrama formal ainda - Fase 6 (mapa, com WebMapView e MapWidget
// tambem ja implementados) fica pendente de sync no uml/classes.puml.
class StaticMapView : public QWidget, public MapView
{
    Q_OBJECT

public:
    explicit StaticMapView(QWidget *parent = nullptr);

    // Substitui o conjunto de pontos plotados. Oleos com latitude e
    // longitude ambas 0.0 (convencao: Oil::latitude()/longitude() nao sao
    // optional<double> - decisao ja fechada na Fase 1 - entao nao ha como
    // distinguir "0,0 de verdade" de "nao preenchido" pelo tipo; 0,0 fica
    // no meio do Oceano Atlantico, tratar como "nao preenchido" e uma
    // escolha pratica razoavel) sao ignorados - nao aparecem no mapa, nao
    // e erro.
    void plotOils(const QVector<std::shared_ptr<Oil>> &oils) override;

    // Realca visualmente um oleo ja plotado (contorno mais grosso) - nao
    // muda quais pontos estao plotados. oilId invalido/nao plotado so
    // limpa o realce anterior.
    void highlightOil(int oilId) override;

signals:
    // Emitido quando o usuario clica num ponto plotado - quem usa
    // conecta pra abrir a ficha da amostra (tela ainda nao existe).
    void oilClicked(int oilId);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    struct PlottedOil {
        int oilId;
        double latitude;
        double longitude;
        QString type;
    };

    QPointF projectToWidget(double latitude, double longitude) const;
    void drawContinents(QPainter &painter) const;
    void drawGraticule(QPainter &painter) const;
    void drawOils(QPainter &painter) const;

    // Contornos de continentes muito simplificados (Bloco 7,
    // Planejamento.md - "nivelar mapa offline com o padrao do mapa
    // online") - so pra dar contexto visual de posicao (nao precisa ser
    // detalhado, pedido explicito), nao pra navegacao de precisao.
    // Definido em StaticMapView.cpp junto do resto da implementacao.
    static const QVector<QVector<QPointF>> &continentOutlines();

    QVector<PlottedOil> m_plottedOils;
    int m_highlightedOilId = -1;
};

#endif // STATICMAPVIEW_H
