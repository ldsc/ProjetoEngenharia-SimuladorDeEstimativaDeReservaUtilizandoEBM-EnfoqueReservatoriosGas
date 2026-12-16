#include "ChartTemplates.h"

#include <QCoreApplication>

namespace {
QString tr(const char *text)
{
    return QCoreApplication::translate("ChartTemplates", text);
}

QStringList names(std::initializer_list<const char *> list)
{
    QStringList out;
    for (const char *n : list)
        out << QString::fromUtf8(n);
    return out;
}

PanelSpec radar(const QString &title, const QStringList &axes)
{
    PanelSpec p;
    p.kind = PanelSpec::RadarPerGroup;
    p.title = title;
    p.axes = axes;
    return p;
}
}

const QVector<FigureSpec> &ChartTemplates::all()
{
    static const QVector<FigureSpec> kAll = [] {
        QVector<FigureSpec> list;
        addRadars(list);
        addSource(list);
        addMaturityAndType(list);
        return list;
    }();
    return kAll;
}

void ChartTemplates::addRadars(QVector<FigureSpec> &list)
{
    const QString cat = tr("Radares (similaridade)");
    const QStringList terpanes = names({"Tr22/Tr21", "Tr24/Tr23", "Tet24/Tr26", "Tr26/Tr25", "Tr29/Tr28", "Ts/(Ts+Tm)",
        "NH28/H30", "NH29/H30", "H31R/H30", "H31S/(S+R)", "H32S/(S+R)", "H35S/H34S", "M30/H30", "H29/H30", "Tr23/H30",
        "Gam/H30"});
    const QStringList steranes = names({"C27/C29", "C28/C27", "C28/C29", "C29 20S/(20S+20R)", "C29αα 20S/(20S+20R)",
        "C29ββ/(ββ+αα)", "C28 20S/(20S+20R)", "C28αα 20S/(20S+20R)", "C28ββ/(ββ+αα)", "C27 20S/(20S+20R)",
        "C27αα 20S/(20S+20R)", "C27ββ/(ββ+αα)", "Dia27R/Dia27S", "Dia27/C27", "TPP/(TPP+Dia27)"});
    FigureSpec fig5{QStringLiteral("radar_fig5"), tr("Fig. 5 - Radares: terpanos e esteranos/TPP"), cat,
        tr("Um radar por grupo, referências em preto tracejado (escala comum, valor ausente = 0)."), 2,
        {radar(tr("Terpanos (m/z 191)"), terpanes), radar(tr("Esteranos e TPP (m/z 217 e 259)"), steranes)}};
    list << fig5;
    // Fig. 6a do artigo: PCA das 33 razoes de similaridade (as dos dois
    // radares + Hop/Ster e Homopreg/Preg), autoescaladas, ausentes pela media
    // da coluna. PC1/PC2 sao calculados na hora (ChartsWidget, PcaService).
    PanelSpec pca;
    pca.kind = PanelSpec::Scatter;
    pca.title = tr("PCA - 33 razões de similaridade");
    pca.x = QStringLiteral("PC1");
    pca.y = QStringLiteral("PC2");
    pca.axes = terpanes + steranes + QStringList{QStringLiteral("Hop/Ster"), QStringLiteral("Homopreg/Preg")};
    PlotDecoration zeroX;
    zeroX.kind = PlotDecoration::VLine;
    zeroX.color = QColor(200, 200, 200);
    PlotDecoration zeroY = zeroX;
    zeroY.kind = PlotDecoration::HLine;
    pca.decorations = {zeroX, zeroY};
    list << FigureSpec{QStringLiteral("pca"), tr("Fig. 6a - PCA por grupo (33 razões)"), cat,
        tr("Razões autoescaladas; valor ausente = média da coluna (como no R do artigo). Amostras marcadas nos grupos."),
        1, {pca}};
    list << FigureSpec{QStringLiteral("radar_191"), tr("Radar - terpanos (m/z 191)"), cat, QString(), 3,
        {radar(tr("Terpanos (m/z 191)"), terpanes)}};
    list << FigureSpec{QStringLiteral("radar_217"), tr("Radar - esteranos e TPP (m/z 217/259)"), cat, QString(), 3,
        {radar(tr("Esteranos e TPP"), steranes)}};
    list << FigureSpec{QStringLiteral("radar_tas"), tr("Radar - esteranos triaromáticos (TAS)"), cat, QString(), 3,
        {radar(tr("TAS (m/z 231)"), names({"C20/C28R TAS", "C28S/C28R TAS", "C27R/C28R TAS", "C20/C21 TAS",
            "C26S/(C26R+C27S) TAS", "C28S/(C26R+C27S) TAS", "C27R/(C26R+C27S) TAS", "C28R/(C26R+C27S) TAS"}))}};
    list << FigureSpec{QStringLiteral("radar_bh"), tr("Radar - benzohopanos"), cat, QString(), 3,
        {radar(tr("Benzohopanos (m/z 191, F2)"), names({"C32/C33 BH", "C34/C32 BH", "C35/C32 BH", "C32/ΣBH",
            "C33/ΣBH", "C34/ΣBH", "C35/ΣBH"}))}};
    list << FigureSpec{QStringLiteral("radar_arom"), tr("Radar - fenantrenos e dibenzotiofenos"), cat, QString(), 3,
        {radar(tr("Aromáticos (m/z 178, 192, 198)"), names({"(3+2)/(9/4+1)-MP", "9-MP/3-MP", "9-MP/2-MP", "MPI-1",
            "4-MDBT/1-MDBT", "(2/3+1)-MDBT/4-MDBT"}))}};
    list << FigureSpec{QStringLiteral("radar_nalc"), tr("Radar - n-alcanos e isoprenoides"), cat, QString(), 3,
        {radar(tr("n-Alcanos e isoprenoides (m/z 85, 183)"), names({"Pr/Ph", "CPI", "OEP(1)", "OEP(2)", "TAR"}))}};
}

FigureSpec ChartTemplates::custom(const QString &x, const QString &y, bool logX, bool logY)
{
    PanelSpec p;
    p.kind = PanelSpec::Scatter;
    p.title = y + QStringLiteral(" × ") + x;
    p.x = x;
    p.y = y;
    p.logX = logX;
    p.logY = logY;
    return FigureSpec{QStringLiteral("custom"), p.title, tr("Personalizado"), QString(), 1, {p}};
}

FigureSpec ChartTemplates::customBars(const QString &ratio)
{
    PanelSpec p;
    p.kind = PanelSpec::BarsBySample;
    p.title = ratio;
    p.y = ratio;
    return FigureSpec{QStringLiteral("custom_bars"), ratio, tr("Personalizado"), QString(), 1, {p}};
}
