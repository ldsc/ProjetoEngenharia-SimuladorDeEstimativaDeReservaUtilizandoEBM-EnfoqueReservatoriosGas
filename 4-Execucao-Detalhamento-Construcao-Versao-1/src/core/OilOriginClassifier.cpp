#include "OilOriginClassifier.h"

#include "ProfileReference.h"

#include <QCoreApplication>

#include <cmath>
#include <optional>

namespace {
// Limiares - ver o cabecalho para a origem de cada um.
constexpr double kAntCrudeMax = 0.05;      // Ant/(Ant+P)
constexpr double kTwoMaCrudeMax = 0.04;    // 2-MA/SMP (inicio da faixa de HFO, Reddy 2022)
constexpr double kResUcmWeathered = 0.10;  // RES/UCM abaixo disto: UCM dominante
constexpr double kPrNc17Weathered = 1.0;   // Pr/nC17 acima disto: n-alcanos consumidos
constexpr double kDieselHeavyMax = 0.02;   // fracao da area de n-alcanos em >= C27
constexpr int kDieselMaxCarbon = 20;       // n-alcano mais abundante ate C20
constexpr double kDieselResUcmMin = 0.40;
constexpr int kMinAlkanes = 5;
constexpr int kCrudeHeaviestMin = 25;      // oleo cru: n-alcanos ate pelo menos C25
constexpr int kSeriesMinPairs = 7;         // serie regular: >= 7 pares nCn/nCn+1...
constexpr double kSeriesRegularMin = 0.85; // ...85% deles com o espacamento da referencia

QString tr(const char *text)
{
    return QCoreApplication::translate("OilOriginClassifier", text);
}

std::optional<double> ratio(const QVector<OilRatio> &ratios, const QString &formula)
{
    for (const OilRatio &r : ratios)
        if (r.formula == formula && std::isfinite(r.value))
            return r.value;
    return std::nullopt;
}

// Serie de n-alcanos confiavel: pares nCn/nCn+1 identificados com o mesmo
// espacamento da referencia (+-0,04 min). Corridas fora do metodo
// calibrado (colecao 2012-2017, sem padrao interno) saem com picos
// vizinhos trocados - 0 a 71% de pares regulares contra 85-100% nas
// corridas do artigo.
bool regularSeries(const QMap<int, double> &retention)
{
    QMap<int, double> expected;
    for (const FidReferencePeak &ref : ProfileReference::fidPeaks())
        if (ref.name.startsWith(QLatin1String("nC")))
            expected.insert(ref.name.mid(2).toInt(), ref.rt);
    int pairs = 0, regular = 0;
    for (auto it = retention.constBegin(); it != retention.constEnd(); ++it) {
        const auto next = retention.constFind(it.key() + 1);
        if (next == retention.constEnd() || !expected.contains(it.key()) || !expected.contains(it.key() + 1))
            continue;
        ++pairs;
        const double spacing = next.value() - it.value();
        if (std::abs(spacing - (expected.value(it.key() + 1) - expected.value(it.key()))) < 0.04)
            ++regular;
    }
    return pairs >= kSeriesMinPairs && regular >= kSeriesRegularMin * pairs;
}

QString number(double value)
{
    return QString::number(value, 'f', 2);
}
}

QString OilOriginClassifier::Suggestion::oilType() const
{
    switch (kind) {
    case Kind::Fuel:
        return QStringLiteral("Combustível");
    case Kind::Spilled:
        return QStringLiteral("Derramado");
    case Kind::Crude:
        return QStringLiteral("Óleo cru");
    case Kind::Demulsifier:
        return QStringLiteral("Desemulsificante");
    case Kind::SourceRock:
        return QStringLiteral("Rocha geradora");
    default:
        return {};
    }
}

QString OilOriginClassifier::Suggestion::label() const
{
    switch (kind) {
    case Kind::Fuel:
        return tr("Combustível / produto refinado");
    case Kind::Spilled:
        return tr("Óleo derramado (intemperizado)");
    case Kind::Crude:
        return tr("Óleo cru (sem sinal de intemperismo)");
    case Kind::Demulsifier:
        return tr("Ensaio de desemulsificante");
    case Kind::SourceRock:
        return tr("Extrato de rocha geradora");
    default:
        return tr("Indeterminado");
    }
}

OilOriginClassifier::Suggestion OilOriginClassifier::classify(const QVector<OilRatio> &ratios,
    const QVector<CompoundMeasurement> &compounds)
{
    Suggestion s;

    // 1) Aromaticos (GC-MS F2): criterio conjunto do artigo.
    const auto ant = ratio(ratios, QStringLiteral("Ant/(Ant+P)"));
    const auto twoMa = ratio(ratios, QStringLiteral("2-MA/ΣMP"));
    if (ant && twoMa && *ant > kAntCrudeMax && *twoMa > kTwoMaCrudeMax) {
        s.kind = Kind::Fuel;
        s.reasons << tr("Ant/(Ant+P) = %1 e 2-MA/ΣMP = %2, os dois acima do limite do óleo cru")
                         .arg(number(*ant), number(*twoMa));
        if (const auto mp = ratio(ratios, QStringLiteral("(3+2)/(9/4+1)-MP")); mp && *mp > 1.5)
            s.reasons << tr("(3+2)/(9/4+1)-MP = %1 (> 1,50) reforça").arg(number(*mp));
        return s;
    }

    // 2) GC-FID: n-alcanos, pristano e RES/UCM.
    QMap<int, double> alkanes, retention;
    double pristane = 0.0;
    for (const CompoundMeasurement &c : compounds) {
        if (c.source != QLatin1String("FID") || !(c.area > 0.0))
            continue;
        if (c.compoundName.startsWith(QLatin1String("nC"))) {
            bool ok = false;
            const int carbon = c.compoundName.mid(2).toInt(&ok);
            if (ok) {
                alkanes.insert(carbon, c.area);
                if (c.retentionTime)
                    retention.insert(carbon, *c.retentionTime);
            }
        } else if (c.compoundName == QLatin1String("Pr")) {
            pristane = c.area;
        }
    }
    const auto resUcm = ratio(ratios, QStringLiteral("RES/UCM (FID)"));
    const auto prNc17 = ratio(ratios, QStringLiteral("Pr/nC17 (FID)"));
    if (alkanes.isEmpty() && !resUcm) {
        s.reasons << tr("sem dados de GC-FID integrados");
        return s;
    }
    // RES/UCM nao depende de identificar picos; o resto depende.
    const bool reliable = regularSeries(retention);

    if (reliable && alkanes.size() >= kMinAlkanes && resUcm) {
        double total = 0.0, heavy = 0.0;
        int top = alkanes.firstKey();
        for (auto it = alkanes.constBegin(); it != alkanes.constEnd(); ++it) {
            total += it.value();
            if (it.key() >= 27)
                heavy += it.value();
            if (it.value() > alkanes.value(top))
                top = it.key();
        }
        const double heavyFraction = total > 0 ? heavy / total : 0.0;
        if (heavyFraction < kDieselHeavyMax && top <= kDieselMaxCarbon && *resUcm > kDieselResUcmMin) {
            s.kind = Kind::Fuel;
            s.reasons << tr("perfil de destilado (tipo diesel): n-alcanos concentrados até nC%1, %2% da área em "
                            "≥ nC27, RES/UCM = %3")
                             .arg(top)
                             .arg(heavyFraction * 100, 0, 'f', 1)
                             .arg(number(*resUcm));
            return s;
        }
    }

    if (reliable && prNc17 && *prNc17 > kPrNc17Weathered)
        s.reasons << tr("Pr/nC17 = %1 (> 1): n-alcanos consumidos antes dos isoprenoides").arg(number(*prNc17));
    if (resUcm && *resUcm < kResUcmWeathered)
        s.reasons << tr("RES/UCM = %1 (< 0,10): mistura complexa não resolvida dominante").arg(number(*resUcm));
    if (!s.reasons.isEmpty()) {
        s.kind = Kind::Spilled;
        s.reasons << tr("óleo de reservatório biodegradado tem o mesmo sinal - confirmar pelo contexto da coleta");
        return s;
    }

    if (!reliable) {
        s.reasons << tr("série de n-alcanos irregular: integração do GC-FID não confiável para esta corrida "
                        "(método diferente do calibrado?)");
        return s;
    }
    if (alkanes.size() < kMinAlkanes) {
        s.reasons << tr("só %1 n-alcanos detectados").arg(alkanes.size());
        return s;
    }
    if (!(pristane > 0.0) || !prNc17) {
        s.reasons << tr("pristano não detectado - pode não ser petróleo (padrão, extrato, branco)");
        return s;
    }
    if (alkanes.lastKey() < kCrudeHeaviestMin) {
        s.reasons << tr("n-alcanos só até nC%1").arg(alkanes.lastKey());
        return s;
    }
    s.kind = Kind::Crude;
    s.reasons << tr("n-alcanos de nC%1 a nC%2, Pr/nC17 = %3, RES/UCM = %4")
                     .arg(alkanes.firstKey())
                     .arg(alkanes.lastKey())
                     .arg(number(*prNc17), resUcm ? number(*resUcm) : QStringLiteral("-"));
    return s;
}
