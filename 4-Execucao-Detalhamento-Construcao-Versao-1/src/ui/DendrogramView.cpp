#include "DendrogramView.h"

#include "ThemeManager.h"

#include <QColor>
#include <QFontMetrics>
#include <QPainter>
#include <QPen>

#include <algorithm>

namespace {
// Paleta de cor por cluster (1..k, cicla se k > tamanho da paleta) -
// tons deliberadamente DIFERENTES do verde/laranja de
// ThemeManager::colorForOilType() (Natural/Derramado), pra não confundir
// "cor = tipo" (gráfico de PCA) com "cor = cluster do dendrograma" -
// dimensões diferentes, mesma amostra pode ter qualquer combinação.
const QVector<QColor> kClusterPalette = {
    QColor(0x00, 0x7A, 0xFF), // azul
    QColor(0xAF, 0x52, 0xDE), // roxo
    QColor(0xFF, 0x3B, 0x30), // vermelho
    QColor(0x5A, 0xC8, 0xFA), // azul claro
    QColor(0xC0, 0x8B, 0x00), // dourado escuro
    QColor(0xFF, 0x2D, 0x92), // rosa
    QColor(0x5E, 0x5C, 0xE6), // indigo
    QColor(0x8E, 0x8E, 0x93), // cinza
};
}

DendrogramView::DendrogramView(QWidget *parent)
    : QWidget(parent)
{
    clear();
}

void DendrogramView::clear(const QString &message)
{
    m_emptyMessage = message.isEmpty()
        ? tr("Escolha o método de ligação e clique em \"Gerar Dendrograma\"")
        : message;
    m_nodes.clear();
    m_leafNames.clear();
    m_leafCount = 0;
    m_maxHeight = 0.0;
    // updateGeometry() sozinho nao basta aqui: dentro de um QScrollArea
    // com setWidgetResizable(false), o widget filho so segue seu proprio
    // sizeHint() se for redimensionado explicitamente - sem isso ele fica
    // preso no tamanho antigo (ou no tamanho minimo inicial), cortando
    // quase toda a arvore em vez de habilitar o scroll horizontal
    // (confirmado com screenshot real: sem este resize(), so ~2 das 31
    // folhas apareciam, o resto simplesmente nao era desenhado).
    updateGeometry();
    resize(sizeHint());
    update();
}

void DendrogramView::setDendrogram(const QVector<QString> &leafNames, const QVector<Merge> &merges,
    const QVector<int> &leafClusterLabel, double cutHeight)
{
    m_emptyMessage.clear();
    m_leafNames = leafNames;
    m_leafCount = leafNames.size();
    m_cutHeight = cutHeight;
    m_maxHeight = 0.0;

    m_nodes.resize(m_leafCount + merges.size());
    for (int i = 0; i < m_leafCount; ++i) {
        Node &node = m_nodes[i];
        node.isLeaf = true;
        node.leafIndex = i;
        node.height = 0.0;
        node.clusterLabel = (i < leafClusterLabel.size()) ? leafClusterLabel.at(i) : -1;
    }
    for (int i = 0; i < merges.size(); ++i) {
        Node &node = m_nodes[m_leafCount + i];
        node.isLeaf = false;
        node.left = merges.at(i).left;
        node.right = merges.at(i).right;
        node.height = merges.at(i).height;
        m_maxHeight = std::max(m_maxHeight, node.height);

        const Node &left = m_nodes.at(node.left);
        const Node &right = m_nodes.at(node.right);
        node.clusterLabel = (left.clusterLabel != -1 && left.clusterLabel == right.clusterLabel)
            ? left.clusterLabel
            : -1;
    }

    // Posicao horizontal das folhas via travessia esquerda-depois-direita
    // a partir da raiz (ultimo no criado) - garante que os ramos nunca se
    // cruzam. Raiz = ultimo elemento se houver fusoes; com 1 folha so
    // (sem fusao nenhuma), a propria folha e' a "raiz".
    int nextOrder = 0;
    const int rootId = m_nodes.isEmpty() ? -1 : m_nodes.size() - 1;
    if (rootId >= 0)
        assignLeafOrder(rootId, nextOrder);

    // Posicao dos nos internos = media dos filhos - processados em ordem
    // crescente de id, que sempre referencia filhos ja calculados (folha
    // ou fusao anterior).
    for (int i = m_leafCount; i < m_nodes.size(); ++i) {
        Node &node = m_nodes[i];
        node.x = (m_nodes.at(node.left).x + m_nodes.at(node.right).x) / 2.0;
    }

    // updateGeometry() sozinho nao basta aqui: dentro de um QScrollArea
    // com setWidgetResizable(false), o widget filho so segue seu proprio
    // sizeHint() se for redimensionado explicitamente - sem isso ele fica
    // preso no tamanho antigo (ou no tamanho minimo inicial), cortando
    // quase toda a arvore em vez de habilitar o scroll horizontal
    // (confirmado com screenshot real: sem este resize(), so ~2 das 31
    // folhas apareciam, o resto simplesmente nao era desenhado).
    updateGeometry();
    resize(sizeHint());
    update();
}

void DendrogramView::assignLeafOrder(int nodeId, int &nextOrder)
{
    Node &node = m_nodes[nodeId];
    if (node.isLeaf) {
        node.x = kLeftMargin + nextOrder * kLeafSpacing + kLeafSpacing / 2.0;
        ++nextOrder;
        return;
    }
    assignLeafOrder(node.left, nextOrder);
    assignLeafOrder(node.right, nextOrder);
}

double DendrogramView::heightToY(double height) const
{
    if (m_maxHeight <= 0.0)
        return kTopMargin + kPlotHeight;
    const double ratio = height / m_maxHeight;
    return kTopMargin + (1.0 - ratio) * kPlotHeight;
}

QSize DendrogramView::sizeHint() const
{
    const int width = kLeftMargin + std::max(1, m_leafCount) * kLeafSpacing + kLeftMargin;
    const int height = kTopMargin + kPlotHeight + kLabelAreaHeight;
    return QSize(width, height);
}

void DendrogramView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), ThemeManager::surface());

    if (m_nodes.isEmpty()) {
        painter.setPen(ThemeManager::textSecondary());
        painter.drawText(rect(), Qt::AlignCenter | Qt::TextWordWrap, m_emptyMessage);
        return;
    }

    // Eixo Y (altura de fusao) - algumas marcas de referencia pra
    // confirmar visualmente que a escala e' proporcional a distancia,
    // nao so posicao arbitraria.
    painter.setPen(ThemeManager::textSecondary());
    const int ticks = 5;
    for (int t = 0; t <= ticks; ++t) {
        const double h = m_maxHeight * t / ticks;
        const double y = heightToY(h);
        painter.drawLine(QPointF(kLeftMargin - 6, y), QPointF(kLeftMargin, y));
        painter.drawText(QRectF(0, y - 8, kLeftMargin - 10, 16), Qt::AlignRight | Qt::AlignVCenter,
            QString::number(h, 'f', 1));
    }

    // Linha pontilhada de corte - onde a arvore foi cortada pra formar os
    // K clusters escolhidos.
    const double cutY = heightToY(m_cutHeight);
    QPen cutPen(ThemeManager::textSecondary());
    cutPen.setStyle(Qt::DashLine);
    cutPen.setWidthF(1.5);
    painter.setPen(cutPen);
    painter.drawLine(QPointF(kLeftMargin, cutY), QPointF(width() - 10, cutY));

    // Ramos - forma "⊓" por fusao (duas verticais + uma horizontal),
    // colorido pelo cluster do no (neutro se acima do corte, onde
    // clusters diferentes se juntam).
    for (int i = m_leafCount; i < m_nodes.size(); ++i) {
        const Node &node = m_nodes.at(i);
        const Node &left = m_nodes.at(node.left);
        const Node &right = m_nodes.at(node.right);

        const QColor color = (node.clusterLabel > 0)
            ? kClusterPalette.at((node.clusterLabel - 1) % kClusterPalette.size())
            : ThemeManager::textSecondary();
        QPen pen(color);
        pen.setWidthF(1.8);
        painter.setPen(pen);

        const double y = heightToY(node.height);
        const double leftY = heightToY(left.height);
        const double rightY = heightToY(right.height);

        painter.drawLine(QPointF(left.x, leftY), QPointF(left.x, y));
        painter.drawLine(QPointF(right.x, rightY), QPointF(right.x, y));
        painter.drawLine(QPointF(left.x, y), QPointF(right.x, y));
    }

    // Rotulos das folhas - texto rotacionado (le de baixo pra cima),
    // senao 31 nomes completos (alguns com >35 caracteres) nunca cabem
    // lado a lado sem cortar (mesmo cuidado ja tomado com a "coluna
    // cortada" do CorrelationDialog - Planejamento.md).
    const double baselineY = heightToY(0.0);
    painter.setPen(ThemeManager::textPrimary());
    QFont labelFont = painter.font();
    // pointSizeF() devolve -1 quando a fonte padrao do sistema usa
    // pixelSize em vez de pointSize (confirmado acontecendo de verdade
    // neste ambiente) - multiplicar um -1 direto gera um tamanho
    // negativo invalido (QFont::setPointSizeF reclama e ignora). Reduz
    // pelo que a fonte realmente usa.
    if (labelFont.pointSizeF() > 0)
        labelFont.setPointSizeF(labelFont.pointSizeF() * 0.85);
    else if (labelFont.pixelSize() > 0)
        labelFont.setPixelSize(std::max(1, static_cast<int>(labelFont.pixelSize() * 0.85)));
    painter.setFont(labelFont);
    for (int i = 0; i < m_leafCount; ++i) {
        const Node &leaf = m_nodes.at(i);
        painter.save();
        painter.translate(leaf.x, baselineY + 6);
        // rotate(90), nao rotate(-90): local +x precisa mapear pra
        // global +y (pra BAIXO, pro espaco vazio da area de rotulos) -
        // com -90 o texto crescia pra CIMA, de volta em cima dos galhos
        // da arvore (confirmado com screenshot real - texto ficava
        // "riscado" pelas linhas antes desta correcao).
        painter.rotate(90);
        painter.drawText(QRectF(0, -kLeafSpacing / 2.0 + 4, kLabelAreaHeight - 10, kLeafSpacing - 8),
            Qt::AlignVCenter | Qt::AlignLeft, m_leafNames.at(i));
        painter.restore();
    }
}
