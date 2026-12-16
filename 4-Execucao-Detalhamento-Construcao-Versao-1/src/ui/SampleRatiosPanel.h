#ifndef SAMPLERATIOSPANEL_H
#define SAMPLERATIOSPANEL_H

#include <QWidget>

class GeochemistryService;
class QTableWidget;

// Aba "Razões e compostos" da ficha da amostra: o que a integracao (ou a
// biblioteca de referencia) gravou - razoes com a finalidade e a origem
// (automatica/manual) e os compostos com area e tempo. So leitura: a
// edicao continua no Perfil Geoquimico.
class SampleRatiosPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SampleRatiosPanel(GeochemistryService *geochemistryService, QWidget *parent = nullptr);

    void setOil(int oilId);

private:
    GeochemistryService *m_geochemistryService;
    QTableWidget *m_ratios;
    QTableWidget *m_compounds;
};

#endif // SAMPLERATIOSPANEL_H
