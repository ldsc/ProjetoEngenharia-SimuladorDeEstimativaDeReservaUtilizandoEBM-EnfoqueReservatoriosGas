#ifndef SAMPLENAMENORMALIZER_H
#define SAMPLENAMENORMALIZER_H

#include <QString>

// Converte o nome digitado no equipamento no codigo da amostra, para
// juntar o FID e o GC-MS (F1/F2) da mesma amostra numa entrada so da
// Biblioteca. Regra de extrair_cromatogramas.py (Artigo MPB):
//   - tira fracao (F1/F2), "OC", "SIM", "FULL SCAN", "REPETICAO",
//     parenteses e separadores; sufixo IN/EX vira "in"/"ex";
//   - nomes no padrao do LabGeo (B/T/BR/TB + numero + praia + [dia] mes
//     ano, ex.: "BR01PIAC040623 OC", "B01-PIAC-0623") viram B01PIAC0623;
//   - oleos de referencia conhecidos pelo nome curto (C5P1, A4, BCSOL25...)
//     ganham o codigo do projeto (COCBC5P1, COSOL25...);
//   - qualquer outro nome fica como esta, so sem os sufixos - amostras
//     antigas sem convencao nenhuma continuam entrando.
// Funcoes estaticas sem estado (mesmo padrao de NumberParser).
class SampleNameNormalizer
{
public:
    static QString code(const QString &equipmentName);
    // Brancos/solvente: nao viram amostra.
    // Padrao analitico pelo nome (androstano, misturas de n-alcanos): nao e'
    // oleo, e a quimica nao o separa de um residuo so de UCM. "COMPADRAO"
    // ("com padrao interno") e' amostra, nao padrao.
    static bool isAnalyticalStandard(const QString &name);
    static bool isBlank(const QString &equipmentName, const QString &fileName);
    static bool isFullScan(const QString &equipmentName, const QString &method);
    // Repeticao declarada no nome ("REPETICAO", "REPETIÇÃO").
    static bool isRepetition(const QString &equipmentName);
    // Tipo sugerido para amostra nova (Oil::validTypes()): CO... = oleo de
    // referencia (Natural); B/T + numero = residuo de praia (Derramado);
    // senao "Outro" - o usuario corrige na Biblioteca.
    static QString suggestedType(const QString &code);
    // Tipo pelo NOME da amostra, quando o nome ja diz o que e': dosagem em ppm
    // ou codigo DM-nnnn (ensaio de desemulsificante); rocha/xisto/folhelho
    // (extrato de rocha geradora). Vazio se o nome nao diz nada - ai valem
    // os cromatogramas (OilOriginClassifier).
    static QString typeFromName(const QString &name);
    // Bacia dos oleos de referencia pelo prefixo do codigo (COCBC = Campos...).
    static QString basinForCode(const QString &code);
};

#endif // SAMPLENAMENORMALIZER_H
