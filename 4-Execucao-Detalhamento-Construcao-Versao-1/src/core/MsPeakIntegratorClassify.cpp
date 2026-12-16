// Resolucao de colisao de pico e classificacao final (area / n.d. / n.i.)
// de MsPeakIntegrator. Separado de MsPeakIntegrator.cpp so por tamanho de
// arquivo (convencoes do projeto: ~150 linhas).
#include "MsPeakIntegrator.h"

#include "SignalMath.h"

#include <cmath>

// nC18 e Ph (m/z 85) saem a 0,1 min um do outro. Em amostra com nC18
// enorme e Ph fraco (B01POCF0625), o alinhamento puxou o nC18 para um
// pico menor 0,07 min antes e o Ph ficou com o topo do nC18 - areas
// trocadas, Pr/Ph e nC18/Ph errados (a 2a passada nao corrige: o nC18
// errado vira ancora de si mesmo). Conferencia: a posicao de cada um e'
// interpolada entre o nC16 e o nC19 achados na mesma corrida; se o topo
// do "Ph" estiver mais perto do lugar do nC18 que do proprio Ph, e mais
// perto que o topo do "nC18", o pico e' do nC18 e o Ph fica n.d.
// (auditoria de 03/10/2026; o CSV publicado do artigo ja tinha esse valor).
void MsPeakIntegrator::checkAlkaneOrder(const QVector<MsReferenceCompound> &compounds,
    QVector<std::optional<PeakFit>> &peaks, QStringList &warnings)
{
    auto indexOf = [&](const QString &name) {
        for (int i = 0; i < compounds.size(); ++i)
            if (compounds.at(i).ion == 85 && compounds.at(i).name == name)
                return i;
        return -1;
    };
    const int i16 = indexOf(QStringLiteral("nC16")), i18 = indexOf(QStringLiteral("nC18"));
    const int iPh = indexOf(QStringLiteral("Ph")), i19 = indexOf(QStringLiteral("nC19"));
    if (i16 < 0 || i18 < 0 || iPh < 0 || i19 < 0 || !peaks.at(i16) || !peaks.at(i19) || !peaks.at(iPh))
        return;
    const QVector<double> xs = {compounds.at(i16).rt, compounds.at(i19).rt};
    const QVector<double> ys = {peaks.at(i16)->rt - compounds.at(i16).rt, peaks.at(i19)->rt - compounds.at(i19).rt};
    const double at18 = compounds.at(i18).rt + SignalMath::interp(compounds.at(i18).rt, xs, ys);
    const double atPh = compounds.at(iPh).rt + SignalMath::interp(compounds.at(iPh).rt, xs, ys);
    const double top = peaks.at(iPh)->rt;
    if (std::abs(top - at18) >= std::abs(top - atPh))
        return;
    if (peaks.at(i18) && std::abs(peaks.at(i18)->rt - at18) <= std::abs(top - at18))
        return;
    PeakFit moved = *peaks.at(iPh);
    moved.expected = at18;
    peaks[i18] = moved;
    peaks[iPh].reset();
    warnings << QStringLiteral("nC18/Ph (m/z 85): o pico de %1 min estava como Ph e é o nC18 (Ph fica n.d.)")
                    .arg(top, 0, 'f', 3);
}

// Dois compostos vizinhos do mesmo ion com sinal fraco (dupletos ααα/αββ
// de esteranos) podiam receber o MESMO topo - duplicava um pico (achado
// no artigo em 5 amostras, 29/09/2026). Fica so o mais proximo da posicao
// prevista; o outro vira n.d. Toda colisao vai para os avisos.
void MsPeakIntegrator::resolveCollisions(const QVector<MsReferenceCompound> &compounds,
    QVector<std::optional<PeakFit>> &peaks, const QVector<double> &positions, QStringList &warnings)
{
    QMap<int, QHash<qint64, int>> owners;  // ion -> (topo arredondado -> indice dono)
    for (int i = 0; i < compounds.size(); ++i) {
        if (!peaks.at(i))
            continue;
        QHash<qint64, int> &seen = owners[compounds.at(i).ion];
        const qint64 key = static_cast<qint64>(std::nearbyint(peaks.at(i)->rt / 0.02));
        if (!seen.contains(key)) {
            seen.insert(key, i);
            continue;
        }
        const int other = seen.value(key);
        const double mine = std::abs(peaks.at(i)->rt - positions.at(i));
        const double theirs = std::abs(peaks.at(other)->rt - positions.at(other));
        const int loser = mine >= theirs ? i : other;
        const int winner = loser == i ? other : i;
        // m/z 123 (bicicliclos): colisao frequente e inofensiva - nenhum
        // composto desse ion entra em razao do catalogo (no artigo, 198 das
        // 207 colisoes registradas eram dele). Resolve igual, sem avisar.
        if (compounds.at(i).ion != 123)
            warnings << QStringLiteral("colisão m/z %1: %2 perdeu para %3 (%4 min)")
                        .arg(compounds.at(i).ion)
                        .arg(compounds.at(loser).name, compounds.at(winner).name)
                        .arg(peaks.at(i)->rt, 0, 'f', 3);
        peaks[loser].reset();
        seen.insert(key, winner);
    }
}

IntegratedCompound MsPeakIntegrator::classify(const MsReferenceCompound &ref, const std::optional<PeakFit> &peak,
    const std::optional<PeakFit> &widePeak, std::optional<bool> isoprenoid)
{
    IntegratedCompound out;
    out.name = ref.name;
    out.storedName = ref.storedName;
    out.family = ref.family;
    out.fraction = ref.fraction;
    if (peak) {
        out.peak = *peak;
        out.hasPeak = true;
    }

    const bool within = peak && std::abs(peak->rt - peak->expected) <= kMaxOffset;
    if (peak && peak->sn >= kMinSignalToNoise && isoprenoid != false && within) {
        out.status = IntegratedCompound::Quantified;
        return out;
    }
    // Valor de traco (sinal real mas abaixo do limite) vira n.d. - regra do
    // artigo desde 29/09/2026; o pico fica guardado so para conferencia.
    if (peak && within && peak->sn >= 3.0) {
        out.status = IntegratedCompound::NotDetected;
        out.note = isoprenoid == false ? QStringLiteral("sem assinatura de isoprenoide (183/85)")
                                       : QStringLiteral("traço: S/N %1 < 10").arg(peak->sn, 0, 'f', 0);
        return out;
    }
    if (widePeak) {
        out.peak = *widePeak;
        out.hasPeak = true;
        out.status = IntegratedCompound::Quantified;
        out.note = QStringLiteral("pico a %1 min da posição prevista (tolerância ampliada)")
                       .arg(std::abs(widePeak->rt - widePeak->expected), 0, 'f', 3);
        return out;
    }
    if (peak && peak->sn >= kMinSignalToNoise && isoprenoid == false) {
        out.status = IntegratedCompound::NotIdentified;
        out.note = QStringLiteral("sem assinatura de isoprenoide (183/85)");
        return out;
    }
    out.status = IntegratedCompound::NotDetected;
    out.note = !peak ? QStringLiteral("sem pico")
        : peak->sn < kMinSignalToNoise ? QStringLiteral("S/N %1 < 10").arg(peak->sn, 0, 'f', 0)
                                       : QStringLiteral("sem pico na posição esperada");
    return out;
}
