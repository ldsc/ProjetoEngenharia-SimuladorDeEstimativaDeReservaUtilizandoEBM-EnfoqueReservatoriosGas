#ifndef CHEMSTATIONREADER_H
#define CHEMSTATIONREADER_H

#include "Chromatogram.h"
#include "ChromatogramRun.h"

#include <QString>
#include <optional>

// Le os arquivos binarios de uma pasta .D do Agilent ChemStation, sem
// depender de nenhum programa externo:
//   - FID1A.ch  (GC-FID, conteiner "179": doubles little-endian a partir
//     de 0x1800, fator de escala em 0x127C, tempos inicial/final em 0x11A);
//   - DATA.MS   (GC-MS, cabecalho 0x01320000: uma varredura por tempo, pares
//     m/z x intensidade codificados em 16 bits, somados por m/z nominal).
// O formato segue o leitor de referencia usado nos scripts do artigo
// (pacote Python "rainbow", rainbow.agilent.chemstation.parse_ch/
// parse_ms) - mesmos offsets e mesma regra de agrupamento por m/z.
//
// Nome da amostra: fileinfo.txt (FID) ou "Percent Report.txt" (MS); sem
// eles, o nome da pasta. Fracao do GC-MS: "F1"/"F2" no nome da amostra;
// sem isso, F2 se o metodo for de aromaticos ("ARO"), senao F1 (mesma
// regra de extrair_cromatogramas.py).
class ChemStationReader
{
public:
    // dPath: a pasta .D (ou o proprio FID1A.ch/DATA.MS dentro dela).
    // Decide sozinho entre FID e MS pelo arquivo que existir.
    static std::optional<Chromatogram> read(const QString &dPath, QString *errorMessage = nullptr);

    static std::optional<Chromatogram> readFid(const QString &chFile, QString *errorMessage = nullptr);
    static std::optional<Chromatogram> readMs(const QString &msFile, QString *errorMessage = nullptr);

    // So os metadados da injecao (sem ler o sinal): nome da amostra,
    // operador, data do equipamento, metodo, tecnica/fracao e ano da
    // analise. GC-MS: cabecalho do DATA.MS (amostra 0x18, operador 0x94,
    // data 0xB2, metodo 0xE4), com "Percent Report.txt" de reserva; FID:
    // fileinfo.txt. nullopt se a pasta nao tiver FID1A.ch nem DATA.MS.
    static std::optional<ChromatogramRun> readMetadata(const QString &dPath);

    // Ano pelo nome do arquivo na convencao do laboratorio ("OFAB5925.D" ->
    // 2025, "MS2MA11626.D" -> 2026); 0 se o nome nao seguir a convencao.
    static int yearFromFileName(const QString &fileName);

    // "F1", "F2" ou vazio - exposto para teste.
    static QString fractionFromName(const QString &sampleName, const QString &method);
};

#endif // CHEMSTATIONREADER_H
