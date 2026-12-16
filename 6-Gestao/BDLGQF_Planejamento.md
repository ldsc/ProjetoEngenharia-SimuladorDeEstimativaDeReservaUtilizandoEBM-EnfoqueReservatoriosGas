# BDLGQF — Planejamento de Construção
### Banco de Dados do Laboratório de Geoquímica Forense (Oil Alchemy Analyzer)

Este documento consolida tudo que foi decidido em planejamento — da infraestrutura inicial até a ordem de construção do programa. É o roteiro de construção. As decisões de domínio/arquitetura detalhadas (com justificativa completa) estão em `BDLGQF_Monografia.docx`, Capítulos 1 a 5.

**No início de cada sessão, releia as caixas marcadas abaixo pra saber onde o projeto parou. Ao terminar uma tarefa (compilada e verificada), marque a caixa correspondente neste mesmo arquivo antes de encerrar a sessão.**

---

## 1. Visão geral

Aplicação desktop em Qt/C++ para o Laboratório de Geoquímica Forense do LENEP/UENF, com:
- Cadastro, consulta, comparação, estatística e classificação (manual, pelo usuário) de amostras de óleo
- Perfil geoquímico por amostra: compostos/biomarcadores (FID e MS), com áreas e razões diagnósticas
- Visualização geográfica de origem (mapa híbrido offline/online)
- Compartilhamento entre laboratórios via arquivo `.db` portátil (sem nuvem)
- Interface Apple-style (já existente: `StyleManager`/`ThemeManager`)

Documentação acadêmica: Capítulos 1-5 da monografia já fechados (introdução, especificação, elaboração, AOO, projeto). Capítulos 6 (código-fonte), 7 (testes) e 8 (manual) ficam para depois de implementado.

---

## 2. Fase 0 — Infraestrutura (antes de qualquer classe)

- [x] Criar repositório no GitHub (privado)
- [x] Instalar as ferramentas de desenvolvimento
- [x] Criar `convencoes do projeto` na raiz do repositório
- [x] Organizar documentação de referência na estrutura oficial do curso
- [x] `CMakeLists.txt` inicial + esqueleto de pastas (`src/core`, `src/data`, `src/ui`, `src/utils`) — compilado e verificado
- [x] Configurar CI no GitHub Actions com dois runners (`windows-latest`, `ubuntu-latest`) compilando o esqueleto vazio

---

## 3. Ordem de construção

### Fase 1 — Núcleo do domínio (fundação, sem dependências)
- [x] `Oil`
- [x] `OilFilter`
- [x] `DatabaseManager`
- [x] `OilRepository`
- [x] `OilService`

**Decidir aqui, de uma vez (schema final v1 — não existe banco antigo pra migrar ainda):**
- Campos físicos opcionais (`apiGravity`, `depth` como `optional<double>`)
- `latitude`/`longitude`
- Imagens de FID/massas como **BLOB no SQLite** (não caminho de arquivo externo)
- Tabelas de perfil geoquímico (`CompoundMeasurement`, `OilRatio`) já no schema inicial
- `ON DELETE CASCADE` de `CompoundMeasurement`/`OilRatio` ao excluir um `Oil`

### Fase 2 — Primeira fatia vertical funcionando (marco importante)
- [x] `MainWindow` mínimo
- [x] `OilLibraryWidget` simples, listando dados reais (prova que Interface → Service → Repository → Banco fecha o ciclo)
- [x] Estilo Apple aplicado (cores, cantos, sombra sutil via `QGraphicsDropShadowEffect`, tipografia — só o `QGraphicsBlurEffect` fica pro polimento opcional da seção 5, por ser mais pesado)

### Fase 3 — Serviços de análise (independentes entre si)
- [x] `ComparisonService`
- [x] aba Comparar
- [x] `StatisticsService`
- [x] aba Estatísticas
- [x] `ClassificationService`
- [x] aba Classificação

(`CorrelationService` fica pra Fase 5 — depende dos dados de perfil geoquímico.)

### Fase 4 — Relatórios
- [x] `ExportService` (CSV/JSON/texto: exportOilsToCSV/exportOilsToJSON/formatOilAsText)
- [x] `ExportService` (PDF/relatórios: exportOilsToPDF/exportComparisonReport/exportStatisticalReport — QPrintSupport, testado isolado)
- [x] Aba de Relatórios

### Fase 5 — Perfil geoquímico
- [x] `GeochemistryRepository`
- [x] `GeochemistryService`
- [x] `GeochemistryTableWidget` (tabela de compostos + colagem em bloco do Excel + imagens FID/MS + seção de razões)
- [x] `CorrelationService` (correlaciona amostra de referência com as demais por desvio padrão relativo de biomarcadores escolhidos; razões calculadas na hora ou áreas de composto, usuário escolhe; retorna top-N; biomarcador ausente num candidato entra em excludedBiomarkers e não conta na média; candidata só é excluída do ranking se TODOS os biomarcadores faltarem)

Composto de nome livre (sem lista fixa — intemperismo varia por amostra). Razões calculadas automaticamente, editáveis manualmente.

### Fase 6 — Mapa (última feature — mais isolada e mais arriscada)
- [x] `MapView` (interface)
- [x] `StaticMapView` (offline, padrão)
- [x] `WebMapView` (online, `QtWebEngine`, opcional - `HAVE_WEBENGINE` no CMakeLists.txt, `find_package` sem `REQUIRED`)
- [x] Seleção em tempo de execução conforme conectividade (`MapWidget`, com botão pra forçar offline manualmente)

### Fase 7 — Empacotamento
- [x] Banco portátil: exportar/importar `.db` completo - coberto por
  `DatabaseProfileManager::importarPerfil()`/`exportarPerfil()`
  (`QFile::copy()` do arquivo inteiro) + `ManageProfilesDialog::onImport()`/
  `onExport()` (file picker real, menu Arquivo > "Gerenciar Bancos/
  Perfis"), verificado no código antes de marcar - escopo igual ao
  descrito aqui (arquivo `.db` inteiro, não seletivo), diferente do
  `MergeService` (mesclagem seletiva por registro, item já marcado
  separadamente acima).
- [x] main.cpp: suporte a argumento de linha de comando para abrir banco
  específico (base para múltiplas janelas/perfis)
- [x] DatabaseProfileManager: registro e gerenciamento de perfis de banco
- [x] Tela "Gerenciar Bancos/Perfis" (`ManageProfilesDialog`, menu Arquivo):
  novo/importar/exportar/remover/abrir perfil - "Abrir" lança uma nova
  instância do programa (`QProcess::startDetached` + `--database`),
  janela/processo próprios, como o Inkscape ao abrir um arquivo
- [x] MergeService: mesclagem seletiva de banco externo (cascata +
  renomeação automática de duplicata)
- [x] Tela "Mesclar Banco de Dados" (`MergeDatabaseDialog`, menu Arquivo >
  "Mesclar Banco Externo..."): seleciona arquivo .db externo, lista
  amostras com checkbox (selecionar todos/limpar seleção), mescla as
  escolhidas e atualiza a Biblioteca com os óleos novos
- [~] Instalador Windows (Inno Setup): pipeline de CI gera o .exe como
  artefato, com DLLs do Qt e do Visual C++ Runtime embutidas — ainda não
  testado em máquina Windows real
- [x] Empacotamento Linux (AppImage + `.deb`): ambos autocontidos de
  verdade (zero dependência de Qt6 do sistema) **e** compatíveis com glibc
  de máquinas-alvo comuns - as duas lacunas da tentativa anterior, ambas
  corrigidas e reverificadas com a mesma metodologia de container limpo.

  **Causa raiz do erro `GLIBC_2.43' not found` da vez passada**: os
  pacotes tinham sido compilados manualmente nesta máquina de
  desenvolvimento, que roda Ubuntu 26.04 (glibc 2.43) - mais nova que
  qualquer Ubuntu já lançado, incluindo qualquer imagem "limpa" disponível
  hoje pra testar contra. **Correção**: empacotamento passou a rodar em
  job de CI próprio (`package-linux`, `.github/workflows/build.yml`),
  separado do `build-linux` (que continua em `ubuntu-latest`, hoje
  resolvendo pra `ubuntu-24.04` - confirmado no log real da CI, não
  assumido) e fixado explicitamente em `ubuntu-22.04` (glibc 2.35,
  confirmado via apt que `qt6-base-dev`/`libqt6charts6-dev`/
  `libqt6svg6-dev`/`libqt6sql6-sqlite` existem lá antes de decidir - os
  dois últimos têm nome diferente do usado no Ubuntu 24.04+, sem PPA nem
  build do Qt do zero, só apt normal). glibc é compatível pra frente, então
  compilar numa base mais antiga é o que maximiza compatibilidade, não o
  contrário.

  **Bug real pego durante a correção** (não relacionado a glibc):
  `BundleQtDeps.cmake` usava `file(COPY ...)` sem `FOLLOW_SYMLINK_CHAIN`
  nas bibliotecas achadas via `ldd` - no Debian/Ubuntu, `libFoo.so.N` é
  quase sempre um symlink pro arquivo versionado (`libFoo.so.N.M.P`), e
  sem seguir a cadeia o `.deb` ficava cheio de symlink quebrado (só não
  travava o app na hora porque, testando na própria máquina de build, o
  symlink acabava resolvendo contra a biblioteca do sistema por baixo -
  outro motivo pra sempre testar em container limpo de verdade, não só na
  máquina que compilou). Corrigido; confirmado sem nenhum symlink quebrado
  em todo o pacote.

  **Teste real, repetido num container Ubuntu 24.04 limpo** (mesma
  metodologia da vez passada: pull direto da Docker Hub via API v2 +
  bubblewrap, sem depender de Docker/sudo): `dpkg -i` não puxa nenhum
  pacote `qt6*`; `ldd` exaustivo em todo `.so`/plugin/binário do pacote
  resolve 100% contra o que está embutido (com `LD_LIBRARY_PATH` apontando
  pro `lib/` embutido, igual o wrapper `/usr/bin/geobanco-forense` faz em
  produção); binário real roda com `xvfb-run`, processo fica ativo, **sem
  nenhum erro de GLIBC** - confirmado no log real (`ldd`/stderr), não no
  código de saída. `.AppImage` testado do mesmo jeito (sem instalar nada,
  `--appimage-extract-and-run` já que o container não tem FUSE) - mesmo
  resultado, sem erro de GLIBC.

  **Trade-off aceito**: o job `package-linux` instala exatamente as mesmas
  dependências Qt6 que o `build-linux` já usa hoje (sem `qt6-webengine-dev`,
  que nunca esteve no CI) - os pacotes gerados pela CI têm só o
  `StaticMapView` (mapa offline), não o `WebMapView`/WebEngine. Adicionar
  WebEngine ao empacotamento da CI fica como item separado, se for
  desejado (aumenta bastante o tempo de build e o tamanho do pacote).
- [x] Migração de schema versionada no `DatabaseManager`: `PRAGMA user_version`
  (inteiro no cabeçalho do próprio arquivo SQLite, sem tabela extra) +
  `kCurrentSchemaVersion = 1` (o schema que já existia antes desta
  convenção vira a baseline v1, não v0).
  `DatabaseManager::migrateIfNeeded(db, &error)`: banco legado (versão 0,
  tabelas já existem) é marcado como v1 sem tocar em dado; banco
  genuinamente novo (tabelas ainda não existem) é marcado direto na
  versão atual, sem passar pelos passos de migração (evita duplicar
  coluna numa tabela que já nasceu com o schema mais novo); versão menor
  que a atual roda cada passo pendente em `runMigrationStep()` numa
  transação própria, só avança `user_version` depois do commit daquele
  passo; versão maior que a atual recusa abrir com erro claro. Versão
  somente-leitura (`checkSchemaVersionReadOnly()`) pras conexões que
  nunca podem escrever (`MergeService`, banco externo) - só recusa
  arquivo mais novo, não tenta migrar.
  Ligado em `DatabaseManager::initialize()` (cobre `main.cpp` padrão e
  `--database`), `DatabaseProfileManager::criarPerfil()`/`importarPerfil()`
  (conexões próprias, não passavam pelo `initialize()`) e
  `MergeService::previewOils()`/`mergeOils()` (conexão somente-leitura ao
  banco externo). Testado com o `.db` real (Peters et al. 2005, 20
  amostras): abre normal, marcado como v1 em silêncio, diff de dados
  antes/depois vazio; passo de migração fake provou o mecanismo (v1→v2,
  coluna aplicada) e a reversão em caso de falha no meio do passo
  (`user_version` não avança, mudança parcial desfeita) - removido antes
  do commit; banco com versão futura forjada recusa abrir com mensagem
  clara, arquivo intocado.
  **Convenção a partir de agora**: qualquer mudança de schema real
  incrementa `kCurrentSchemaVersion` e ganha um `case` correspondente em
  `DatabaseManager::runMigrationStep()` - v1 é a baseline atual (ago/2026).

### Fase 8 — Documentação final
- [x] Capítulo 6 (código-fonte)
- [x] Capítulo 7 (testes)
- [x] Capítulo 8 (manual do usuário)

### Fase 9 — Identidade Visual e Polimento
- [x] Biblioteca: substituir a `QTableWidget` atual pelo grid de cards
  estilo Apple (país/bacia no topo, nome, formação, badge de tipo, grau
  API, botão "Ver detalhes")
- [x] Estatísticas: adicionar gráficos via Qt Charts — hoje é só texto
- [x] Comparar: visualização gráfica das diferenças entre amostras via
  Qt Charts — hoje é só texto
- [x] Identidade visual: nome "GeoBanco Forense" e selo
  (`4-Execucao-Detalhamento-Construcao-Versao-1/src/ui/resources/selo.svg`),
  usado no executável (título da janela + ícone, via `resources.qrc`) e
  na splash screen; uso na tela de boas-vindas fica pendente até essa
  tela existir (ver item abaixo)
- [x] Splash screen (`QSplashScreen` ao iniciar, selo renderizado via
  `QSvgRenderer`, fecha com `splash.finish(&window)` sem tempo mínimo
  artificial)
- [x] Menu bar — Arquivo (Novo/Abrir banco de dados, Sair) / Ferramentas
  (vazio, "Em breve" desabilitado) / Configurações (Tema escuro marcável
  via `ThemeManager`; Mostrar tela de boas-vindas marcável, `QSettings`
  chave `ui/showWelcomeOnStartup`) / Ajuda (Sobre, `QMessageBox`)
- [x] Tela de boas-vindas (`QDialog` ao iniciar, com checkbox "não mostrar
  novamente" via `QSettings`, reativável em Configurações). Inclui uma
  seção "Apoio Institucional" com três círculos de borda tracejada (um
  por instituição — UENF, LabGeo, LENEP), nome da instituição escrito
  abaixo de cada círculo. Placeholder visual até termos os logos
  oficiais — nenhuma imagem de logo é inventada agora, os círculos ficam
  vazios (só a borda tracejada) até serem substituídos pelo logo real de
  cada instituição.
- [x] Dashboard: nova aba `DashboardWidget`, primeira aba da `MainWindow`
  (antes de Biblioteca). 4 cards de resumo (Total de Óleos, Frescos/
  Biodegradados, Bacias Catalogadas, Formações Identificadas — este
  último via `OilService::getAvailableFormations()`, novo, mesmo padrão
  de `getAvailableBasins()`) + gráfico de barras por bacia
  (`StatisticsService::getBasinDistribution()`, novo, mesmo padrão de
  `getCountryDistribution()`, reaproveitando `DistributionChartView` já
  existente) + gráfico de pizza por tipo (`PieChartView`, nova classe,
  reaproveitando `StatisticsService::getTypeDistribution()`). Recarrega
  ao ganhar foco (`showEvent()`) e via botão "Atualizar". Testado com os
  20 óleos de referência de Peters et al. 2005 — cards e gráficos batem
  com contagem calculada independentemente no teste.
- [x] Animação nativa do Qt Charts (`QChart::SeriesAnimations`) em todos
  os gráficos — `DistributionChartView` e `ComparisonWidgetChart` (o
  primeiro é reaproveitado em Estatísticas/Comparar/Dashboard, então
  cobre a maioria dos gráficos num lugar só). Sem animação de transição
  entre abas — navegação continua instantânea, decisão consciente.
- [x] `AddOilDialog`: formulário de cadastro/edição de amostra (nome, país,
  bacia, formação, tipo, status, ano, profundidade/grau API/latitude/
  longitude opcionais) — fecha uma lacuna real encontrada em auditoria da
  monografia contra o código: os casos de uso Cadastrar/Editar/Excluir
  Amostra (Cap. 2) e `OilService::addOil()/updateOil()/deleteOil()` já
  existiam, mas nenhuma tela os acionava. Reaproveita o mesmo diálogo pros
  dois modos (cadastro chama `addOil()`, edição chama `updateOil()`).
  Botão "+ Nova Amostra" na Biblioteca; "Editar"/"Excluir" em cada
  `OilCardWidget`, ao lado de "Ver detalhes" — exclusão confirma via
  `QMessageBox` avisando do `ON DELETE CASCADE` (compostos/razões/
  classificação). Não mexe em FID/MS (isso é `GeochemistryTableWidget`).
  Testado pela tela de verdade (clique nos botões reais, inclusive dentro
  dos diálogos modais): cadastro, edição e exclusão confirmados contra o
  banco, grid da Biblioteca e tabelas relacionadas (nenhum registro órfão
  após exclusão).
- [x] `CorrelationDialog`: tela de correlação (aba/serviço são caixas
  separadas — `CorrelationService` já estava certo desde a Fase 5, mas
  fecha outra lacuna da mesma auditoria: nenhuma tela o acionava, a classe
  nunca era sequer instanciada em tempo de execução real). Botão
  "Correlacionar com outras amostras" na aba Perfil Geoquímico (ação
  ligada à amostra selecionada ali, não virou aba própria). Diálogo:
  amostra base (contexto, só leitura), escolha "Razões"/"Áreas brutas"
  (radio buttons), lista de seleção múltipla de biomarcadores (Razões:
  `getSuggestedRatios()` + razões já registradas na amostra base; Áreas:
  compostos já cadastrados nela), campo Top N (padrão 5), botão "Buscar
  correlações" chama `CorrelationService::findCorrelatedOils()`, tabela
  de resultado (amostra | RSD médio | biomarcadores excluídos). Testado
  com os 20 óleos de referência de Peters et al. 2005 e razões
  diagnósticas reais publicadas para eles (`Pr/Ph`, `Rearr/Reg`, `CPI` —
  sintetizadas como áreas de composto equivalentes, já que o artigo só
  publica a razão final, não o cromatograma): confirma ranking de 19
  candidatas ordenado por RSD crescente, amostra base nunca aparece como
  candidata, e uma amostra com um biomarcador ausente aparece com ele em
  "excluídos" sem quebrar o ranking (RSD médio recalculado só com os
  biomarcadores restantes, batendo com cálculo independente no teste).

### Fase 10 — Visualizações avançadas (radar, PCA, dendrograma)
- [x] Gráfico radar/estrela via `QPolarChart` (Qt Charts), integrado ao
  `CorrelationDialog` já existente (abaixo da tabela de resultados) -
  `CorrelationRadarChartView` (Fase 10, novo par .h/.cpp em `src/ui`, sem
  entrada em `uml/classes.puml` - so cobre domínio/persistência/negócio,
  mesmo critério já usado pro próprio `CorrelationDialog`).

  Investigação prévia: `CorrelationResult` só expunha o agregado
  (`averageRSD`) e o RSD por biomarcador (`perBiomarkerRSD`), não o valor
  bruto de cada razão/fórmula por amostra - precisou de
  `CorrelationResult::perBiomarkerValue` (candidata) e
  `CorrelationService::valuesForOil()` (amostra base, método público novo)
  pra alimentar o radar sem repetir consulta pras candidatas (o valor já
  é calculado dentro de `findCorrelatedOils()` mesmo).

  Eixos = biomarcadores selecionados na lista já existente; séries =
  amostra base + candidatas retornadas pela busca, uma cor por série
  (paleta automática do Qt Charts), atualiza junto com "Buscar
  correlações". Normalização min-max **por eixo** (não global) - razões
  com escalas bem diferentes (~0.8 vs ~50) ficariam incomparáveis no
  mesmo raio senão; eixo sem variação entre as amostras exibidas vira 50%
  neutro (não favorece "no máximo" nem "no mínimo").

  Decisão sobre biomarcador excluído (mesma situação da coluna
  "Biomarcadores Excluídos" da tabela): a linha **interrompe** naquele
  eixo em vez de plotar 0% (que insinuaria um valor real baixo, falso) -
  implementado fragmentando a série em blocos contíguos de eixos
  presentes, com a mesma cor entre fragmentos e só o primeiro no rótulo
  da legenda. Legenda textual abaixo do radar explica a convenção pro
  usuário não precisar adivinhar. Testado com um caso isolado (2 séries,
  1 biomarcador ausente de propósito numa cópia de teste) confirmando
  visualmente o gap - print real, não assumido.

  Tabela existente revisada junto: colunas "Desvio Padrão Relativo Médio
  (%)"/"Biomarcadores Excluídos" estavam com o cabeçalho cortado
  (`Interactive` sem largura suficiente) - trocado pra `ResizeToContents`.
  Diálogo redimensionado de 640x560 pra 760x940 (mais espaço vertical pro
  radar) - numa tela pequena de teste (1366x768) a altura efetiva fica
  menor que o pedido (o WM ajusta pro que cabe na tela), comportamento
  esperado, não bug; nada corta em nenhum dos dois casos.

  Testado de verdade com o banco Peters et al. 2005 (20 amostras reais):
  amostra base + 5 biomarcadores de escalas bem diferentes (Pr/Ph, %C27,
  Ts/Tm, GA/C31R, C19/C23) selecionados, Top N=5 - radar mostrou
  exatamente 5 eixos e 6 séries (base + 5 candidatas), print real
  conferido.
- [x] PCA (análise de componentes principais) via biblioteca Eigen —
  **serviço validado contra gabarito do R + tela** (`PcaService` +
  `MultivariateAnalysisWidget`, aba "Análise Multivariada" da MainWindow).

  Eigen (header-only) confirmado disponível via apt (`libeigen3-dev`
  3.4.0-5) nos dois ambientes Linux de CI antes de escrever qualquer
  código (`build-linux`/ubuntu-latest=noble e `package-linux`/
  ubuntu-22.04=jammy, conferido em packages.ubuntu.com) - adicionado aos
  dois `apt-get install`. `build-windows` não tem gerenciador de pacote
  equivalente pronto no runner - CI baixa o tarball oficial do Eigen
  3.4.0 (só headers, sem build) e passa `-DEIGEN3_INCLUDE_DIR` explícito;
  mesmo fallback (`src/CMakeLists.txt`: `find_package(Eigen3 3.3 NO_MODULE)`
  com fallback pra `EIGEN3_INCLUDE_DIR` se não achar) serve pra
  desenvolvimento local sem apt/sudo.

  `PcaService::computePca(oilIds)`: matriz amostra × razão a partir das
  `OilRatio` já armazenadas, só as razões em comum entre TODAS as
  amostras selecionadas (interseção - diferente do radar, que mantém o
  eixo e só interrompe a série do candidato faltante; PCA não aceita
  valor faltante). Padronização por coluna com desvio padrão AMOSTRAL
  (N-1, não populacional) - exceção deliberada e documentada à convenção
  de desvio padrão populacional do resto do projeto (convencoes do projeto), porque
  aqui o objetivo é reproduzir numericamente o `prcomp(scale.=TRUE)` do R
  (confirmado contra o script real, não assumido). Decomposição em
  autovalores/autovetores da matriz de covariância via
  `Eigen::SelfAdjointEigenSolver`.

  Validação contra o gabarito (`Resultado_HCA_PCA.xlsx`, 31 amostras do
  TCC): primeira rodada bateu por correlação (~0,98-0,99 por componente,
  sinal invertido esperado) mas não exato - parado e reportado ao usuário
  em vez de ajustar às cegas, como pedido. Usuário anexou o script real
  (`Analise_Multivariada_Biomarcadores.R`, agora em `src/core/dados/`
  junto do gabarito). Script lido por inteiro: `res.pca <-
  prcomp(vars_hca, scale = TRUE)` roda direto sobre a matriz bruta
  31×33 (`vars.completo`, sem filtro adicional pro conjunto "Geral"),
  scores exportados como `round(res.pca$x[, 1:5], 3)` no mesmo
  `Resultado_HCA_PCA.xlsx`. Reimplementação independente em Python/numpy
  do mesmo algoritmo (centraliza, padroniza com sd amostral, SVD direto -
  sem passar pelo Eigen/C++) bateu exatamente com a saída do
  `PcaService`, confirmando a implementação C++ correta. A diferença
  residual contra o gabarito foi rastreada até uma causa fora do código:
  timestamp do gabarito (2026-08-06T13:48:50Z) é ~5min30s ANTERIOR ao
  último `modified` de `Modelo_Biomarcadores_Completo.xlsx`
  (2026-08-06T13:54:20Z) - o gabarito foi gerado a partir de uma versão
  da planilha editada minutos depois, não a versão final importada.
  Usuário confirmou aceitar a validação nesses termos (matemática provada
  correta via reprodução independente; diferença residual explicada por
  divergência de dados-fonte, não por bug).

  **Tela** (`MultivariateAnalysisWidget`, novo par .h/.cpp +
  `MultivariateAnalysisWidgetPca.cpp` em `src/ui`, sem entrada em
  `uml/classes.puml` - mesmo critério já usado pros outros widgets/
  diálogos; `PcaScatterChartView`, companheiro de gráfico, idem):
  estrutura de seleção pensada pra hospedar PCA agora e o dendrograma
  (HCA) depois na mesma aba "Análise Multivariada" - lista de amostras
  com checkbox ("Selecionar todos"/"Limpar seleção", mesmo padrão do
  `MergeDatabaseDialog`) + lista de razões com checkbox, populada via
  `PcaService::commonRatios()` e recalculada automaticamente a cada
  mudança na seleção de amostras (sem duplicar a interseção na UI).
  `computePca()` ganhou um segundo parâmetro opcional
  (`preferredRatios`) pra deixar o usuário desmarcar razões individuais
  da lista de comuns antes de calcular, sem nunca extrapolar a
  interseção real.

  Resultado: `PcaScatterChartView` (novo, mesmo padrão de
  `DistributionChartView`/`PieChartView`/`CorrelationRadarChartView` - só
  visualiza) plota PC1 x PC2 via `QScatterSeries`, uma série por tipo
  (Natural/Derramado, cor de `ThemeManager::colorForOilType()` - mesma
  cor já usada no mapa/badges), nome da amostra como tooltip no hover
  (`QXYSeries::hovered` + `QToolTip`). Variância explicada de PC1/PC2
  exibida acima do gráfico. Menos de 4 amostras ou menos de 2 razões
  MARCADAS (não só disponíveis na lista de comuns): mensagem clara em vez
  de tentar calcular - critério mais rigoroso que o mínimo do
  `PcaService` (>=2), casado com o do script R real (`analisar_conjunto()`
  pula HCA/PCA com menos de 4 amostras por "resultado degenerado"). Aviso
  informativo (não bloqueante, cálculo prossegue normalmente) quando
  amostras <= razões marcadas - `numComponents = min(n-1, p)` de
  `PcaService::computePca()` fica limitado pelo lado das amostras nesse
  caso, então PC1/PC2 continuam válidos mas os componentes seguintes
  ficam pouco confiáveis/inexistentes; testado de verdade com 1 razão
  marcada (mensagem de mínimo, bloqueante) e com 4 amostras + 10 razões
  (aviso aparece, gráfico calcula e mostra os 4 pontos normalmente).

  Testado de verdade com o banco real (51 amostras: 31 do TCC + 20 de
  Peters et al. 2005) - print real confirmando: marcar as 31 amostras do
  TCC mostra exatamente 33 razões em comum (as 33 originais - todas
  compartilhadas entre si), gráfico com pontos laranja
  (Derramado)/verde (Natural) nas posições certas, rótulo "PC1: 24.6% |
  PC2: 21.3% (31 amostras, 33 razões usadas)" batendo exatamente com o
  que `PcaService` já tinha devolvido na validação contra o gabarito
  (0.245675/0.212635). Guard clause testada separadamente: marcar só 2
  amostras mostra a mensagem "Selecione ao menos 4 amostras..." tanto no
  rótulo de status quanto no lugar do gráfico, sem tentar calcular.
- [x] Dendrograma de clustering hierárquico — **serviço validado contra
  gabarito do R + tela** (`HierarchicalClusterService` + `DendrogramView`,
  sub-aba "Dendrograma" da aba "Análise Multivariada"). Fecha a Fase 10
  inteira (radar + PCA + dendrograma, todos com serviço e tela).

  `HierarchicalClusterService::computeClusters(oilIds, preferredRatios, method)`:
  distância euclidiana entre cada par de amostras na matriz padronizada
  (mesma padronização de `PcaService` - z-score, desvio padrão amostral
  N-1 - extraída pros dois em `MultivariateMatrixBuilder`, utilitário
  compartilhado sem entrada própria no dicionário de classes, mesmo
  critério de `ExpressionEvaluator`/`NumberParser`), seguida de ligação
  **Ward.D2** - não confundir com "ward.D" genérico: o R distingue os
  dois de propósito (Murtagh & Legendre 2014). Confirmado linha a linha
  contra o código-fonte real do `hclust` do R antes de implementar, não
  assumido: `ward.D2` eleva as distâncias AO QUADRADO antes de aplicar a
  recorrência de Lance-Williams (`a_i=(n_i+n_k)/N`, `a_j=(n_j+n_k)/N`,
  `b=-n_k/N`, `c=0`, `N=n_i+n_j+n_k`), e reporta a altura de cada fusão
  como a raiz quadrada do valor acumulado NAQUELE passo - as atualizações
  internas seguintes continuam em espaço ao quadrado. Devolve a
  estrutura de fusão COMPLETA (`HierarchicalClusterResult::merges`, n-1
  passos com `left`/`right`/`height`), não só o corte final - é isso que
  vai desenhar o dendrograma depois. `cutTree(result, k)` (equivalente
  ao `cutree()` do R): aplica só as primeiras (n-k) fusões via
  union-find e devolve o rótulo de cluster de cada amostra.

  **Bug real encontrado e corrigido durante o próprio teste de
  validação** (não só um ajuste fino): `cutTree()` inicialmente
  produzia 18 clusters em vez de 3 pras 31 amostras do TCC - rastreado
  até o union-find não unir o id resultante de uma fusão (`n+i`) ao
  grupo `{left, right}` recém-formado, então fusões seguintes que
  referenciavam esse id como lado de uma nova fusão não resolviam pro
  componente certo. Confirmado comparando a estrutura de fusão (todo id
  de 0 a n+merges-2 aparece exatamente uma vez como `left`/`right`, a
  árvore em si estava correta) contra uma reimplementação independente
  em Python do mesmo union-find - reproduziu o mesmo bug, confirmando
  que o defeito estava mesmo no `cutTree()`, não na geração das fusões.
  Corrigido unindo explicitamente `n+i` ao componente de `merge.left`
  logo após cada união aplicada.

  Validação contra o gabarito (`Resultado_HCA_PCA.xlsx`, coluna
  `Cluster_HCA`, 31 amostras do TCC, k=3, comparação por concordância de
  pares - invariante a permutação de rótulo, não o número do cluster):
  **29/31 amostras batem exatamente (89,25% de pares concordantes)** -
  as únicas duas divergentes (B03-PIAC-1023, T01-MBAR-1124) formam um
  par entre si + T09-PGAC-1023 no meu resultado, contra ficarem no
  cluster grande no gabarito (só T09-PGAC-1023 isolado lá). Investigado
  antes de aceitar, mesma disciplina do PCA: reimplementação
  independente em Python/numpy (sem tocar no C++, usando a matriz
  padronizada exportada direto do serviço) reproduziu a mesma árvore
  exatamente, confirmando a implementação correta; inspecionado o passo
  de divergência (fusão a 10,50 vs segunda candidata mais próxima a
  11,97 - gap de ~30%, não um empate de ponto flutuante). Hipótese mais
  provável, mesma causa raiz já confirmada na validação do PCA (mesmo
  `Resultado_HCA_PCA.xlsx`, mesma planilha-fonte, mesma defasagem de
  ~5min30s entre o gabarito salvo e a versão final importada) - HCA
  discreto é mais sensível que os escores contínuos do PCA a pequenas
  mudanças de distância perto de uma fronteira de cluster. Usuário
  confirmou aceitar a validação nesses termos.

  **Método de ligação generalizado além do Ward.D2** (`LinkageMethod`:
  WardD2/Average/Complete/Single) - mesma recorrência de Lance-Williams,
  coeficientes clássicos de livro-texto (Lance & Williams 1967) pros três
  novos, sobre distância euclidiana NÃO elevada ao quadrado (diferente
  do Ward.D2). Só Ward.D2 é validado contra o gabarito - os outros três
  ficam disponíveis na tela sem essa validação externa.

  **Tela** (`MultivariateAnalysisWidget` ganhou sub-abas "PCA"/
  "Dendrograma", reaproveitando a mesma seleção de amostras/razões;
  `DendrogramView` novo par .h/.cpp em `src/ui`, sem entrada em
  `uml/classes.puml` - mesmo critério das outras *ChartView): combo de
  método de ligação (Ward.D2 pré-selecionado, rotulado "✓ validado
  contra análise do laboratório" - único com essa indicação; os outros
  três disponíveis sem ela), campo K (padrão 3), botão "Gerar
  Dendrograma". `DendrogramView` desenha a árvore via `QPainter` puro
  (sem equivalente no Qt Charts) - folhas na base rotuladas com o nome
  completo (texto rotacionado 90°, não rótulo direto - com 31 nomes
  completos não caberiam lado a lado), eixo vertical proporcional à
  altura de fusão (com marcas de referência), linha pontilhada no ponto
  de corte, ramos coloridos por cluster abaixo do corte (ramos acima,
  onde clusters diferentes se juntam, ficam numa cor neutra). Largura
  cresce com o número de amostras (`sizeHint()`), dentro de um
  `QScrollArea` com scroll horizontal - nunca esprime nomes.

  Dois bugs reais encontrados e corrigidos durante o próprio teste
  visual (não só ajuste fino): (1) `DendrogramView` só desenhava ~2 das
  31 folhas - o widget nunca era redimensionado pro tamanho do
  `sizeHint()` dentro do `QScrollArea` (`setWidgetResizable(false)` não
  faz isso sozinho), corrigido com `resize(sizeHint())` explícito depois
  de `updateGeometry()`; (2) rótulos das folhas apareciam "riscados"
  pelos galhos da árvore - a rotação de texto usava `rotate(-90)`, que
  mapeia o eixo local +x pra cima (de volta em cima da árvore) em vez de
  pra baixo (área vazia de rótulos); corrigido pra `rotate(90)`. Os dois
  só apareceram numa screenshot real, não no código lido.

  Testado de verdade (harness descartável, `main.cpp` restaurado depois,
  db real nunca tocado - só cópia em scratchpad) com as 31 amostras do
  TCC: Ward.D2 + K=3 reproduz exatamente os mesmos 3 clusters já
  confirmados na validação do serviço (grupo de 4 - `B01-PGAC-0623-EX/
  IM`, `B04-PIAC-1023`, `B05-PIAC-0124` - idêntico ao gabarito; grupo de
  3 - `B03-PIAC-1023`, `T01-MBAR-1124`, `T09-PGAC-1023` - as mesmas 2
  amostras divergentes já investigadas e aceitas), alturas do eixo Y
  proporcionais às distâncias reais (confirmado visualmente contra os
  valores do serviço), rótulos completos legíveis sem corte. Trocado
  pra "Completa": recalcula sem crash, escala de altura diferente
  (17,0 vs 19,7 do Ward.D2, como esperado - métodos diferentes), scroll
  horizontal confirmado funcionando.

31 amostras reais do TCC importadas (`Modelo_Biomarcadores_Completo.xlsx`,
aba `Dados_Biomarcadores`, linhas 5-35) — base de validação disponível pra
PCA/dendrograma contra o gabarito do R (`Resultado_HCA_PCA.xlsx`, grupo
Geral). 33 razões biomarcadoras por amostra (colunas C-AI), valor já
calculado gravado direto via `GeochemistryService::registerManualRatio()`
(mesmo mecanismo do import de Peters et al. 2005 - sem `CompoundMeasurement`
associado, `isManual = true`). país = "Brasil" pras 31; tipo = "Derramado"
pras 26 primeiras, "Natural" pras 5 últimas ("Referência Bacia de
Campos"); bacia/formação/API/profundidade/lat/long ficam "não informado"
(padrão já usado pro formulário em campo opcional sem dado - nenhum valor
inventado).

Campo `status` (Fresco/Biodegradado) é `NOT NULL` no schema e a UI só
oferece essas duas opções - sem convenção de "pendente" em lugar nenhum
do código. Decisão do usuário: gravado como `"Pendente"` (terceiro valor,
fora do enum Fresco/Biodegradado, sem migração de schema) - até o usuário
classificar cada amostra manualmente. Script de import descartável
(rodado, resultado validado, não commitado - mesmo padrão do import de
Peters), csvs intermediários (`oils_tcc.csv`/`oil_ratios_tcc.csv`)
commitados em `src/core/dados/`.

**Bug de perda de dado corrigido**: `AddOilDialog` só tinha
"Fresco"/"Biodegradado" no combo de Status. Confirmado na UI real (não só
leitura de código) que abrir uma das 31 amostras "Pendente" pra editar
mostrava "Fresco" selecionado por engano (`QComboBox::setCurrentText()`
sem item correspondente, combo não editável, cai no índice 0) - salvar
sem tocar no campo sobrescrevia "Pendente" por "Fresco" de verdade no
banco. Corrigido: combo ganha "Pendente" como item explícito (com
separador visual), só quando o diálogo abre em modo edição - nunca
aparece no cadastro de amostra nova. Reteste real confirmou: combo mostra
"Pendente" corretamente, salvar sem mexer no campo preserva "Pendente" no
banco (`SELECT status FROM oils WHERE id=21` antes/depois do save).

Não substitui o R usado hoje pelo laboratório — o objetivo é só trazer
essas visualizações mais autocontidas pro programa, sem depender de sair
pra outra ferramenta pra ver um resultado rápido.

### Fase 11 — Internacionalização (inglês + espanhol) — CONCLUÍDA
- [x] Auditoria de strings de UI sem `tr()` em `src/ui` — qualquer string
  literal exibida ao usuário que não passa por `tr()` fica de fora da
  extração do `lupdate`, mesmo que a tela toda pareça pronta

  Varredura completa em `src/ui/`, `src/core/` e `src/data/` (mensagem
  de erro de serviço acaba na tela via `QMessageBox`/label de status,
  por isso entrou no escopo) - **45 strings encontradas** (9 em
  `src/ui/`, 36 em `src/core/`+`src/data/`), organizadas em 3 padrões
  distintos, cada um pedindo correção diferente:

  - **Padrão 1** (36 strings, o grosso) - `m_lastError = QStringLiteral(...)`
    em classes de serviço/repositório que **não são `QObject`**
    (confirmado: nenhuma tem `Q_OBJECT` nem `Q_DECLARE_TR_FUNCTIONS`) -
    `tr()` não existe ali hoje, não é esquecimento. Concentrado em
    `DatabaseProfileManager.cpp` (9), `GeochemistryServiceFormula.cpp`
    (4), `ExportServicePdf.cpp` (4), `ClassificationService.cpp` (5,
    sendo 4 as categorias "Leve"/"Médio"/"Pesado"/"Extra-Pesado"
    retornadas por `getAvailableCategories()`), `GeochemistryService.cpp`
    (3), `PcaService.cpp` (3), `OilRepository.cpp` (2),
    `DatabaseManager.cpp` (2), `HierarchicalClusterService.cpp` (2),
    `GeochemistryRepository.cpp` (1), `GeochemistryRepositoryRatio.cpp`
    (1) - todas confirmadas chegando à tela (`QMessageBox::warning`/
    label de status na UI). Correção não é mecânica: melhor caminho é
    `QCoreApplication::translate("NomeDaClasse", "texto")` (funciona
    sem `QObject`/moc) em vez de tornar as classes `QObject`.
  - **Padrão 2** (4 strings, `ComparisonWidget.cpp`) - tabela `const`
    + função livre de namespace anônimo, fora de método de classe. Já
    existia solução igual no próprio projeto
    (`StatisticsWidget.cpp::formatStats()`/`formatDistribution()`,
    chamando `QObject::tr()` explicitamente) - **corrigido, ver
    abaixo.**
  - **Padrão 3** (5 strings identificadas como "casos pontuais em
    método de classe comum, sem obstáculo estrutural" - reavaliado ao
    aplicar a correção, ver detalhe no item abaixo: só 1 das 5 era de
    fato isso. `CorrelationDialog.cpp` "razão"/"área" e
    `GeochemistryTableWidget.cpp` "FID"/"MS" são **valor de protocolo/
    dado armazenado, não texto de tela** - reclassificados junto do
    achado de `Oil::type()`/`status()` logo abaixo. Só
    `ManageProfilesDialog.cpp` "perfil.db" era mesmo um caso simples -
    **corrigido, ver item abaixo.**)

  Achado correlato, fora da contagem de 45 por já ser um problema
  conhecido (não uma string sem `tr()`) - **atualizado**: `Oil::type()`/
  `status()`, as categorias de classificação (Padrão 1,
  `ClassificationService::getAvailableCategories()`), **e agora
  confirmados mais dois** - `CorrelationDialog::selectedBase()`
  ("razão"/"área", comparado contra `CorrelationService::kBaseRatio`/
  `kBaseArea` literal por literal) e `GeochemistryTableWidget.cpp`'s
  combo Origem ("FID"/"MS", gravado direto em
  `CompoundMeasurement::source`) - todos exibidos crus, sem nenhuma
  função de mapeamento display↔storage. `tr()` ingênuo em qualquer um
  quebraria a decisão de arquitetura logo abaixo (valor interno nunca
  traduzido) - no caso de `selectedBase()`, silenciosamente (correlação
  sempre devolveria vazio em idioma != português); no caso de FID/MS,
  o dado já gravado no banco deixaria de bater com o combo repopulado
  depois da tradução.

  Achado à parte, fora do alcance do `tr()`/`lupdate` por construção:
  `WebMapView.cpp` gera a página do mapa online como string HTML/JS
  crua - hoje sem texto visível em português (só a atribuição
  obrigatória do OpenStreetMap, que deve continuar em inglês por
  licença), mas qualquer texto que entrar ali no futuro não seria
  pego pelo `lupdate`.

  `CMakeLists.txt` confirmado **sem nenhuma infraestrutura de
  tradução** - sem `LinguistTools` no `find_package(Qt6 ...)`, sem
  `qt_add_translations()`/`TRANSLATIONS`, nenhum `.ts`/`.qm` no
  repositório. Precisa ser criado do zero, não só ligado.
- [x] Corrige pra `tr()` onde a auditoria acima achar falta - **Padrão
  2 corrigido** (`ComparisonWidget.cpp`): a tabela `kDifferenceLabels`
  (antes `const` de escopo de arquivo com `QStringLiteral`) virou
  variável local dentro de `formatDifferences()`, populada com
  `QObject::tr()` - não deu pra so trocar `QStringLiteral` por
  `QObject::tr()` no lugar (mesma tabela, ainda global): um `const`
  global roda na inicialização estática, antes do
  `QApplication`/`QTranslator` existirem, então `QObject::tr()` ali
  sempre devolveria o texto de origem, nunca a tradução carregada,
  mesmo depois da Fase 11 ligar um `QTranslator` de verdade - por isso
  a tabela precisou virar local (recriada a cada chamada, custo
  irrelevante pra 3 itens). A frase solta `"%1: não disponível para as
  duas amostras"` recebeu o mesmo tratamento. Testado de verdade
  (harness descartável, `DISPLAY=:0` real, main.cpp restaurado depois):
  comparação real entre duas amostras sem profundidade cadastrada,
  screenshot confirmando as 3 linhas de texto idênticas a antes da
  mudança (`"Ano de descoberta: 0.0"`, `"Grau API: 25.0"`,
  `"Profundidade (m): não disponível para as duas amostras"`) -
  comportamento visível não mudou, só a string passou a existir como
  entrada extraível pelo `lupdate`.

  **Padrão 3 dos "5 casos pontuais" fechado** (investigado antes de
  aplicar, como pedido - "confirme, não assuma"): dos 3 arquivos, só
  `ManageProfilesDialog.cpp` era mesmo um caso simples de string de
  tela sem obstáculo estrutural - o nome de arquivo sugerido no file
  picker de "Exportar Perfil" (`"perfil.db"`, usado só quando o perfil
  não tem nome na tabela) virou `tr("perfil") + QStringLiteral(".db")`
  (extensão fora do `tr()` de propósito - não é conteúdo em português).
  **Corrigido e testado de verdade.**

  Os outros 2 (`CorrelationDialog.cpp` "razão"/"área",
  `GeochemistryTableWidget.cpp` "FID"/"MS") **não foram tocados** -
  investigação encontrou que são valor de protocolo/dado armazenado,
  não texto de tela (ver achado correlato atualizado acima, junto de
  `Oil::type()`/`status()`) - `tr()` ali quebraria a comparação
  interna (`selectedBase()`) ou o dado já persistido (`source`).
  Comentário de aviso deixado em cada um dos dois pontos no código,
  explicando por que ficam de fora do `tr()` de propósito, pra uma
  varredura futura não tentar "corrigir" de novo sem essa investigação.

  Testado de verdade (harness descartável, `DISPLAY=:0` real, main.cpp
  restaurado depois): screenshot de Perfil Geoquímico (combo Origem
  com "FID"/"MS" intocados), `CorrelationDialog` (radio "Razões"/
  "Áreas brutas" - rótulo de tela, já era `tr()`'d antes, continua
  certo; diferente do valor interno "razão"/"área" que fica cru de
  propósito) e `ManageProfilesDialog` (diálogo abre normal, botões
  certos) - nenhuma regressão visual nos 3 lugares.

  **Resumo do estado da Fase 11 depois desta sessão**: Padrões 2 e 3
  fechados (8 das 9 strings de `src/ui/` corrigidas ou reclassificadas
  com justificativa registrada - só falta reavaliar se "FID"/"MS" e
  "razão"/"área" precisam de uma solução própria, não `tr()` direto).
  **Padrão 1 ainda resta inteiro** (36 strings em `core/`/`data/`, não
  são `QObject`) - próximo item lógico da fase, mas fora do escopo
  desta tarefa.

  **Padrão 1 corrigido** (`QCoreApplication::translate("NomeDaClasse",
  "texto")` em cada `m_lastError`, sem precisar herdar `QObject` nem
  mexer em arquitetura - caminho já identificado como menos invasivo).

  **Contagem corrigida antes de aplicar**: relendo os 11 arquivos pra
  editar, achei mais 1 string que a auditoria original não tinha
  pegado - `DatabaseProfileManager::importarPerfil()` tem um
  `m_lastError = condição ? variável : QStringLiteral(...)` (ternário,
  fora do padrão simples `m_lastError = QStringLiteral(...)` que o grep
  da auditoria buscava) - `"Arquivo de origem nao e um banco SQLite
  valido."`, então `DatabaseProfileManager.cpp` tinha 10 strings, não 9
  - **37 no total nos 11 arquivos, não 36**. Descontando as 4
  categorias do `ClassificationService` (fora de escopo, ver abaixo) -
  **33 strings corrigidas, não 31 nem 32** (a exceção pedida foi
  aplicada certa - só a mensagem de erro do `ClassificationService`
  entrou, as 4 categorias ficaram de fora).

  **Mesmo cuidado do Padrão 3, reforçado**: antes de envolver cada
  string, confirmei que `lastError()` nunca é comparado por conteúdo
  em lugar nenhum do programa (`grep` por `lastError() ==`/`.contains`/
  `.startsWith()` em `core/`+`data/`+`ui/` não achou nada) - todas as
  33 são mesmo só texto de exibição, diferente de "razão"/"área" e
  "FID"/"MS" (Padrão 3). Única exceção real dentro do escopo, como já
  identificada e confirmada de novo: as 4 categorias hardcoded do
  `ClassificationService::getAvailableCategories()`/`suggestCategory()`
  ("Leve"/"Médio"/"Pesado"/"Extra-Pesado") são gravadas no banco e
  comparadas por igualdade (`.contains(category)` em `classifyOil()`)
  - mesma classe de risco que `Oil::type()`/`status()` e o achado do
  Padrão 3 - **ficaram de fora de propósito**, comentário de aviso
  deixado no código (mesmo padrão dos outros 2 pontos já marcados).

  Arquivos corrigidos (33 strings): `DatabaseProfileManager.cpp` (10,
  incluindo a string nova achada no ternário), `GeochemistryServiceFormula.cpp`
  (4), `ExportServicePdf.cpp` (4), `GeochemistryService.cpp` (3),
  `PcaService.cpp` (3), `HierarchicalClusterService.cpp` (2),
  `DatabaseManager.cpp` (2), `OilRepository.cpp` (2),
  `ClassificationService.cpp` (1, só a mensagem de erro),
  `GeochemistryRepository.cpp` (1), `GeochemistryRepositoryRatio.cpp`
  (1).

  Testado de verdade (harness descartável, `DISPLAY=:0` real, main.cpp
  restaurado depois) - **5 caminhos de erro disparados através da
  interface real**, screenshot de cada um confirmando o texto certo na
  tela:
  1. `"Erro ao calcular \"Ts/Tm\": Amostra #1 não tem compostos
     cadastrados."` - amostra real sem composto cadastrado, campo
     Fórmula + botão "Calcular" reais (Perfil Geoquímico).
  2. `"...Fórmula \"TestComp/NomeQueNaoExiste\" referencia
     composto(s) não cadastrado(s)..."` - amostra com 1 composto
     sintético inserido só na cópia de teste, fórmula referenciando
     nome inexistente, mesmo botão real.
  3. `"...Não foi possível interpretar a fórmula \"TestComp+*\"..."` -
     mesma amostra, sintaxe de fórmula inválida, mesmo botão real.
  4. `"Arquivo de origem nao e um banco SQLite valido."` -
     `DatabaseProfileManager::importarPerfil()` real com um arquivo
     `.txt` de verdade (não um `.db`), exibido no mesmo
     `QMessageBox::warning()` que `ManageProfilesDialog::onImport()`
     usaria - só o picker de arquivo NATIVO do SO foi pulado (não
     automatizável sem sessão gráfica interativa), a classe de
     produção e a mensagem são as reais.
  5. `"Falha ao exportar o relatório.\nDiretório de destino não
     existe: /caminho/que/nao/existe"` - `ExportService::exportOilsToPDF()`
     real com diretório inexistente, mesmo padrão de exibição de
     `ReportsWidget.cpp` - mesma ressalva do item 4 (picker nativo
     pulado).

  Bug real pego no próprio harness de teste durante essa verificação
  (não no código de produção): os 2 primeiros disparos passaram
  `QLineEdit` errado (`findChild<QLineEdit*>()` sozinho pegava o campo
  "Categoria", que vem antes do campo "Fórmula" na árvore de widgets -
  os testes clicavam "Calcular" com Fórmula vazia, batendo na
  validação da própria UI em vez de chegar no serviço) - só apareceu
  ao olhar o 1º screenshot real, corrigido filtrando por
  `placeholderText()` antes de repetir o teste.

  **Achado correlato**: `evaluateFormula()` tem uma 4ª mensagem
  (`"Fórmula vazia."`) que não foi possível testar através da
  interface - `GeochemistryTableWidget::onCalculateRatioClicked()`/
  `onRegisterRatioClicked()` já bloqueiam fórmula vazia com uma
  mensagem própria da UI (`"Digite ou selecione uma fórmula."`) antes
  de chamar o serviço - o texto do serviço já foi corrigido (`tr()`
  aplicado igual às outras 3), só nunca é alcançado pelos botões reais
  hoje (guarda duplicada, mesmo padrão já visto no PCA/Dendrograma -
  UI mais restritiva que o serviço). Não é bug, não precisa de ação -
  só registrado pra não estranhar não ter print desse caminho
  específico.
- [x] Arquivo de tradução via `lupdate`/`lrelease` (Qt Linguist) — gera o
  `.ts`/`.qm` en_US a partir das strings marcadas

  Infraestrutura criada do zero, confirmado antes que não existia nada
  (`CMakeLists.txt` sem `LinguistTools`, sem `.ts`/`.qm` no
  repositório). `find_package(Qt6 ... LinguistTools)` adicionado;
  `qt_add_translations(BDLGQF TS_FILES i18n/BDLGQF_en_US.ts)` ligado
  logo após o `target_link_libraries` principal em
  `4-Execucao-Detalhamento-Construcao-Versao-1/src/CMakeLists.txt`
  (API confirmada disponível - Qt 6.10.2 instalado no ambiente, a
  função existe desde 6.7). Nome do arquivo `BDLGQF_en_US.ts`
  confirmado contra o nome do alvo (`add_executable(BDLGQF ...)`) e o
  padrão já usado no resto do projeto pro identificador técnico (README
  - "BDLGQF" é o nome interno, "GeoBanco Forense" é só o nome de
  exibição/`.desktop`) - `qt_add_translations()` usa por padrão
  `${PROJECT_NAME}_<lang>.ts` (`PROJECT_NAME` = `BDLGQF`, herdado do
  `project()` da raiz), então o nome bate sem precisar forçar nada.
  `.qm` embutido como recurso Qt (`RESOURCE_PREFIX` default,
  `:/i18n/BDLGQF_en_US.qm`) em vez de arquivo solto - autocontido,
  sem exigir `install()`/cópia separada no empacotamento Linux/Windows,
  mesma filosofia do `.db` autocontido.

  `qt_add_translations()` cria dois alvos separados (comportamento
  padrão da macro, não decisão deste projeto): `update_translations`
  (`lupdate`, `EXCLUDE_FROM_ALL` - rodar a mão depois de mudar
  strings) e `BDLGQF_lrelease` (`.ts` → `.qm`, **com `ALL`** - roda
  sozinho em todo build normal). Confirmado de verdade, não assumido:
  `cmake --build . --target update_translations` rodado contra o
  código atual (todas as fases desta sessão já com `tr()`/
  `QCoreApplication::translate()` aplicados) - **358 strings
  encontradas** (0 novas perdidas pelo lupdate); depois, `cmake --build .`
  normal (sem especificar alvo) confirmado gerando
  `build/bdlgqf-build/BDLGQF_en_US.qm` sozinho, e o binário linkando
  `qrc_BDLGQF_translations.cpp.o` - o `.qm` está mesmo dentro do
  executável, não é um passo manual separado.

  **Bug real achado ao preencher o `.ts` gerado** (não estava na
  auditoria original das 45 strings, porque essas strings já tinham
  `tr()` desde antes da Fase 11 - o problema não é ausência de `tr()`,
  é `tr()` onde não devia): `AddOilDialog.cpp`, os itens dos combos
  Tipo (`m_typeCombo->addItems({tr("Natural"), tr("Derramado")})`) e
  Status (`Fresco`/`Biodegradado`/`Pendente`) - `currentText()` desses
  combos é gravado direto em `Oil::setType()`/`setStatus()`
  (`onSaveClicked()`) e comparado de volta via
  `setCurrentText(oil.type())`/`setCurrentText(oil.status())`
  (`populateFromOil()`). Mesma classe de risco já registrada pra
  `Oil::type()`/`status()` mais acima (achado correlato) e pros dois
  pontos já corrigidos (`CorrelationDialog` "razão"/"área",
  `GeochemistryTableWidget` combo Origem "FID"/"MS") - só que esse
  ponto específico (onde o valor realmente entra no banco pela UI de
  cadastro) nunca tinha sido auditado. Com o `.qm` de inglês carregado,
  `currentText()` teria devolvido "Natural"/"Fresh"/"Pending" em vez do
  literal em português, gravando o dado errado no banco e quebrando o
  `setCurrentText()` de edição pra registros já existentes - só não
  tinha aparecido ainda porque nenhum `.qm` real existia antes desta
  tarefa. **Corrigido**: os 5 literais viraram `QStringLiteral`
  (fora do `tr()`, comentário de aviso no código, mesmo padrão dos
  outros 2 pontos). Confirmado que o `lupdate` re-rodado depois da
  correção não extrai mais essas 5 strings (358 total, contra 363
  antes do fix, os 5 removidos por já não serem mais chamada de
  `tr()`).

  **Tradução preenchida**: 358 strings no total - 31 são erro de
  serviço/repositório (`ClassificationService`, `DatabaseManager`,
  `DatabaseProfileManager`, `ExportService`, `GeochemistryRepository`,
  `GeochemistryService`, `HierarchicalClusterService`,
  `OilRepository`, `PcaService` - os mesmos 9 arquivos do Padrão 1
  corrigido acima), **deixadas de fora desta rodada** (`unfinished`
  no `.ts`, próximo passo, volume pequeno mas fora do escopo de UI
  visível desta tarefa). As **327 restantes (todas de tela - diálogos,
  widgets, gráficos, `WelcomeDialog`)** foram traduzidas pra inglês
  nesta sessão (21 delas o próprio `lupdate` já tinha preenchido por
  heurística de texto igual entre contextos - ex. "Grau API" → "API
  Gravity" repetido em `ComparisonWidget`/`StatisticsWidget`/`QObject`
  - conferidas e aceitas, não reescritas).

  **Atualização (sessão seguinte)**: os 31 restantes (erro de
  serviço/repositório, Padrão 1) foram traduzidos e preenchidos no
  `.ts`. **Tradução para inglês 100% completa: 358/358 strings**, nada
  mais `unfinished`. Integridade das 327 já traduzidas antes reconferida
  nesta sessão (nenhuma vazia, nenhuma com placeholder `%1`/`%2`
  divergente do original) antes do commit.

  Testado de verdade (harness descartável, `DISPLAY=:0` real -
  sessão gráfica é Wayland/GNOME nesta máquina, sem `grim`/
  `gnome-screenshot` funcionais pra captura direta [GNOME bloqueia o
  screenshot via D-Bus pra processo não-portal, `AccessDenied`] -
  contornado forçando `QT_QPA_PLATFORM=xcb` só pro processo de teste,
  criando uma janela X11 real que o `import` do ImageMagick conseguiu
  capturar por `-window <id>`; `main.cpp` restaurado depois):
  `QTranslator` temporário instalado em `main.cpp` antes de
  `MainWindow window;`, carregando `:/i18n/BDLGQF_en_US.qm` fixo -
  screenshot real da tela de Boas-vindas (primeira tela do fluxo)
  confirmando texto em inglês de verdade: "GeoBanco Forense",
  "Forensic Geochemistry Database — Forensic Geochemistry Laboratory,
  LENEP/UENF", "Go to Library"/"Compare oils", os 7 cards
  ("Library"/"Compare"/"Statistics"/"Classification"/"Geochemical
  profile"/"Map"/"Reports" com as descrições traduzidas), "Data
  sources", "Don't show again", "Get Started". Código de força de
  tradução removido de `main.cpp` depois do teste (só validação,
  não fica no commit) - rebuild confirmado limpo sem ele. Banco real
  do usuário nunca tocado (`--database` apontando pra arquivo de
  teste em `/tmp`).
- [x] Seletor de idioma no menu Configurações (o menu já existia — faltava
  o item, mesmo padrão de "Tema escuro"/"Mostrar tela de boas-vindas")

  Nova classe `LanguageManager` (`ui/LanguageManager.h/.cpp`, fora de
  `uml/classes.puml` de propósito - mesma categoria de helper de UI que
  `ThemeManager`/`StyleManager`, que também nunca entraram lá; o arquivo
  documenta que só cobre domínio/persistência/negócio, com uma única
  exceção pontual já registrada, `MapView`/Fase 6). `availableLanguages()`
  é uma função comum (não tabela global const - mesma lição do
  `kDifferenceLabels`, Padrão 2 desta Fase), único lugar que precisa
  mudar pra somar Espanhol depois. Submenu "Idioma" via `QActionGroup`
  exclusivo (`MainWindowMenuBarLanguage.cpp`, separado de
  `MainWindowMenuBar.cpp` só por tamanho de arquivo). `main.cpp` chama
  `LanguageManager::installTranslator(app)` logo após o `QApplication`
  existir, antes do parser/splash/`MainWindow` - preferência valendo
  desde o boot. Troca de idioma (`MainWindow::switchLanguage()`): grava
  em QSettings, confirma com o usuário (`QMessageBox`, restart avisado),
  relança via `QProcess::startDetached` preservando `--database` do
  perfil aberto se não for o padrão (mesmo desenho de
  `ManageProfilesDialog::onOpen()`, com a diferença de que aqui a
  instância atual fecha depois - `qApp->quit()`) e fecha a instância
  atual.

  Build confirmado limpo (`cmake --build .`, sem warnings novos).

  **Teste real, com ressalva**: confirmado que o binário real, com a
  preferência semeada direto no `.ini` que o `QSettings` usa
  (`~/.config/Unknown Organization/BDLGQF.conf`, `ui/language=en_US`),
  sobe já em inglês de verdade - menu bar inteira (`File`/`Tools`/
  `Settings`/`Help`), todas as 9 abas, `WelcomeDialog` - e volta pra
  português com `pt_BR` (sem `QTranslator` nenhum instalado nesse caso -
  confirma o caminho "idioma de origem, nada a carregar" de
  `installTranslator()`). Persistência confirmada: dois boots seguidos
  sem tocar no `.ini` produziram screenshot byte-a-byte idêntico. O que
  **não** foi possível testar aqui: o clique real no menu Idioma
  disparando `switchLanguage()` - este sandbox aceita eventos XTest sem
  erro, mas eles não chegam ao compositor de verdade (`XQueryPointer`
  confirmou ponteiro parado após o clique sintético; sem acesso a
  `/dev/uinput` pra alternativa via `ydotool`). O trecho de código
  responsável (`connect(languageAction, &QAction::triggered, this,
  [this, code] { switchLanguage(code); });`, em
  `MainWindowMenuBarLanguage.cpp`) foi revisado visualmente em vez de
  clicado. Pendente: um teste manual rápido na máquina real (clicar
  Configurações -> Idioma -> English, confirmar reinício automático e
  volta pra Português) pra fechar essa última ponta.

  **Nota**: Clique real no menu Configurações → Idioma ainda não testado
  manualmente (sandbox sem suporte a clique sintético); lógica revisada
  e caminhos de boot/persistência testados via QSettings semeado
  diretamente.

- [x] Replicação pro espanhol (`es`) — mesmo processo do inglês, ponta a
  ponta

  Novo `i18n/BDLGQF_es.ts` (semente `<TS version="2.1" language="es">`
  vazia), ligado em `qt_add_translations(BDLGQF TS_FILES
  i18n/BDLGQF_en_US.ts i18n/BDLGQF_es.ts)` - mesmo mecanismo do inglês,
  sem lógica nova em `LanguageManager`/`main.cpp`
  (`availableLanguages()` é a única mudança de código: um `Language{}` a
  mais, `code="es"`, `qmResource=":/i18n/BDLGQF_es.qm"` - confirma a
  promessa feita quando o inglês foi implementado, de que somar um
  idioma não exigiria reescrever lógica).

  `lupdate` de verdade (`cmake --build . --target update_translations`)
  rodado duas vezes: a 1ª rodada achou **363 strings** (358 já
  conhecidas + 5 novas do próprio seletor de idioma -
  `LanguageManager.cpp`/`MainWindowMenuBarLanguage.cpp` - que tinham
  ficado sem tradução em inglês desde a sessão anterior, corrigidas
  nesta mesma tarefa antes de seguir pro espanhol); a 2ª, depois de
  somar `Español` em `availableLanguages()`, achou mais 1 string nova
  (o próprio nome "Español") - **364 no total**, mesma contagem em
  `en_US.ts` e `es.ts`. `lrelease` confirma as duas: "364 finished e 0
  unfinished".

  Tradução em espanhol preenchida a mão pras 364, seguindo o mesmo
  padrão de qualidade do inglês (frases completas e coerentes,
  `%1`/`%2`/entidades HTML preservados) - verificado por script: 0
  vazias, 0 `unfinished`, 0 descompasso de placeholder, XML validado via
  `xml.etree.ElementTree` (parse limpo, 32 contextos). 62 entradas
  idênticas ao português revisadas uma a uma - todas cognatos legítimos
  (`País`, `Tipo`, `Comparar`, `Fórmula`...), nome de marca
  (`GeoBanco Forense`), abreviação técnica de cromatografia (`Ret Time`,
  `Peak #`, `FID`...) ou string de formatação pura (`%1 / %2`), mesma
  categoria já aceita nas 62/25 equivalentes de inglês e nos nomes de
  idioma (`English`/`Español`/`Português (Brasil)` ficam iguais em
  qualquer tradução, convenção universal de seletor de idioma).
  Terminologia de domínio: "óleo" → "petróleo" (não "aceite" - termo
  errado pra amostra de óleo cru em geoquímica forense), "Grau API" →
  "Gravedad API" (termo padrão da indústria, não "Grado API"), "Bacia" →
  "Cuenca", "Orientador(a)" → "Director(a)"/"Codirectora" (convenção
  acadêmica em espanhol).

  Build confirmado limpo (`cmake --build .`, `.qm` gerado e embutido via
  `qrc_BDLGQF_translations.cpp.o`).

  **Teste real**: mesmo método do inglês (preferência semeada direto no
  `.ini` do `QSettings`, binário real, screenshot) - `language=es` sobe
  com a interface em espanhol de verdade (menu bar `Archivo/Herramientas/
  Configuración/Ayuda`, as 9 abas, dashboard inteiro). Caminho de volta
  pra `pt_BR` reconfirmado sem instalar tradutor - screenshot
  byte-a-byte idêntico ao capturado antes de o espanhol existir (nenhuma
  regressão introduzida). Mesma ressalva do inglês: clique real no menu
  não testado (limitação do sandbox, não deste código específico).

  **Atualização (set/2026, junto com o achado C2 da auditoria)**: o
  "364/364" acima tinha ficado defasado sem ninguém notar - 4 commits
  posteriores (`b206e8d` troca de banco ao vivo, `10927a2` remoção do
  botão Atualizar, `0be9463` diálogo de primeira execução, `7e3926b` aba
  Comparar com N amostras) acrescentaram 30 strings com `tr()` sem rodar
  `lupdate`, e mudaram/removeram outras 13. Somando as 3 novas do C2
  (aviso de domínio no `AddOilDialog`, mensagem de merge recusado no
  `MergeService`): `lupdate -no-obsolete` achou **384 strings ativas**, 33
  traduzidas a mão em `en_US` e `es` (mesma terminologia acima), 13
  obsoletas removidas. `lrelease` confirma **384 finished / 0 unfinished**
  nos dois idiomas; placeholders conferidos por script; `.qm` compilado
  testado com `QTranslator` em cada contexto afetado. Lição: qualquer
  commit que mexa em `tr()` precisa rodar `update_translations` no mesmo
  commit, senão a contagem "completa" deixa de ser verdade em silêncio.

Motivada pela possibilidade de apresentação/divulgação além do
laboratório — o programa rodando em inglês de verdade (interface real
em tempo de execução), não só os documentos do projeto.

Decisão de arquitetura pra essa fase: os valores internos do banco
(`Oil::type`/`status` — "Natural"/"Derramado", "Fresco"/"Biodegradado" —
e qualquer outro valor usado em filtro/comparação/agrupamento) ficam
**estáveis, nunca traduzidos** — tradução é só de exibição (label na
tela), nunca do dado armazenado nem da lógica (`ComparisonService`,
`OilFilter`, `StatisticsService::get*Distribution()` etc. continuam
comparando a mesma string interna, independente do idioma da
interface). Evita duas armadilhas: um `.db` compartilhado entre um
laboratório em português e outro em inglês ficando inconsistente, e bug
de comparação/agrupamento quebrando quando o idioma da interface muda.

Confirmado (e concluído): espanhol (es) também entrou na Fase 11, como
último passo — depois que a infraestrutura de tradução e o seletor de
idioma foram provados funcionando com inglês, o mesmo processo (`.ts`,
`lupdate`, tradução, `lrelease`) foi replicado pro espanhol (ver item
"Replicação pro espanhol" acima). Fase 11 fechada pros dois idiomas -
falta só o teste manual de clique já registrado na nota acima.

### Fase 12 — Remover citações à ferramenta de assistência de programação (só no final, após Fase 10/11)

- [x] Arquivo de convenções renomeado para `convencoes do projeto` (decisão do
  Igor, 03/10/2026) - conteúdo igual; os comentários do código, os
  `CMakeLists.txt`, o Cap. 7 e este planejamento passam a citar
  `convencoes do projeto`. A configuração local da ferramenta saiu do
  `.gitignore` (fica em `.git/info/exclude`, fora do repositório).
- [x] README, comentários de código e `test/Leiame.txt` revisados - sem
  menção à ferramenta. A frase "conduzido com o auxílio de ..." saiu do
  `PreProjeto.md` e do `Projeto.md` (decisão do Igor).
- [x] Monografia: a única menção era a referência ao arquivo de
  convenções (Cap. 7 e comentários puxados por `\lstinputlisting` no
  Cap. 6) - trocada; PDF do Manual do Desenvolvedor recompilado e
  conferido com `pdftotext` (zero ocorrências). Manual do Usuário já
  não tinha nenhuma.

Fora do escopo (decisão mantida): histórico de commits antigos não é
reescrito (arriscado reescrever histórico do Git).

### Fase 13 — Migração da Monografia para LyX (adiantada fora de ordem — pedido explícito do usuário, ago/2026, antes da Fase 12)

Modelo de referência: template oficial do Prof. André Duarte Bueno
(ModeloDocumento-ProjetoEngenharia-ProgramacaoPratica), mesmo padrão
usado no exemplo ProjetoEngenharia-BancoDeDadosFluidosPerfuracao.

**Nota de reordenação:** esta fase estava marcada "só no final, após Fase
12" - adiantada por pedido explícito do usuário numa sessão de trabalho
(ago/2026), sem esperar a Fase 12 (remoção de citações à ferramenta)
terminar. Fase 12 continua pendente, na ordem normal.

**Progresso desta sessão (ago/2026):**
- [x] `BDLGQF_Monografia.docx` (raiz e `doc/ManualDoDesenvolvedor/`,
  cópias idênticas, confirmado por hash antes de apagar) apagado dos dois
  lugares - conteúdo integralmente extraído antes (script Python via
  `xml.etree`, sem depender de biblioteca externa - `python3-docx` não
  está instalado nesta máquina) e migrado pro LyX abaixo, parágrafo a
  parágrafo, imagem a imagem (26/26 imagens contabilizadas, nenhuma
  perdida).
- [x] Dois documentos separados (decisão confirmada com o usuário, não
  um só como no `.docx` antigo): `doc/ManualDoDesenvolvedor/` (Capítulos
  1-7 - master `DocumentoMestre-GeoBancoForense.lyx` + 1 arquivo `.lyx`
  por capítulo, `\include`) e `doc/ManualDoUsuario/` (Capítulo 8 antigo,
  virou o único documento `ManualDoUsuario-GeoBancoForense.lyx`,
  self-contained - só 1 capítulo de conteúdo real, não justificava
  master+include separados).
- [x] Capítulo 6 (Código-Fonte) reescrito no padrão certo desde já, não
  como texto colado - as 7 classes/arquivos que o `.docx` excertava
  (Oil.h, OilServiceQuery.cpp, OilRepository.cpp, CorrelationService.cpp,
  ExportService.cpp, AddOilDialog.cpp, DashboardWidget.cpp) viraram
  `\lstinputlisting{../../src/...}` apontando pro arquivo real INTEIRO
  (não só o trecho que o `.docx` mostrava) - resolve de vez o problema de
  fonte não-monoespaçada registrado como motivação desta fase.
- [x] `\inputencoding` do template de referência (`iso8859-1`) corrigido
  pra `utf8` nos 2 documentos - o conteúdo real (português com
  acentuação e travessão "—") é UTF-8; mantido `iso8859-1` teria quebrado
  a compilação.

**Compilação real (sessão seguinte, mesmo dia - usuário instalou o
toolchain):**
- [x] `texlive-latex-base`/`texlive-lang-portuguese`/`texlive-latex-extra`/
  `texlive-fonts-recommended`/`texlive-publishers`/`lyx` instalados pelo
  usuário via apt (comando exato que tinha sido registrado abaixo).
- [x] **Bug real pego compilando de verdade** (a verificação estrutural
  da sessão anterior não pegava isso): `pdflatex` travava com "Invalid
  UTF-8 byte sequence" no primeiro acento que `\lstinputlisting`
  encontrava dentro de um arquivo `.cpp` real (`CorrelationService.cpp`,
  palavra "área", string literal) - o pacote `listings` não entende UTF-8
  multi-byte por padrão sob `pdflatex` (seria automático em
  xelatex/lualatex, mas o resto do documento já assume `pdflatex`).
  Corrigido com uma tabela `\lstset{literate=...}` no preâmbulo do master
  (`DocumentoMestre-GeoBancoForense.lyx`), mapeando os acentos/símbolos
  que aparecem nos 7 arquivos do Capítulo 6 (conferido caractere a
  caractere via script) mais os mais comuns do resto do código-fonte, pra
  cobrir `\lstinputlisting` futuro sem cair no mesmo problema.
- [x] `DocumentoMestre-GeoBancoForense.pdf` (Manual do Desenvolvedor, 63
  páginas) e `ManualDoUsuario-GeoBancoForense.pdf` (Manual do Usuário, 12
  páginas) compilados com sucesso (`lyx -e pdf2`, 2-3 passadas de
  `pdflatex` pra assentar referências/sumário - sem erro, sem warning na
  última passada) e versionados no repositório (o `.pdf` é o entregável;
  os intermediários `.tex`/`.aux`/`.log`/`.eps` ficaram de fora, `.gitignore`
  atualizado). Conferido visualmente (`Read` nas páginas do PDF, não só
  "compilou sem erro"): texto/acentuação corretos, diagrama de caso de
  uso e capturas de tela renderizando em qualidade real, listagens de
  código do Capítulo 6 com numeração automática ("Listing 6.1", "Listing
  6.4" etc.) e monoespaçamento correto - o problema original que motivou
  esta fase.
- [x] Legendas "Figura 8.N" do antigo Capítulo 8 corrigidas pra "Figura
  1.N" no Manual do Usuário - ficaram com o número velho depois de virar
  Capítulo 1 do próprio documento (achado revisando o PDF gerado, não
  antes).
- [x] `doc/ManualDoUsuario/Leiame.txt` (placeholder "a escrever depois"
  da Fase 0) removido - o documento já existe de verdade agora.

**Pendente, ainda fora do escopo desta fase:**
- [x] Manual do Usuário revisado por inteiro contra a tela atual (03/10/2026):
  texto reescrito aba por aba (sem "Atualizar" no Dashboard/Estatísticas/Mapa,
  Comparar com N amostras, tipos e status novos, ficha da amostra com
  injeções e fotos, Análise Multivariada) e seções novas (primeira execução,
  menus Arquivo/Ferramentas/Configurações, Gerenciar Bancos/Perfis, Mesclar
  Banco Externo). As 11 capturas antigas do `.docx` (`screenshot_rId24-34`)
  foram trocadas por capturas novas (`tela_*.png`, `menu_*.png`), feitas
  com o banco de demonstração do artigo + os 53 óleos de referência; a
  splash continua igual (`tela_splash.png`). Coordenadas aproximadas das
  bacias foram dadas aos óleos de referência só na cópia usada nas capturas
  do mapa (dito na legenda). Achados corrigidos no programa durante a
  revisão: tela de boas-vindas dizia "Compare duas amostras" e não tinha
  Análise Multivariada/Gráficos/Cromatogramas; botões padrão do Qt
  (Cancel/Close, Yes/No) saíam em inglês - `LanguageManager` agora carrega o
  `qtbase_<idioma>.qm`; gráficos do Qt Charts usavam a fonte do sistema e
  ficavam espremidos (rótulos pulados ou "...") - `applyChartTheme()` fixa
  fontes em pixel; gráfico do Comparar perdeu o título "A x B" redundante.
- [x] Legendas de figura viraram `\begin_inset Caption` de verdade nos dois
  manuais (03/10/2026): figuras flutuantes com numeração automática e
  label `fig:<nome>`; no Manual do Desenvolvedor as 14 figuras mantiveram a
  numeração de antes (2.1 a 5.3) e a menção a "Figura 4.2" no Cap. 4 virou
  `\ref` cruzada.
- [x] Imagens do Manual do Desenvolvedor renomeadas do hash do Word para
  nomes legíveis (`imagens/diagrama_caso_uso_geral.png`,
  `diagrama_classes.png`, `diagrama_sequencia_perfil.png` etc., 03/10/2026).
- [x] Revisar cada capítulo por completo contra o conteúdo real (esta
  fase migrou o FORMATO fielmente, não reescreveu/revisou o TEXTO em si -
  qualquer imprecisão que já existisse no `.docx` continua igual no
  `.lyx` novo, além do que ficou desatualizado por mudanças de código
  desta mesma sessão, ver item acima).
  **Cap. 4 revisado (03/10/2026)** contra `src/` e `uml/classes.puml`:
  dicionário passou de 39 para 52 classes (entraram Chromatogram,
  ChromatogramRun, ChromatogramRunRepository, IntegratedCompound,
  ProfileReference, SampleNameNormalizer, SampleGroup, SampleGroupRepository,
  ReferenceOil, MapView, StaticMapView, WebMapView, MapWidget); corrigidos
  domínio de Oil::type (5 tipos desde o v5), kCurrentSchemaVersion = 5
  (passo 4->5 e createLabTables()), e acrescentados os métodos públicos que
  faltavam (updateCompoundArea, deleteRatio, getBasinDistribution,
  getAvailableFormations, oilsChanged, valuesForOil/perBiomarkerValue,
  readFid/readMs, getRuns/selectedChromatogram, cancel/report etc.). Cap. 5:
  StaticMapView não desenha sobre imagem estática (corrigido).
  **Caps. 1, 2, 3, 5, 6 e 7 revisados (03/10/2026):** tipos de amostra e
  objetivos novos (multivariada, importação de cromatogramas, busca de
  origem) no Cap. 1; 11 abas e 6 casos de uso novos no Cap. 2, com
  `uml/uc_geral.puml` atualizado; pacote Integração automática no Cap. 3 e
  em `uml/pacotes.puml`/`uml/componentes.puml`; migração/cascata descritas
  como implementadas no Cap. 5; Cap. 4 dizia que candidata sem um
  biomarcador saía da correlação (o código só tira o biomarcador da média
  dela - corrigido); Cap. 7 dizia não haver suíte formal - ganhou a Seção
  7.7 com os 15 testes do ctest (15/15 passando). Figura 4.1 trocada pelo
  `uml/classes.png` atual (a do manual era a do Word, sem as classes da
  Fase 14; `kCurrentSchemaVersion` no puml corrigido para 5).
  `uml/sequencia.puml`/`atividades.puml`/`colaboracao.puml` ficaram mais
  velhos que as figuras do manual (ainda chamam `importFromClipboard`, que
  não existe) - as figuras do manual é que estão certas; sincronizar os
  .puml se forem mexidos de novo.
- [ ] Figura 4.1 (diagrama de classes, 52 classes) cabe na página mas fica
  ilegível impressa - só lendo com zoom no PDF. Se importar, dividir em uma
  figura por pacote.

Escopo original:
- [x] Montar o esqueleto LyX: um arquivo master (`.lyx`) que inclui cada
  capítulo via `\include`, e um arquivo `.lyx` vazio por capítulo
  (estrutura, sem conteúdo ainda), seguindo a mesma separação de pastas
  do repositório de referência.
- [x] Migrar o conteúdo já existente do `BDLGQF_Monografia.docx` pra
  dentro desse esqueleto, capítulo por capítulo - formato migrado
  fielmente (ver "Progresso desta sessão" acima); revisão de conteúdo
  contra a tela atual e compilação de verdade ficaram pendentes, listadas
  acima.

Decisões já tomadas:
- Saída final é PDF (via LyX Ctrl+R / File→Export→PDF, ou make + LaTeX),
  não ODF. **Verificado** - `lyx -e pdf2`, os dois documentos compilando
  limpo (ver "Compilação real" acima).
- O Capítulo de Código-Fonte (nosso Capítulo 6) NÃO deve ser migrado
  como texto colado — seguir o padrão do modelo de referência: parágrafo
  curto de contexto por arquivo/classe + `\lstinputlisting{caminho/real/Arquivo.cpp}`
  apontando pro arquivo de verdade no repositório, configurado com o
  pacote `listings`. Isso evita replicar o problema de fonte
  não-monoespaçada que tivemos no `.docx`. **Feito** (ver acima).
- Manual do Desenvolvedor e Manual do Usuário viram dois documentos
  separados (decisão confirmada com o usuário nesta sessão), como no
  modelo de referência - **feito** (ver acima).

Material de referência local: `6-Gestao/Fase13-Referencia-LyX/` (ver
`LEIA-ME.md` dentro da pasta para convenções principais). Alternativa,
caso ainda esteja disponível quando a fase começar: template genérico do
Prof. André Duarte Bueno via
`git clone https://github.com/ldsc/ModeloDocumento-ProjetoEngenharia-ProgramacaoPratica`.

- Convenções confirmadas a partir de um projeto de exemplo já
  inspecionado (ProjetoEngenharia-BancoDeDadosFluidosPerfuracao, mesma
  disciplina):
  - Imagem: `\begin_inset Graphics` com `filename` relativo e
    width/height em porcentagem de texto.
  - Código-fonte: NÃO colar como texto — usar
    `\lstinputlisting{caminho/real/Arquivo.cpp}` (pacote `listings`)
    apontando pro arquivo de verdade no repositório, com
    `\lstset{language=C++}` configurado uma vez no preâmbulo.
  - Estrutura: um master por documento (`\include` de cada capítulo),
    separação em duas árvores possíveis (Desenvolvedor / Usuário) como
    duas opções distintas de master.

### Fase 14 — Integração automática dos perfis e figuras do artigo (out/2026, pedido explícito do Igor)

Porte para C++ da integração automática do artigo do MPB (`Artigo MPB/02_analises/cromatogramas/`:
`extrair_cromatogramas.py`, `quantificar_fid.py`, `quantificar_ms.py`, `catalogo_razoes.py`) e das figuras do
manuscrito/suplementar. Objetivo do Igor: apontar a pasta do PC do GC-FID/GC-MS (200–300 injeções ao longo dos
anos, muitas sem planilha) e o programa organizar tudo sozinho.

- [x] `ChemStationReader` (data): lê FID1A.ch (179/181) e DATA.MS direto do binário + metadados (amostra, operador, data, método)
- [x] `SignalMath` (utils): mediana/percentil/interp/savgol/abertura morfológica com a mesma semântica do numpy/scipy
- [x] `FidPeakIntegrator` / `MsPeakIntegrator` (core) + `ProfileReference` (tabelas de RT do PF1 + calibração do artigo)
- [x] Validação contra o Python do artigo nas 154 injeções escolhidas: 7.477 picos iguais (mediana 0,002%); diferenças só nos 166 picos que o artigo pegou pelo tempo da integração manual (recurso não portado, de propósito)
- [x] `BiomarkerRatioCatalog` (core): as 91 razões do GC-MS + 6 do FID, regras de n.d./n.i. do artigo
- [x] `SampleNameNormalizer`, `BatchImportWorker` (QThread), `ProfileIntegrationService` (gravação numa transação, sem duplicar ao reimportar)
- [x] Schema v5: `chromatogram_runs` (injeções com operador/ano/sinal comprimido), `sample_groups`/`sample_group_members`, `oil_photos`; tipos novos de amostra (Combustível, Rocha geradora, Outro) — passo 4→5 reconstrói `oils` com o CHECK novo
- [x] Interface: diálogo "Importar pasta de cromatogramas" com progresso/cancelar; Biblioteca com operador/ano no card, filtros por operador e ano, ficha da amostra com injeções e fotos; Perfil Geoquímico com família/origem, n.d., correção manual de área e "Recalcular razões do catálogo"
- [x] Aba "Gráficos" (`ChartsWidget`, `FigureRenderer`, `ChartTemplates`): radares por grupo (Fig. 5), PCA por grupo (Fig. 6a), Martins S14, Lima 2022, Pr/Ph×DBT/P (Hughes), maturidade, Rc, cru×refinado (Martins S16), Trindade (Fig. 7), Yim, ternário; razão×razão livre; exportação PNG 300 dpi/SVG/PDF
- [x] Aba "Cromatogramas" (`ChromatogramsWidget`): grade de cromatogramas por grupo/íon/janela com picos integrados pintados (conferência) e grade de fotos; importação de fotos em lote pelo nome do arquivo; exportação
- [x] Dashboard: injeções, operadores, cobertura FID/MS F1/F2, injeções por ano e por operador, alertas de qualidade
- [x] PCA/HCA com imputação pela média da coluna (como o R do artigo), opção na Análise Multivariada
- [x] Mesclagem leva injeções e fotos junto
- [x] Teste `tst_ProfileIntegration` (catálogo, nomes, FID sintético, codec, gravação em lote, migração 4→5) — 13/13 testes passando
- [x] Auditoria da integração (03/10/2026): nC18/Ph trocados no m/z 85 quando o nC18 domina (B01POCF0625) — conferência pela ordem de eluição entre nC16 e nC19, volta a bater com o artigo publicado; óleo combustível com metilfenantreno n.d. (T02GABZ0724, 1-MP em traço) — razões cru×refinado como estimativa marcada (n.d. = 0 na soma) só quando Ant/(Ant+P) > 0,05, ponto vazado no gráfico; perfil de refinado (Ant/(Ant+P) > 0,05 e 2-MA/ΣMP > 0,04) cadastra amostra nova como Combustível e vira alerta no Dashboard para as já cadastradas
- [x] Regerar `uml/classes.png` e incluir as classes novas nos Cap. 4 (dicionário: 10 classes) e Cap. 6 (listagens de ProfileIntegrationService e OriginSearchService) — PDF do Manual do Desenvolvedor recompilado
- [x] `.ts` (en_US/es): 655/655 traduzidas
- [x] Manual do Usuário: seções Importar pasta de cromatogramas, Gráficos, Cromatogramas e fotos, Ferramentas (busca de origem e óleos de referência)
- [x] Biblioteca de referência do Biomarker Guide (03/10/2026): 53 folhas GeoMark do cap. 18 (Peters et al. 2005, v. 2) transcritas do PDF e conferidas (%C27+%C28+%C29 = 100) em `src/core/dados/biblioteca_geomark.csv` (recurso Qt). O `oils_peters2005.csv`/`oil_ratios_peters2005.csv` antigo estava deslocado de uma folha (cada óleo com as propriedades da folha vizinha e dois blocos de razões de folhas diferentes) e saiu do repositório. `ReferenceLibraryService` (Ferramentas > Atualizar óleos de referência) corrige os 20 óleos já gravados e acrescenta os outros 33, com as razões convertidas para o catálogo (Ts/Tm → Ts/(Ts+Tm), C29 20S/R → C29αα 20S/(20S+20R), Gam/H30 = GA/C31R × C31R/H)
- [x] Busca de similaridade e origem (`OriginSearchService`, Ferramentas > Buscar similaridade e origem): método da correlação com Campos do artigo (z-score por razão de similaridade, r de Pearson nas razões em comum, faixa = todos os pares do grupo de referência); origem só sugerida com maioria de vizinhos de bacia conhecida dentro da faixa. Conferido no banco do artigo: Grupo A → Campos; Grupo B e T02GABZ0724 → não indicada
- [x] Menu Ferramentas deixou de ser "Em breve"
- [x] Testes: `tst_OriginSearch` (biblioteca, correção sem duplicar, busca) e `tst_UserWorkflows` (cadastro/edição/busca/exclusão em cascata, compostos com vírgula decimal e razão, comparação, estatística, classificação, exportação CSV/JSON/PDF, PCA/HCA, correlação, mesclagem, grupos e fotos, figuras PNG/SVG/PDF) — 15/15 conjuntos passando; varredura automática de todas as abas, botões e menus sem travamento nem aviso do Qt
- [x] Correções da auditoria: grupo sem cor/nome repetido (SampleGroupService), log da migração 4→5 que dizia "3 -> 4"

### Renomeação para GeoForense (out/2026)

- [x] Nome público "GeoBanco Forense" → **GeoForense**, subtítulo
  "Forensic Petroleum Geochemistry" (o programa deixou de ser só banco de
  dados: integração automática, razões, busca de origem, PCA, biblioteca
  de referência). Pacote `.deb` `geobanco-forense` → `geoforense`, com
  Conflicts/Replaces do nome antigo; instalador Windows `GeoForense.iss`
  com o mesmo AppId (upgrade, não programa novo); manuais
  `DocumentoMestre-GeoForense`/`ManualDoUsuario-GeoForense`. Continuam
  BDLGQF: executável, alvo CMake e pasta de dados (`~/.local/share/BDLGQF`
  - nenhum banco existente se perde).
- [x] Ícone próprio (`src/ui/resources/geoforense.svg`; PNGs 16-512 e
  `.ico` em `installer/icone/`, por `gera-icones.sh`): o selo, fino e com
  texto, sumia nos tamanhos de ícone. Janela, menu (tema hicolor), `.exe`
  e instalador do Windows usam o ícone; o selo fica no splash e nas
  boas-vindas. O nome no arco do selo virou letras giradas - o Qt (SVG
  Tiny) nunca desenhou o `textPath` antigo.
- [ ] Logos oficiais na tela de boas-vindas: UENF (assinatura vertical em
  SVG recebida em `.rar` RAR5, falta extrair), LabGeo e LENEP (pendentes).

### Notas de Polimento Visual (pendente, pós-Fase 10)

Registro de detalhes visuais notados durante o uso, sem prioridade pra
implementar agora — só pra não perder o detalhe até a hora certa.

- [x] **BLOCO 3 (resolvido)** Classificação, Relatórios e Comparar:
  espaço vazio grande abaixo dos formulários, controles colados no topo.
  Em Relatórios, o botão "Salvar Relatório..." desconectado no canto
  inferior direito.

  Classificação/Relatórios: não era só `addStretch()` sobrando - o
  formulário compacto ficava colado no topo com a folga JOGADA no
  rodapé sem uso nenhum, mesmo resultado visual de não ter stretch
  algum (`QVBoxLayout` sem stretch em lugar nenhum já deixa a sobra
  embaixo por padrão). Resolvido envolvendo os campos num
  `QVBoxLayout` próprio ("formLayout") ladeado por `addStretch(1)` dos
  dois lados no layout externo - centraliza o bloco compacto no espaço
  disponível em vez de colar no topo, título da página fica de fora do
  bloco centralizado (mantém a identidade da aba).

  Relatórios especificamente: o botão isolado longe dos campos tinha uma
  causa mais interessante que só "addStretch() no fim" - o
  `QStackedWidget` (m_selectorStack) crescia bem além do necessário pra
  uma única linha de combo (cada página é só um `QHBoxLayout` de uma
  linha), e o conteúdo de cada página ficava centralizado verticalmente
  dentro desse espaço extra que o stack reivindicava - confirmado
  rodando o programa de verdade ("Amostra(s):" flutuando no meio da
  página, não logo abaixo de "Tipo de relatório"). Resolvido travando
  `m_selectorStack` em `QSizePolicy::Fixed` (vertical) - trava a altura
  no `sizeHint()` da maior página, sem crescer à toa - e movendo o botão
  pra logo abaixo dos campos, alinhado à esquerda (antes ficava à
  direita com `addStretch()` ANTES dele, empurrando pro canto oposto).

  Comparar: em vez de `addStretch()` solto no fim, o gráfico ganhou
  fator de stretch próprio (`layout->addWidget(m_chartView, 1)`) - o
  gráfico absorve o espaço vertical sobrando em vez de deixar uma folga
  vazia abaixo dele (grau bem menor de espaço morto que os outros dois,
  como o usuário já tinha notado, por já ter um elemento de conteúdo
  real - o gráfico - pra crescer).

  De brinde: o botão "Salvar Classificação" esticava pra largura
  inteira da página (comportamento padrão de qualquer widget direto num
  `QVBoxLayout`, sem querer) - corrigido pra largura natural, alinhado à
  esquerda como as outras linhas do formulário.

  Testado de verdade nas três telas (harness descartável, main.cpp
  restaurado depois, db real nunca tocado): screenshots confirmando o
  formulário centralizado em Classificação/Relatórios, botão de
  Relatórios ao lado dos campos, e o gráfico de Comparar preenchendo o
  espaço (testado tanto vazio quanto com uma comparação real gerada).
- [x] **BLOCO 4 (resolvido)** Estatísticas: conteúdo em texto corrido sem
  cards, destoa do padrão visual do Dashboard.

  Cada seção (Grau API, Profundidade, Distribuição por País/Tipo/Status
  + os 3 gráficos) agora é um card próprio - `QFrame` com
  `StyleManager::cardStyleSheet()` + `StyleManager::applyCardShadow()`,
  mesmas duas chamadas que o Dashboard já usa em `addSummaryCard()` (não
  criou nada novo em `StyleManager` - reaproveitou o que já existia).
  Testado de verdade: screenshot mostrando cada seção como um card
  branco com borda/sombra separado, em vez do texto corrido anterior
  sem nenhuma divisão visual entre seções.
- [x] **BLOCO 1 (resolvido)** Dashboard: pizza "Distribuição por Tipo" em
  branco + rótulos do eixo X do gráfico de barras (nomes de bacia)
  cortados/espremidos.

  Investigado antes de corrigir (pedido explícito): a pizza em branco era
  só artefato de captura prematura (`QChart::SeriesAnimations` não tinha
  terminado) - confirmado rodando o programa de verdade com 5s de espera
  antes da screenshot, a pizza aparece completa sem nenhuma mudança de
  código. Os rótulos do eixo X, não: continuavam cortados/elididos pra
  "..." mesmo com 5s de espera - bug real, não artefato de captura.
  Rotacionar o rótulo (`setLabelsAngle(-90)`) não resolveu (o elide do
  `QBarCategoryAxis` usa a largura horizontal por categoria, independente
  do ângulo do texto). Causa raiz de verdade: duas coisas empilhadas -
  (1) `QAbstractAxis::truncateLabels` (padrão `true`) elide pra "..."
  mesmo com altura de sobra; (2) mesmo com `truncateLabels(false)`, o
  Qt Charts ainda pula rótulos alternados quando a altura por linha é
  pequena demais (22px não bastava, 34px resolveu). `DistributionChartView`
  trocado de barras verticais pra `QHorizontalBarSeries` (categoria no
  eixo Y, ganha altura de linha em vez de largura de coluna - escala pra
  qualquer quantidade de categorias) + `truncateLabels(false)` + altura
  mínima dinâmica (34px por linha). Dashboard especificamente: 17 bacias
  não cabem de forma útil num card de resumo mesmo com o eixo corrigido
  (a maioria contagem 1) - `DashboardWidget` agora colapsa pras 8 mais
  frequentes + "Outras" (agregado), mantendo o card compacto; o detalhe
  completo continua na aba Estatísticas (que já tem scroll, mostra todas
  as 14 categorias de país sem cortar nenhuma, testado de verdade).
- [x] **BLOCO 2 (resolvido)** `CorrelationDialog`: lista de biomarcadores
  virava um bloco azul sólido sem diferenciação entre itens quando vários
  seguidos estavam marcados; tabela de amostras candidatas mostrava só
  ~1 de 5 resultados sem rolar; legenda do radar cortava nomes de amostra
  parecidos pra "...".

  Lista de biomarcadores: investigado antes de corrigir - com seleção
  esparsa (itens não-consecutivos) a diferenciação já funcionava
  (confirmado rodando o programa de verdade), então a causa não era QSS
  vazando nem item delegate mal configurado; o problema real aparece com
  seleção CONSECUTIVA (uso normal: marcar 4-5 biomarcadores seguidos pro
  radar), que já é visualmente "um bloco" mesmo funcionando certo, sem
  nenhum separador entre itens. `border-bottom` via QSS no estado
  `:selected` não é respeitado pelo item delegate padrão (confirmado -
  regra não aparecia); resolvido com `QListWidget::setSpacing(2)`
  (propriedade nativa do `QListView`, não depende de QSS), cada item vira
  um "chip" com vão visível pro vizinho mesmo todos selecionados.

  Tabela de resultados: sem `setMinimumHeight()` própria, dividia o
  espaço vertical só pelo fator de stretch (2, contra 1 da lista e 3 do
  radar) - `setMinimumHeight(200)` (cabeçalho + 5 linhas), mesmo
  raciocínio do `setMinimumHeight(320)` já usado no radar.

  Esse ajuste expôs um problema de fundo pré-existente: o diálogo pede
  760x940 mas em telas baixas (1366x768, testado de verdade) o gerenciador
  de janela clampa pra ~696px de altura real - com mais altura mínima
  exigida pela tabela, o conteúdo passou a ficar espremido de novo.
  Resolvido envolvendo o conteúdo (exceto os botões, que ficam sempre
  visíveis) num `QScrollArea` - mesmo padrão já usado em Estatísticas/
  Biblioteca, evita espremer em vez de rolar.

  Legenda do radar: nomes cortavam pra "..." mesmo pré-elidindo o texto
  antes de entregar pro Qt Charts (`QLegend` não tem um `truncateLabels`
  como `QAbstractAxis` - reelide por cima mesmo com texto já curto,
  quando 6 séries dividem uma única linha horizontal, ~115px cada).
  Resolvido trocando a legenda pra vertical (`setAlignment(Qt::AlignRight)`)
  - cada nome ganha uma coluna inteira em vez de uma fatia de linha
  dividida por 6, mesma lógica do Bloco 1 (eixo vira orientação com mais
  espaço disponível). `Qt::ElideMiddle` mantido como rede de segurança
  pro único nome realmente longo do conjunto testado ("BC-C6-P1
  (Referência Bacia de Campos)", 38 caracteres) - preserva prefixo E
  sufixo, não só o início, testado de verdade mostrando "BC-C6-P1
  (R…a de Campos)" em vez de sumir com a parte que diferencia.
- [x] Comparar: resolvido junto com o Bloco 3 acima (gráfico ganhou
  fator de stretch, absorve o espaço em vez de deixar folga vazia).
- [x] **BLOCO 5 (resolvido)** Tabelas (`QTableWidget`) de Perfil
  Geoquímico e Correlação (e qualquer outra no mesmo padrão): grade de
  célula completa (linhas + colunas) pesada visualmente.

  Aplicado de forma uniforme em toda instância de `QTableWidget` do
  programa (5 no total: `GeochemistryTableWidget` - tabela de compostos
  E tabela de razões, `CorrelationDialog` - tabela de resultados,
  `ManageProfilesDialog`, `MergeDatabaseDialog`) - `setShowGrid(false)` +
  `setAlternatingRowColors(true)` em cada uma, propriedades nativas do
  `QTableView`, deliberadamente SEM depender de borda QSS por item (o
  Bloco 2 já provou que `QListWidget::item:selected { border-bottom }`
  não é respeitado pelo delegate padrão - mesma classe de problema
  esperada em regra equivalente por célula/linha de `QTableWidget`).
  `alternate-background-color` acrescentado à regra `QTableWidget` já
  existente em `StyleManager::styleSheet()` (usa o tom `background`,
  o mesmo já usado pro fundo da janela contra os cards brancos -
  nenhuma cor nova) - essa propriedade É respeitada em nível de widget
  pelo QSS, diferente da borda por item/estado.

  Testado de verdade (harness descartável, main.cpp restaurado depois,
  db de teste real): screenshot da tabela de Razões Diagnósticas em
  Perfil Geoquímico mostrando listras alternadas claramente visíveis
  (branco/cinza claro) sem nenhuma linha de grade entre células, e
  screenshot da tabela de resultados do `CorrelationDialog` (busca real
  de correlação executada, 5 amostras candidatas) com o mesmo padrão.
  A tabela de compostos brutos (FID/MS) usa exatamente o mesmo código -
  nenhuma amostra do banco de teste tinha compostos cadastrados pra
  gerar linhas, mas a mudança é estrutural e idêntica à da tabela de
  razões (mesma classe, mesmo `setupUi()`), não precisa de teste
  separado por dado.
- [x] **BLOCO 6 (resolvido)** Sistema de tokens central via QSS: cor de
  destaque, 3 tons de cinza, raio de canto e escala de espaçamento
  padronizados em todo o programa.

  Cor de destaque, os 3 tons de cinza (`background`/`surface`/`border`,
  mais `textPrimary`/`textSecondary`) e o raio de canto já estavam
  centralizados em `ThemeManager`/`StyleManager` desde a Fase 9 - não
  precisaram de trabalho novo, só confirmação de que já cobriam o
  pedido. A lacuna real era a escala de espaçamento: existia só
  `ThemeManager::spacing()` (12px, um valor fixo sem degraus),
  com margens/espaçamentos de layout usando números soltos (12, 16, 20)
  espalhados pelos `setupUi()` de cada widget em vez de referenciar um
  token comum.

  `ThemeManager` ganhou 4 degraus fixos: `spacingXS()` (8px, folga
  apertada), `spacing()` (12px, padrão entre campos/linhas - nome
  mantido, já era usado assim antes da escala existir), `spacingMD()`
  (16px, margem padrão de página/diálogo) e `spacingLG()` (24px,
  separação entre seções/blocos maiores). Todo `setupUi()` de aba/
  diálogo trocado pra referenciar os tokens em vez do número solto -
  cobre as 8 abas da `MainWindow` e os diálogos principais
  (`AddOilDialog`, `ManageProfilesDialog`, `MergeDatabaseDialog`,
  `CorrelationDialog`). Diálogos que usavam `20` de margem (fora da
  escala de 4 degraus) passaram a usar `spacingLG()` (24) - diferença
  de 4px, imperceptível isoladamente, mas fecha a consistência pedida
  ("padronização, não redesign" - nenhuma cor/raio mudou, só o
  espaçamento convergiu pra escala única). Micro-espaçamentos internos
  de card (padding entre nome/badge num `OilCardWidget`, por exemplo)
  ficaram de fora de propósito - são mais finos que o degrau mínimo
  (8px) e não fazem parte da escala de layout de página pedida.

  Testado de verdade (harness descartável, main.cpp restaurado depois,
  db real nunca tocado - só cópia em scratchpad): screenshots do
  Dashboard (sanity - nada deveria mudar visualmente, confirmado),
  Análise Multivariada (página inteira usando `spacingLG()` de
  margem), `AddOilDialog` e `CorrelationDialog` (diálogos com a mesma
  margem nova) - todos renderizando limpos, sem sobreposição/corte.

  **Complemento (resolvido)**: título de cada card da tela de
  boas-vindas (grid de abas + painéis "Fontes de dados"/"Equipe"/
  "Orientação"/"Apoio institucional") tinha uma caixa com borda
  arredondada só ao redor do texto do título, redundante com a borda
  do card por fora. Causa raiz real: `QLabel` é subclasse de `QFrame`
  no Qt, então a regra `QFrame { border: 1px solid ...; border-radius:
  ...px; }` de `StyleManager::cardStyleSheet()` - aplicada via
  `setStyleSheet()` no `QFrame` do card - também casa com qualquer
  `QLabel` filho sem `border` próprio, não só com o `QFrame` em si.
  Confirmado que é bug real (não artefato de captura automatizada):
  reproduzido também com `DISPLAY=:0` numa sessão gráfica de verdade
  (GNOME/Wayland), não só sob `QT_QPA_PLATFORM=offscreen`; e sistêmico,
  não exclusivo da tela de boas-vindas - o mesmo padrão apareceu nos
  cards de resumo do Dashboard (`DashboardWidget::addSummaryCard()`,
  confirmado num recorte ampliado do screenshot já tirado pro Bloco 6 -
  até o valor grande "51" tem a caixa, só menos visível por trás dos
  dígitos grandes). Dashboard/Biblioteca/Estatísticas ficaram de fora
  desta correção por escopo (só a tela de boas-vindas foi pedida) -
  **resolvido no restante do programa logo depois, ver abaixo.**

  Corrigido com `border: none;` explícito em cada `QLabel` afetado
  dentro dos cards da tela de boas-vindas (`WelcomeDialogCards.cpp`:
  título e descrição de cada card de aba; `WelcomeDialogPanels.cpp`:
  `makeBodyLabel()` e o nome de cada instituição no painel "Apoio
  institucional"; `WelcomeDialog.cpp`: `makeSectionTitle()`, usado
  pelos 4 títulos de painel). Testado de verdade (harness descartável,
  `DISPLAY=:0` real, main.cpp restaurado depois): screenshot completo
  (com rolagem até o fim) confirmando que sobrou só a borda externa de
  cada card em toda a tela - grid de 7 abas, "Fontes de dados",
  "Equipe"/"Orientação" e "Apoio institucional" (incluindo os nomes
  "UENF"/"LabGeo"/"LENEP" sob os círculos tracejados) - sem nenhuma
  caixa extra ao redor de título ou texto.

  **Complemento 2 (resolvido) - resto do programa**: varredura completa
  em todo `src/ui` por qualquer outro `QLabel` filho de um `QFrame`
  estilizado com `StyleManager::cardStyleSheet()` (a única regra QSS do
  programa com um `border:` num seletor de tipo `QFrame` puro - a folha
  de estilo global `StyleManager::styleSheet()` não tem essa regra,
  então só quem chama `cardStyleSheet()` está em risco, confirmado
  grepando por `cardStyleSheet`/`border:` em todo `src/ui` antes de
  corrigir, não só nos lugares já suspeitos). Achados e corrigidos (5
  `QLabel` a mais, em 3 arquivos, além dos já corrigidos na tela de
  boas-vindas):
  - `DashboardWidget::addSummaryCard()`: `titleLabel` ("Total de
    Óleos" etc.) E `valueLabel` ("51" etc.) - os dois, não só o
    título (o "51" também tinha a caixa, só menos visível atrás dos
    dígitos grandes, como já suspeitado no Complemento 1 acima).
  - `StatisticsWidget.cpp`: `headingLabel` (usado por `addSection()` E
    `addChartSection()` - "Grau API", "Distribuição por País" etc.) e
    `contentLabel` (o texto de estatística embaixo de cada título).
  - `OilCardWidget.cpp` (grid de cards da Biblioteca - achado extra da
    varredura, nem cogitado antes): TODOS os labels do card
    (`originLabel`, `nameLabel`, `formationLabel`, o label de Grau API)
    mais o badge de tipo (`background-color`/`border-radius` próprios,
    que já disfarçavam a borda extra mas ganharam `border: none;`
    também, por consistência) - o próprio `OilCardWidget` É o `QFrame`
    estilizado (herda `QFrame`, chama `setStyleSheet()` em si mesmo),
    então TODOS os labels do card inteiro estavam afetados. Este era o
    de maior impacto real - a Biblioteca (grid principal do programa)
    tinha a caixa fantasma em cada pedaço de texto de cada card, não só
    em títulos isolados.

  Varredura confirmou que Comparar/Classificação/Relatórios/Perfil
  Geoquímico/diálogos (`CorrelationDialog`, `AddOilDialog`,
  `ManageProfilesDialog`, `MergeDatabaseDialog`) não usam
  `cardStyleSheet()` em lugar nenhum - só títulos de página simples
  (`QLabel` direto num `QWidget` comum, sem `QFrame` de card por trás),
  fora de risco por construção, não por sorte.

  Testado de verdade (harness descartável, `DISPLAY=:0` real, main.cpp
  restaurado depois): screenshot do Dashboard, Estatísticas e
  Biblioteca confirmando só a borda externa de cada card, sem nenhuma
  caixa extra em nenhum texto - inclusive nos badges de tipo
  ("Natural"/"Derramado") e nos números grandes dos cards de resumo do
  Dashboard.
- [x] **BLOCO 7 (resolvido)** Mapa offline: grade de coordenadas com
  pontos coloridos, sem contorno de continentes — difícil situar
  geograficamente os pontos sem calcular lat/long de cabeça.

  `StaticMapView` ganhou `drawContinents()`, desenhado entre o fundo e
  a grade de coordenadas: contorno de continente muito simplificado
  (derivado do dataset público Natural Earth 110m Land,
  naturalearthdata.com, domínio público), reduzido via Douglas-Peucker
  (epsilon ~1,5 grau) e filtrado pras massas de terra com área acima de
  um limiar - 10 anéis (América do Norte, América do Sul, Eurásia+
  África, Austrália, Groenlândia, Madagascar, Nova Guiné, Bornéu, mais
  2 ilhas árticas canadenses grandes), ~345 pontos no total, embutidos
  como coordenadas literais no próprio código (`continentOutlines()`,
  `StaticMapView.cpp`) - sem asset externo, mantendo o banco portátil
  (convencoes do projeto). Preenchido com o tom `background` (o mesmo já usado
  pro fundo da janela contra os cards brancos) contra o `surface`
  usado como "oceano" - reaproveita tokens existentes do Bloco 6 em
  vez de inventar cor nova.

  Antártida excluída de propósito: sem relevância pra origem de
  amostra de óleo, e é um anel circumpolar que atravessa o
  antimeridiano várias vezes - a heurística usada pra não desenhar uma
  linha reta falsa cortando o mapa inteiro (`moveTo` em vez de
  `lineTo` quando o salto de longitude bruto entre dois pontos
  consecutivos do mesmo anel passa de 180°) quebra esse anel em vários
  sub-traços que, preenchidos, fecham sozinhos e geram uma faixa
  diagonal espúria cruzando a tela - confirmado numa primeira rodada
  de teste real (screenshot mostrando o artefato), corrigido excluindo
  o anel na filtragem em vez de tentar um algoritmo de recorte de
  polígono contra o antimeridiano (fora de proporção pro pedido - "não
  precisa ser detalhado").

  Grade de lat/long (`drawGraticule()`) mudou de `ThemeManager::border()`
  sólido pra a mesma cor com alfa reduzido (~110/255) - mais fina
  visualmente, não compete mais com o contorno de continente por baixo,
  sem introduzir tom novo.

  Testado de verdade (harness descartável, main.cpp restaurado depois,
  cópia do banco real em scratchpad, banco real nunca tocado): rodar o
  programa de verdade confirmou que o mapa online (WebEngine) não
  renderiza sob a automação de screenshot deste ambiente (sem GPU/
  compositor real) - forçado o botão real "Usar mapa offline" (mesmo
  caminho que o usuário usaria sem internet) pra testar o
  `StaticMapView` de verdade, não um substituto. Banco de teste real
  (51 amostras) não tinha nenhuma com latitude/longitude preenchida
  (lacuna de dado pré-existente, fora do escopo deste bloco) - 3 pontos
  sintéticos inseridos só na cópia de teste (nunca no banco real)
  confirmaram visualmente que os pontos coloridos por tipo continuam
  desenhados corretamente por cima do contorno de continente e da
  grade, nas posições geográficas certas. Screenshot final: contorno
  de todos os continentes habitados reconhecível, grade fina e clara,
  sem a faixa diagonal da Antártida, pontos de amostra visíveis sobre
  terra e oceano.
- [x] **Verificações de fechamento (conferidas, sem bug)** - 3 suspeitas
  levantadas depois do Bloco 7, investigadas com screenshot real
  (`DISPLAY=:0`) antes de mexer em qualquer código - nenhuma delas era
  bug, então nada foi corrigido, só confirmado:

  1. Sublinhado na legenda da pizza/cabeçalho de tabela: o texto do
     rótulo de FATIA do gráfico de pizza (`PieChartView`, ao lado da
     fatia, não a legenda de verdade embaixo) tem uma linha horizontal
     sob o texto - mas é a linha de conexão (leader line) que o Qt
     Charts desenha ligando o rótulo à fatia
     (`QPieSlice::setLabelVisible(true)`), coincidindo com a base do
     texto só porque as fatias são exatamente 50/50 (linha perfeitamente
     horizontal). Comportamento nativo do Qt Charts, não QSS - mecanismo
     diferente do bug QFrame/QLabel do Bloco 6. A legenda de verdade
     (quadrinho colorido + texto, embaixo do gráfico) não tem sublinhado
     nenhum. Cabeçalhos de `QTableWidget` (Correlação, Perfil
     Geoquímico): zoom real confirma só a borda inferior de toda a
     LINHA do cabeçalho (separador intencional, `QHeaderView::section`),
     bem abaixo do texto - sem sublinhado por célula.
  2. Overflow do menu de abas: `tabBar()->sizeHint().width()` = 890px
     pra mostrar as 9 abas sem cortar (medido via `qDebug`, não
     estimado) e `elideMode() == Qt::ElideNone` - texto nunca é
     truncado/elidido. Abaixo de 890px (cenário real: metade de uma
     tela de 1366px = 683px) aparecem setas de rolagem escondendo as
     últimas abas (`Perfil Geoquímico`/`Mapa`/`Análise Multivariada`),
     confirmado forçando 600px num teste isolado - mas o texto continua
     completo assim que a aba escondida é revelada, nunca vira
     "Análise Multivari...". Decisão: não editar os rótulos das abas
     nesta verificação - abreviar exigiria também sincronizar o
     Capítulo 8 (manual do usuário) e as telas já documentadas na
     monografia, decisão de nomenclatura que fica pra quando/se for
     pedida explicitamente, não escopo de uma checagem de polimento.
  3. Contraste selecionado/não-selecionado na lista de biomarcadores do
     `CorrelationDialog`: testado com seleção intercalada (item 0 e 2
     marcados, 1 e 3 não, no mesmo screenshot) - azul/texto branco vs.
     branco/texto normal, nitidamente distinguíveis lado a lado.
- [ ] Splash/Boas-vindas: logo placeholder genérico ("I·D·L·G·L") — já
  registrado em outro lugar do planejamento como pendente dos logos
  oficiais UENF/LabGeo/LENEP; incluído aqui só pra manter as notas de
  polimento num lugar só.

---

## 4. Checklist técnico (coisas que vão morder se esquecidas)

Os 5 itens abaixo estavam sem marcar mesmo já implementados desde fases
anteriores - bookkeeping que não acompanhou o código na hora certa.
Confirmados um a um no código antes de marcar (não só assumido):

- [x] **BLOB, não caminho de arquivo**, pra imagens de FID/massas (banco portátil não pode depender de arquivo externo) - `Oil::fidImage()`/`msImage()` retornam `QByteArray`, confirmado em `Oil.h`
- [x] **Vírgula decimal**: dados geoquímicos digitados/importados podem vir em formato BR ("12450,5") — tratar no parser do `GeochemistryService` - `NumberParser` (`src/utils/`), usado por `GeochemistryService` e `GeochemistryTableWidgetSave`
- [x] **`std::shared_ptr<Oil>`**, não ponteiro cru, no cache do `OilService` — evita referência pendurada quando o cache recarrega - confirmado em `OilService.h` (`m_oilsCache` e todos os getters)
- [x] **Cascade delete** de compostos/razões ao excluir uma amostra - `ON DELETE CASCADE` nas duas FKs de `oil_id`, confirmado em `DatabaseManager.cpp`
- [x] **Migração de schema versionada** no `DatabaseManager`, a partir da Fase 7 (bancos `.db` de usuários não podem quebrar ao abrir uma versão nova do programa) - ver detalhe na seção 3 (Fase 7)
- [x] **Cross-compile evitado**: Windows compila em runner Windows de verdade via GitHub Actions, nunca cross-compile do Linux - `runs-on: windows-latest`, confirmado em `.github/workflows/build.yml`
- [x] **QPrinter/QTextDocument precisam de QApplication**, não basta QCoreApplication — sem isso dá segfault na inicialização de fontes, mesmo exportando PDF sem nenhuma janela (`ExportService::exportOilsToPDF`/`exportComparisonReport`/`exportStatisticalReport`)

---

## 5. Interface — reaproveitamento vs. ajuste

- Criado do zero na Fase 2 (não existia `StyleManager`/`ThemeManager` de código anterior — a versão que os citava foi abandonada): paleta de cores, cantos arredondados, espaçamento, sombra sutil (`QGraphicsDropShadowEffect`). Cards de fato (grid estilizado) ainda não existem — a Biblioteca é uma tabela simples até a fase que justifique o esforço
- Ajusta: `backdrop-filter: blur()` do CSS não existe nativamente em Qt Widgets; usar `QGraphicsBlurEffect` com moderação (mais pesado que o drop shadow, que já está em uso). Tratar como polimento opcional, primeiro a cortar se pesar na performance
- Novo (desenhar na hora da fase correspondente, não antes): telas de perfil geoquímico (Fase 5) e mapa (Fase 6)

---

## 6. Decisões já fechadas (não reabrir sem motivo forte)

| Tema | Decisão |
|---|---|
| Classificação | Manual, pelo usuário — sem machine learning |
| Compartilhamento entre labs | Arquivo `.db` portátil — sem nuvem |
| Mapa | Híbrido offline (padrão) + online (opcional) |
| Compostos geoquímicos | Nome livre, sem lista fixa |
| Razões | Calculadas automaticamente, editáveis manualmente |
| Plataformas-alvo | Linux + Windows, build nativo via CI |

---

### Ideias registradas para avaliação futura

- Gráfico de intemperismo (DPR% por razão tricíclica, destacando
  sensibilidade via correlação com marcadores de biodegradação OU
  dispersão alta — mesma lógica de `checar_intemperismo_triciclicos()`
  do script R, validável contra
  `Checagem_Triciclicos_vs_Biodegradacao.xlsx`). Usuário sinalizou que
  vai trazer uma forma alternativa de verificar intemperismo —
  aguardando antes de desenhar a implementação final.
- Cálculo de concentração (quantificação via padrão interno) para
  exportação em relatório. Precisa de modelo de quantificação real do
  usuário antes de desenhar — provavelmente exige schema novo no
  `CompoundMeasurement` (padrão interno, fator de diluição), o que
  aciona a migração de versão já construída na Fase 7.
