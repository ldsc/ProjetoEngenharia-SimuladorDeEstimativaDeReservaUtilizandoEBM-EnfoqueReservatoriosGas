#include "ProfileReference.h"

QVector<MsReferenceCompound> ProfileReference::msCompounds(const QString &fraction)
{
    QVector<MsReferenceCompound> result;
    for (const auto &compound : msCompounds())
        if (compound.fraction == fraction)
            result.append(compound);
    return result;
}

// RT do C6P1 (OFAB5925.D) e larguras usadas a mao no molde A4 (topo - inicio,
// fim - topo), em min - quantificar_fid.py, RT e JANELA_A4.
const QVector<FidReferencePeak> &ProfileReference::fidPeaks()
{
    static const QVector<FidReferencePeak> kPeaks = {
        {QStringLiteral("nC9"), 5.962, 0.080, 0.258}, {QStringLiteral("nC10"), 8.187, 0.049, 0.204},
        {QStringLiteral("nC11"), 10.543, 0.043, 0.140}, {QStringLiteral("nC12"), 12.865, 0.044, 0.121},
        {QStringLiteral("nC13"), 15.096, 0.077, 0.103}, {QStringLiteral("nC14"), 17.216, 0.084, 0.041},
        {QStringLiteral("nC15"), 19.226, 0.075, 0.069}, {QStringLiteral("nC16"), 21.128, 0.069, 0.070},
        {QStringLiteral("nC17"), 22.944, 0.084, 0.034}, {QStringLiteral("Pr"), 23.05, 0.069, 0.041},
        {QStringLiteral("nC18"), 24.662, 0.059, 0.049}, {QStringLiteral("Ph"), 24.813, 0.089, 0.059},
        {QStringLiteral("nC19"), 26.306, 0.087, 0.039}, {QStringLiteral("nC20"), 27.878, 0.056, 0.047},
        {QStringLiteral("IS"), 27.981, 0.047, 0.042}, {QStringLiteral("nC21"), 29.383, 0.059, 0.061},
        {QStringLiteral("nC22"), 30.827, 0.076, 0.048}, {QStringLiteral("nC23"), 32.215, 0.089, 0.048},
        {QStringLiteral("nC24"), 33.545, 0.050, 0.046}, {QStringLiteral("nC25"), 34.829, 0.093, 0.049},
        {QStringLiteral("nC26"), 36.07, 0.067, 0.046}, {QStringLiteral("nC27"), 37.262, 0.049, 0.049},
        {QStringLiteral("nC28"), 38.414, 0.080, 0.045}, {QStringLiteral("nC29"), 39.532, 0.051, 0.059},
        {QStringLiteral("nC30"), 40.609, 0.067, 0.070}, {QStringLiteral("nC31"), 41.648, 0.049, 0.053},
        {QStringLiteral("nC32"), 42.661, 0.060, 0.037}, {QStringLiteral("nC33"), 43.642, 0.051, 0.050},
        {QStringLiteral("nC34"), 44.598, 0.060, 0.057}, {QStringLiteral("nC35"), 45.527, 0.081, 0.114},
        {QStringLiteral("nC36"), 46.436, 0.050, 0.052}, {QStringLiteral("nC37"), 47.52, std::nullopt, std::nullopt},
        {QStringLiteral("nC38"), 48.72, std::nullopt, std::nullopt}, {QStringLiteral("nC39"), 50.12, std::nullopt, std::nullopt},
        {QStringLiteral("nC40"), 51.75, std::nullopt, std::nullopt},
    };
    return kPeaks;
}

// Familias (CompoundMeasurement::category) do GC-FID. Dado persistido no
// banco - fora do tr() de proposito, mesmo motivo de "FID"/"MS".
QString ProfileReference::fidFamily(const QString &peakName)
{
    if (peakName == QLatin1String("Pr") || peakName == QLatin1String("Ph"))
        return QStringLiteral("Isoprenoides (FID)");
    if (peakName == QLatin1String("IS"))
        return QStringLiteral("Padrão interno (FID)");
    if (peakName.startsWith(QLatin1String("nC")))
        return QStringLiteral("n-Alcanos (FID)");
    return QStringLiteral("UCM e resolvidos (FID)");
}
