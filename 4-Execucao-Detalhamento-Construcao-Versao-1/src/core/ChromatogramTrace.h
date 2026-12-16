#ifndef CHROMATOGRAMTRACE_H
#define CHROMATOGRAMTRACE_H

#include "Chromatogram.h"

#include <QByteArray>
#include <optional>

// Sinal do cromatograma guardado dentro do .db (chromatogram_runs.trace),
// para as grades de cromatogramas e a conferencia da integracao sem
// depender da pasta original - o banco continua portatil (convencoes do projeto).
// Compactacao: float32 + qCompress; no FID so 1 de cada 6 pontos (passo
// de 0,005 min, os picos tem ~0,1 min), no GC-MS so os ions da tabela de
// referencia daquela fracao. ~30-80 kB por injecao.
class ChromatogramTrace
{
public:
    static QByteArray encode(const Chromatogram &chromatogram);
    static std::optional<Chromatogram> decode(const QByteArray &bytes);
};

#endif // CHROMATOGRAMTRACE_H
