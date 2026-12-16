#ifndef OILORIGINCLASSIFIER_H
#define OILORIGINCLASSIFIER_H

#include "CompoundMeasurement.h"
#include "OilRatio.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

// Sugestao do tipo de material de uma amostra a partir dos dados que a
// integracao automatica ja grava (razoes do catalogo e areas do GC-FID),
// com os criterios da secao "Classification of spilled oils" do artigo do
// MPB (Souza et al., Martins 2024 Fig. S16, Reddy 2022, Stout & Wang 2007):
//
//   Combustivel  - Ant/(Ant+P) > 0,05 E 2-MA/SMP > 0,04 (criterio conjunto
//                  de Reddy 2022, o mesmo de refinedSignature), ou, so com
//                  GC-FID, perfil de destilado tipo diesel: n-alcanos quase
//                  todos abaixo de C27 (< 2% da area em >= C27), maximo ate
//                  C20 e RES/UCM > 0,40 (diesel do LabGeo: 0,52-0,54).
//   Derramado    - oleo com sinal de intemperismo: Pr/nC17 > 1 (n-alcanos
//                  consumidos antes dos isoprenoides) ou RES/UCM < 0,10
//                  (UCM dominante; 0,04-0,14 nos residuos do artigo contra
//                  0,10-0,24 nos oleos de referencia).
//   Oleo cru     - oleo cru sem esses sinais: Pr detectado, Pr/nC17 <= 1,
//                  RES/UCM >= 0,10 e n-alcanos ate pelo menos C25.
//   Indeterminado- dados insuficientes (sem GC-FID, sem pristano ou com
//                  menos de 5 n-alcanos) ou serie de n-alcanos irregular.
//
// Confianca no GC-FID: Pr/nC17, perfil de diesel e "oleo cru" dependem de
// ter identificado os n-alcanos certos, entao so valem com a serie
// regular (>= 7 pares nCn/nCn+1, 85% com o espacamento da referencia).
// Corridas fora do metodo calibrado (2012-2017, sem padrao interno) saem
// com picos vizinhos trocados; RES/UCM, que nao depende de identificar
// picos, continua valendo para elas.
//
// Limites conhecidos (validados na colecao do LabGeo, out/2026): oleo de
// reservatorio biodegradado (ex.: COCBC5P1/P2, Bacia de Campos) tambem cai
// em "Derramado", e derrame recente ainda pouco intemperizado (Bahia 2023)
// cai em "Oleo cru" - a quimica mostra intemperismo, nao o derrame em si.
// Por isso e' so sugestao: a importacao usa para amostra NOVA que ficaria
// "Outro", e a aba Classificacao mostra os motivos.
class OilOriginClassifier
{
public:
    enum class Kind { Undetermined, Crude, Spilled, Fuel, Demulsifier, SourceRock };

    struct Suggestion
    {
        Kind kind = Kind::Undetermined;
        QStringList reasons;

        // Tipo do cadastro (Oil::type) correspondente; vazio se indeterminado.
        QString oilType() const;
        QString label() const;
    };

    static Suggestion classify(const QVector<OilRatio> &ratios, const QVector<CompoundMeasurement> &compounds);
};

#endif // OILORIGINCLASSIFIER_H
