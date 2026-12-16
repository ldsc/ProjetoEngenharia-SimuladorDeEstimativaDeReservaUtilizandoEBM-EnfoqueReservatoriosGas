# Auditoria — pendências em aberto

Anotações para retomar o fio da auditoria. Registrado em 14/09/2026.

## Estado do repositório

- **C1** commitado em `98e6c15` (editar amostra apagava os cromatogramas
  FID/MS — `AddOilDialog.cpp`), junto com a primeira suíte `ctest`
  (`test/`). Commit verificado isolado num worktree limpo: build sem
  warnings, 2/2 testes.
- **C3** commitado em `d59ec95` (razão duplicada em `oil_ratios` — schema
  v2, índice UNIQUE `(oil_id, formula)`, upsert, migração 1→2 com dedupe).
- **M2** commitado logo depois (índice em `compound_measurements.oil_id` —
  schema v3, migração 2→3). Build limpo, 4/4 testes.
- `build/CMakeCache.txt` aponta para
  `/home/benjamin/Documentos/LENEP/bdlgqf` (correto).

## 1. Comparar Capítulos 6–8 do TCC com as figuras pós-dedupe (C3)

Pendência aberta: comparar o texto dos Capítulos 6–8 do TCC (figura de PCA
e dendrograma restritos às 20 amostras de referência Peters) contra os
números e figuras já regenerados com o banco pós-dedupe de C3.

Arquivos de referência:

- `pca-peters20-rotulado.png`
- `dendrograma-peters20-{ward-d2,average,complete,single}-k3-rotulado.png`
- `tabelas.txt`
- `figuras-dados.json`

Originalmente em `scratchpad/c3/figuras/` (scratchpad da sessão anterior).
**Situação em 14/09/2026:** o scratchpad foi limpo. As 5 PNGs sobreviveram
em `~/Downloads/` (cópia de 14/09 11:42). **`tabelas.txt` e
`figuras-dados.json` se perderam — precisam ser regerados antes de retomar
a comparação** (e convém regerar as PNGs junto, para garantir que as cinco
figuras e os dois arquivos de dados saiam da mesma rodada).

Números-chave para a comparação:

- Variância explicada PC1/PC2/PC3: **23,09% / 15,93% / 13,21%** (antes da
  dedupe) → **22,32% / 17,30% / 15,16%** (depois).
- Extremos de PC1: Iran – Dezful Embayment em **+6,21**; Brazil – Recôncavo
  em **−3,46**.
- Composição de clusters em k=3 difere entre os 4 linkages:
  - **Ward.D2**: grupos de 13 / 4 / 3.
  - **Complete**: concorda com Ward.D2 só no trio Iran Dezful + UAE
    Southern Arabian Gulf + Oman South Oman.
  - **Average** e **Single**: isolam só Iran Dezful.

## 2. Achado cosmético (K10 informal) — rótulos truncados no dendrograma

`DendrogramView` trunca rótulos longos em 230 px, o que inviabiliza usar a
figura fiel à tela em publicação. Contornado na hora com a variante
`-rotulado` das figuras, mas vale tratar no código (ainda não registrado
formalmente na auditoria).

## 3. Rótulos duplicados no scatter de PCA

Ao revisar `pca-peters20-rotulado.png`: três pares de amostras compartilham
o mesmo texto "país – bacia", sem nada que as diferencie visualmente:

- duas "Iran – Dezful Embayment"
- duas "Oman – South Oman"
- duas "UAE – Southern Arabian Gulf"

Antes de usar essa figura no TCC, os pares duplicados precisam de sufixo ou
id (ex.: nome da amostra ou `#id`).

## 4. Capítulo 7 (Testes) desatualizado

`Cap7-Testes.lyx` ainda diz que o projeto "não tem uma suíte formal de
testes automatizados (registrada via ctest)" e que `test/` "segue vazia".
Desde `98e6c15` isso não é mais verdade: há 4 casos no `ctest`
(`OilChromatogramPersistence`, `AddOilDialogChromatogram`,
`OilRatioUniqueness`, `CompoundMeasurementIndex`). `test/Leiame.txt`
também ficou genérico. Reescrever essa seção (e regenerar o PDF) é
pendência de documentação, não feita junto com os fixes.

## 5. Recarga do cache em mutação normal (depois dos críticos)

Registrado no C5 (`9175d22`). `refreshAllTabs()` ainda chama
`OilService::refreshCache()` uma vez por mutação, e isso realoca todos os
`Oil`: `shared_ptr` já guardados pela interface ficam órfãos, o que anula a
garantia de `OilService.h` (referência guardada reflete `updateOil()`). Não
há sintoma visível hoje — os três lugares que guardam `shared_ptr<Oil>`
(`AddOilDialog`, `OilCardWidget`, `WebMapView`) fecham ou são recriados na
mesma passagem. Recomendação: `oilsChanged()` repopular as abas **sem**
recarga (o cache já foi atualizado no lugar por add/update/delete) e deixar
`refreshCache()` só na troca de banco e no merge. Medido: ~125 ms por edição
com cromatogramas de 500 kB, quase todo nessa recarga.

## 6. Carga preguiçosa dos cromatogramas (sugestão)

`OilRepository::getAllOils()` lê os BLOBs FID/MS de toda amostra, e só o
`AddOilDialog` usa essas imagens a partir do cache. Otimização separada do C5.

## 7. M7 — ano de descoberta ausente (parcialmente resolvido)

Resolvido (revisão de usabilidade, item 2): o `AddOilDialog` não corrompe
mais o dado — ano ausente aparece como "Não informado" e é gravado como 0
(antes, salvar sem mexer gravava 1900 na edição e o ano corrente no
cadastro). Em aberto, apontado pela auditoria original:
1. `Oil::m_discoveryYear` é `int` com 0 como ausência, sem tipo opcional —
   ano ausente continua sendo lido como zero por quem consome o modelo.
2. `ComparisonService` inclui o ano sempre no cálculo de similaridade; ao
   contrário de profundidade e grau API, que só entram quando presentes nos
   dois lados. Amostra sem ano puxa a similaridade para baixo contra
   qualquer amostra com ano real.

## 8. Dado externo no merge (banco de outro laboratório)

Pendência conjunta para validação/normalização do que o `MergeService`
copia de um `.db` externo. Já resolvido: tipo e status fora do domínio
recusam a mesclagem inteira (C2, `42f8729`). Em aberto:
- **País** (revisão de usabilidade, item 1): o merge ainda copia `country`
  do banco de origem como está — não aplica
  `OilService::canonicalCountry()` nem avisa quando o país só difere de um
  já existente por caixa/acento ou pelo sinônimo conhecido ("Brasil" x
  "Brazil"). Um `.db` de outro laboratório pode reintroduzir a
  fragmentação nas Estatísticas. Não implementado de propósito: normalizar
  em silêncio alteraria dado de terceiros; o desenho (normalizar, avisar
  ou perguntar) fica para decidir.

## Fila da auditoria

- [x] Commitar C1 e C3.
- [x] **M2 (metade restante)**: índice em `compound_measurements.oil_id`
      (schema v3). `oil_ratios.oil_id` já era coberto pelo UNIQUE
      `(oil_id, formula)` de C3 (coluna líder do índice composto).
- [x] C1, C2, C3, C4, C5 commitados.
- [x] Cromatograma anexado apagado ao editar pela Biblioteca
      (`GeochemistryService::setOilImage()` x cache).
- [ ] Achados moderados (M-tier) restantes.
- [ ] M7 parcialmente resolvido (UI); modelo e ComparisonService em aberto — ver item 7.
- [x] Grafia de país unificada ("Brasil" -> "Brazil", revisão de usabilidade, item 1).
- [ ] Dado externo no merge — ver item 8.
