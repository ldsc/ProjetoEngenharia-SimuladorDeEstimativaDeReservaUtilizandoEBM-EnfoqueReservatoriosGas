#ifndef SAMPLETRACEVIEW_H
#define SAMPLETRACEVIEW_H

#include "ChromatogramGridRenderer.h"

#include <QWidget>

class GeochemistryService;
class ProfileIntegrationService;
class SampleGroupService;

// Um sinal de uma amostra na ficha (aba Cromatogramas): o cromatograma
// gravado da injecao escolhida, com os picos integrados opcionais; sem
// cromatograma, o perfil marcado com o sinal nas fotos (os oleos do
// Biomarker Guide trazem os perfis recortados do livro).
class SampleTraceView : public QWidget
{
    Q_OBJECT

public:
    SampleTraceView(ProfileIntegrationService *integrationService, GeochemistryService *geochemistryService,
        SampleGroupService *groupService, QWidget *parent = nullptr);

    // index em ChromatogramsWidget::traceOptions().
    void display(int oilId, int traceIndex, bool peaks);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    ProfileIntegrationService *m_integrationService;
    GeochemistryService *m_geochemistryService;
    SampleGroupService *m_groupService;
    GridEntry m_entry;
    GridOptions m_options;
    QString m_message;
};

#endif // SAMPLETRACEVIEW_H
