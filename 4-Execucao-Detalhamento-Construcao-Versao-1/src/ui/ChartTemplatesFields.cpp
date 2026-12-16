// Modelos com campos da literatura (fonte, maturidade, tipo de oleo) de
// ChartTemplates - valores copiados de make_fig_fontes.py (CAMPOS),
// make_fig_geoquimica.py e graficos_razoes.py (guias()) do artigo.
// Separado de ChartTemplates.cpp por ser so dado.
#include "ChartTemplates.h"

#include <QCoreApplication>

namespace {
QString tr(const char *text)
{
    return QCoreApplication::translate("ChartTemplates", text);
}

const QColor kField(95, 95, 95);
const QColor kBand(228, 228, 228);
const QColor kFuelLight(251, 227, 200);
const QColor kFuel(244, 177, 131, 140);

PlotDecoration curve(std::initializer_list<QPointF> pts)
{
    PlotDecoration d;
    d.kind = PlotDecoration::Curve;
    d.points = pts;
    d.color = kField;
    return d;
}

PlotDecoration text(const QString &t, double x, double y)
{
    PlotDecoration d;
    d.kind = PlotDecoration::Text;
    d.text = t;
    d.points = {QPointF(x, y)};
    d.color = QColor(80, 80, 80);
    return d;
}

PlotDecoration line(PlotDecoration::Kind kind, double at, bool dashed = true)
{
    PlotDecoration d;
    d.kind = kind;
    d.a = at;
    d.dashed = dashed;
    d.color = QColor(120, 120, 120);
    return d;
}

PlotDecoration band(PlotDecoration::Kind kind, double from, double to, QColor color = kBand)
{
    PlotDecoration d;
    d.kind = kind;
    d.a = from;
    d.b = to;
    d.color = color;
    return d;
}

PlotDecoration box(PlotDecoration::Kind kind, double x0, double y0, double x1, double y1, QColor color = kField)
{
    PlotDecoration d;
    d.kind = kind;
    d.points = {QPointF(x0, y0), QPointF(x1, y1)};
    d.color = color;
    return d;
}

PanelSpec scatter(const QString &title, const char *x, const char *y, std::optional<double> x0 = {},
    std::optional<double> x1 = {}, std::optional<double> y0 = {}, std::optional<double> y1 = {}, bool logY = false)
{
    PanelSpec p;
    p.kind = PanelSpec::Scatter;
    p.title = title;
    p.x = QString::fromUtf8(x);
    p.y = QString::fromUtf8(y);
    p.xMin = x0;
    p.xMax = x1;
    p.yMin = y0;
    p.yMax = y1;
    p.logY = logY;
    return p;
}

PanelSpec strip(const char *ratio, const QString &label, bool log, double scale = 1.0)
{
    PanelSpec p;
    p.kind = PanelSpec::StripByGroup;
    p.y = QString::fromUtf8(ratio);
    p.yLabel = label;
    p.title = label;
    p.logY = log;
    p.scale = scale;
    p.referenceBand = true;
    return p;
}
}

void ChartTemplates::addSource(QVector<FigureSpec> &list)
{
    const QString cat = tr("Fonte e ambiente deposicional");
    PanelSpec a = scatter(tr("Rocha geradora"), "Tr22/Tr21", "Tr24/Tr23", 0.1, 1.4, 0.2, 1.6);
    a.decorations = {curve({{0.27, 1.01}, {0.22, 0.90}, {0.21, 0.77}, {0.25, 0.63}, {0.33, 0.53}}),
        curve({{0.38, 0.70}, {0.51, 0.51}, {0.66, 0.42}, {0.80, 0.39}}),
        curve({{0.91, 0.38}, {1.02, 0.30}, {1.20, 0.23}, {1.40, 0.20}}),
        text(tr("Lacustre,\nfolhelho marinho, marga"), 0.62, 0.86), text(tr("Carbonato, marga"), 0.60, 0.47),
        text(tr("Carbonato"), 1.19, 0.33)};
    PanelSpec b = scatter(tr("Rocha geradora"), "Tr26/Tr25", "H31R/H30", 0.3, 2.1, 0.1, 0.62);
    b.decorations = {curve({{0.98, 0.594}, {0.87, 0.57}, {0.84, 0.54}, {0.86, 0.51}, {0.96, 0.49}}),
        curve({{0.71, 0.45}, {0.71, 0.40}, {0.76, 0.365}, {0.90, 0.352}, {1.04, 0.35}}),
        curve({{0.62, 0.406}, {0.78, 0.275}, {0.98, 0.198}, {1.24, 0.144}}),
        curve({{1.41, 0.249}, {1.55, 0.176}, {1.73, 0.138}, {1.83, 0.133}, {1.92, 0.136}}),
        text(tr("Carbonato"), 1.10, 0.56), text(tr("Carbonato, marga"), 1.00, 0.41),
        text(tr("Folhelho marinho, marga"), 1.30, 0.29), text(tr("Lacustre"), 1.70, 0.19)};
    PanelSpec c = scatter(tr("Rocha geradora"), "H29/H30", "H35S/H34S", 0.2, 1.7, 0.2, 2.0);
    c.decorations = {curve({{0.43, 1.20}, {0.42, 1.05}, {0.46, 0.85}, {0.54, 0.59}}),
        curve({{0.32, 0.48}, {0.49, 0.43}, {0.63, 0.44}, {0.72, 0.58}}),
        curve({{0.76, 1.33}, {0.88, 1.11}, {1.07, 0.91}}),
        curve({{1.19, 1.68}, {1.18, 1.45}, {1.22, 1.13}, {1.29, 0.90}, {1.35, 0.71}}),
        text(tr("Folhelho marinho,\nmarga"), 0.55, 0.95), text(tr("Lacustre,\ncarvão/resina"), 0.62, 0.30),
        text(tr("Carbonato, marga"), 0.80, 1.45), text(tr("Carbonato"), 1.50, 1.58)};
    PanelSpec d = scatter(tr("Ambiente deposicional"), "TPP/(TPP+Dia27)", "H31R/H30", 0.0, 1.05, 0.0, 0.62);
    PlotDecoration arrow;
    arrow.kind = PlotDecoration::Arrow;
    arrow.points = {QPointF(0.37, 0.39), QPointF(0.73, 0.21)};
    arrow.color = kField;
    d.decorations = {text(tr("Marinho"), 0.33, 0.42), text(tr("Lacustre"), 0.86, 0.31), arrow,
        line(PlotDecoration::VLine, 0.75)};
    list << FigureSpec{QStringLiteral("fontes_s14"), tr("Fonte - Martins et al. 2024, Fig. S14 (4 painéis)"), cat,
        tr("Campos redesenhados a mão pelo artigo a partir de Peters et al. (2005); aproximados."), 2, {a, b, c, d}};

    PanelSpec l1 = scatter(tr("Lima et al. 2022"), "Tet24/(Tet24+Tr26)", "Tr23/(Tr23+H30)");
    l1.xLabel = tr("C24 Tet/(C24 Tet + C26 TT)");
    l1.yLabel = tr("C23 TT/(C23 TT + C30 H)");
    PanelSpec l2 = scatter(tr("Nascimento et al. 2025, Fig. 5d"), "Tr21/Tr23", "Hop/Ster", {}, {}, {}, {}, true);
    l2.yLabel = tr("Hopanos/esteranos (H30/C27 ααα)");
    l2.decorations = {line(PlotDecoration::HLine, 5.0)};
    list << FigureSpec{QStringLiteral("lima"), tr("Fonte - Lima 2022 e Hop/Ster (limiar 5 de Mello)"), cat, QString(), 2, {l1, l2}};

    PanelSpec k = scatter(tr("Pr/Ph × DBT/P"), "Pr/Ph", "DBT/P", 0.0, 9.0, 0.006, 12.0, true);
    PlotDecoration zone1;
    zone1.kind = PlotDecoration::Polyline;
    zone1.points = {QPointF(1, 0.006), QPointF(1, 3)};
    zone1.color = kField;
    k.decorations = {line(PlotDecoration::HLine, 3, false), line(PlotDecoration::HLine, 1, false), zone1,
        text(tr("Zona 1A\ncarbonato marinho"), 0.6, 6.0), text(tr("Zona 1B"), 0.5, 1.75),
        text(tr("Zona 2 - lacustre pobre em sulfato"), 2.4, 0.0085),
        text(tr("Zona 3 - folhelho marinho e outros lacustres"), 5.0, 0.62)};
    list << FigureSpec{QStringLiteral("hughes"), tr("Pr/Ph × DBT/P (zonas de Hughes, via Martins 2024)"), cat,
        tr("Eixo DBT/P logarítmico. Pr/Ph de amostras intemperizadas está alterado: ler pelas referências."), 1, {k}};

    PanelSpec t = {};
    t.kind = PanelSpec::Ternary;
    t.title = tr("Esteranos regulares (ααα + αββ, 20S + 20R)");
    t.axes = QStringList{QStringLiteral("%C27"), QStringLiteral("%C28"), QStringLiteral("%C29")};
    t.axisLabels = QStringList{QStringLiteral("C27"), QStringLiteral("C28"), QStringLiteral("C29")};
    PanelSpec tb = t;
    tb.title = tr("Esteranos αββ (Nascimento et al. 2025)");
    tb.axes = QStringList{QStringLiteral("%C27 ββ"), QStringLiteral("%C28 ββ"), QStringLiteral("%C29 ββ")};
    list << FigureSpec{QStringLiteral("ternario"), tr("Ternário C27-C28-C29"), cat, QString(), 2, {t, tb}};

    PanelSpec y1 = scatter(tr("Yim et al. 2011"), "Ts/Tm", "H29/H30");
    PanelSpec y2 = scatter(tr("Yim et al. 2011"), "C28ββ/(C27ββ+C29ββ)", "C29ββ/(C27ββ+C28ββ)");
    list << FigureSpec{QStringLiteral("yim"), tr("Razões duplas (Yim et al. 2011)"), cat, QString(), 2, {y1, y2}};

    PanelSpec s1 = strip("Tr23/H30", tr("C23 tricíclico/C30 hopano"), false);
    PanelSpec s2 = strip("Gam/H30", tr("Índice de gamacerana (×100)"), true, 100.0);
    PanelSpec s3 = strip("NH28/H30", tr("C28 bisnorhopano/C30 hopano"), false);
    PanelSpec s4 = strip("C27/C29", tr("C27/C29 esteranos"), false);
    s4.decorations = {line(PlotDecoration::HLine, 1.0)};
    PanelSpec s5 = strip("Hop/Ster", tr("Hopanos/esteranos"), true);
    s5.decorations = {line(PlotDecoration::HLine, 5.0)};
    list << FigureSpec{QStringLiteral("trindade"), tr("Fig. 7 - Assinatura de Campos (Trindade et al. 1995)"), cat,
        tr("Pontos por grupo sobre a faixa das referências (cinza)."), 3, {s1, s2, s3, s4, s5}};
}

void ChartTemplates::addMaturityAndType(QVector<FigureSpec> &list)
{
    const QString mat = tr("Maturidade térmica");
    PanelSpec m1 = scatter(tr("Homo-hopanos"), "H31S/(S+R)", "H32S/(S+R)", 0.45, 0.72, 0.45, 0.72);
    m1.decorations = {band(PlotDecoration::VBand, 0.57, 0.62), band(PlotDecoration::HBand, 0.57, 0.62),
        text(tr("equilíbrio"), 0.595, 0.465)};
    PanelSpec m2 = scatter(tr("Esteranos C29"), "C29αα 20S/(20S+20R)", "C29ββ/(ββ+αα)");
    m2.decorations = {band(PlotDecoration::VBand, 0.52, 0.55), band(PlotDecoration::HBand, 0.67, 0.71)};
    list << FigureSpec{QStringLiteral("maturidade"), tr("Maturidade - epímeros (equilíbrio, Peters 2005)"), mat, QString(), 2, {m1, m2}};
    PanelSpec rc;
    rc.kind = PanelSpec::BarsBySample;
    rc.title = tr("Rc (%) da MPI-1 (Rc = 0,60 MPI-1 + 0,40)");
    rc.y = QStringLiteral("Rc (%)");
    rc.yMin = 0.4;
    rc.yMax = 1.15;
    list << FigureSpec{QStringLiteral("rc"), tr("Rc (%) por amostra (MPI-1)"), mat, QString(), 1, {rc}};

    const QString typ = tr("Tipo de óleo (cru × refinado)");
    PanelSpec f1 = scatter(tr("Ant/(Ant+P) × 2-MA/ΣMP"), "Ant/(Ant+P)", "2-MA/ΣMP", -0.02, 0.5, -0.01, 0.235);
    f1.decorations = {box(PlotDecoration::FilledRect, -1, 0.04, 0.05, 0.09, kFuelLight),
        box(PlotDecoration::FilledRect, 0.05, 0.04, 2, 5, kFuel), line(PlotDecoration::HLine, 0.05),
        box(PlotDecoration::Rect, 0, 0, 0.05, 0.05), text(tr("óleo cru"), 0.09, 0.006),
        text(tr("óleo combustível: os dois critérios\n(Ant/(Ant+P) > 0,05 e 2-MA/ΣMP > 0,04)"), 0.30, 0.15)};
    PanelSpec f2 = scatter(tr("Ant/(Ant+P) × (3+2)/(9/4+1)-MP"), "Ant/(Ant+P)", "(3+2)/(9/4+1)-MP", -0.01, 0.52, 0.3, 1.8);
    f2.decorations = {box(PlotDecoration::FilledRect, 0.05, 1.5, 2, 5, kFuel),
        box(PlotDecoration::FilledRect, -1, 1.5, 0.05, 5, QColor(235, 235, 235)),
        box(PlotDecoration::FilledRect, 0.05, -5, 2, 1.5, QColor(235, 235, 235)),
        box(PlotDecoration::Rect, 0, 0, 0.05, 1.5), text(tr("óleo cru"), 0.1, 0.42),
        text(tr("HFO (as duas razões acima do limite)"), 0.30, 1.72),
        text(tr("só uma razão:\nnão basta"), 0.30, 0.42)};
    PanelSpec f3 = scatter(tr("Nascimento et al. 2025, Fig. 6d"), "(3+2)/(9/4+1)-MP", "2-MA/ΣMP");
    f3.decorations = {band(PlotDecoration::HBand, 0.04, 0.09, kFuelLight), line(PlotDecoration::HLine, 0.05)};
    list << FigureSpec{QStringLiteral("combustivel"), tr("Cru × refinado (Martins 2024, Fig. S16)"), typ,
        tr("Limiares: 2-MA/ΣMP 0,04-0,09 (Reddy 2022), 0,05 (Zhang 2016); Ant/(Ant+P) 0,05. "
           "Marcador vazado: estimativa com um metilfenantreno n.d. contado como 0 na soma."), 2, {f1, f2, f3}};
}
