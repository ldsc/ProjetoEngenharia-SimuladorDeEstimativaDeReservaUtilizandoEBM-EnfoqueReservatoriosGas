#ifndef CHARTTEMPLATES_H
#define CHARTTEMPLATES_H

#include "FigureSpec.h"

#include <QVector>

// Modelos prontos da aba "Graficos" - as figuras do manuscrito e do
// suplementar do artigo do MPB (Artigo MPB/04_manuscrito_MPB/latex/scripts
// e 02_analises/cromatogramas/graficos_razoes.py), com os mesmos campos da
// literatura desenhados no fundo:
//   - radares por familia (Fig. 5 e radares do suplementar);
//   - fonte e ambiente deposicional (Lima 2022; Martins 2024 Fig. S14,
//     curvas redesenhadas a mao pelo artigo a partir de Peters 2005);
//   - Pr/Ph x DBT/P com as zonas 1A/1B/2/3 (Hughes 1995 via Martins 2024);
//   - maturidade (equilibrio dos epimeros, Peters 2005) e Rc da MPI-1;
//   - cru x refinado (Martins 2024 Fig. S16; limiares de Zhang 2016,
//     Reddy 2022);
//   - Trindade et al. (1995) por grupo com a faixa das referencias (Fig. 7);
//   - razoes duplas de Yim et al. (2011); ternario C27-C28-C29.
// Os campos sao aproximados (lidos das figuras de referencia) e servem para
// situar as amostras, como no artigo.
class ChartTemplates
{
public:
    static const QVector<FigureSpec> &all();
    // Figura de uma razao x outra escolhida pelo usuario.
    static FigureSpec custom(const QString &x, const QString &y, bool logX, bool logY);
    static FigureSpec customBars(const QString &ratio);

private:
    static void addRadars(QVector<FigureSpec> &list);
    static void addSource(QVector<FigureSpec> &list);
    static void addMaturityAndType(QVector<FigureSpec> &list);
};

#endif // CHARTTEMPLATES_H
