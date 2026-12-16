#=============================================================================================================================
# ANÁLISE MULTIVARIADA DE BIOMARCADORES — TARBALLS/BEACHROCKS x ÓLEOS DE REFERÊNCIA (BACIA DE CAMPOS E OUTRAS)
# Igor B. Souza — LENEP/UENF
#
# Fluxo original de estatística multivariada (importação, tratamento de dados ausentes, HCA,
# k-means, PCA e análise fatorial) baseado nas Aulas 1-3 "Técnicas Multivariadas com R" do LAMET,
# que usam dados meteorológicos do INMET como exemplo didático. Este script ADAPTA esse mesmo
# fluxo e a mesma lógica de código para a nossa atividade de caracterização geoquímica forense de
# biomarcadores (razões diagnósticas de m/z 191, 217 e 259, e extensões de m/z 83, 184, 198, 228 e
# 231) -- trocando o objeto de estudo (temperatura por município -> razões de biomarcador por
# amostra de óleo), mas mantendo a mesma espinha dorsal estatística e, sempre que possível, os
# mesmos nomes de pacotes/funções das aulas originais. Comentários ao longo do script explicam o
# que cada gráfico/função faz e por quê, no mesmo espírito didático do material original.
#=============================================================================================================================

# Caso o script abra com problemas na codificação (acentos não interpretados):
# File > Reopen with Encoding > Escolher o UTF-8 > Ok

#-----------------------------------------------------------------------------------------------------------------------------
# ESTRUTURA ESPERADA DO ARQUIVO .XLSX (Modelo_Biomarcadores_33vars.xlsx, aba "Dados_Biomarcadores"):
#
# Linhas 1-3 da aba são título/instruções/banda de grupo (m/z 191 | 217 | 259) — não são dados.
# Linha 4 é o cabeçalho real: ID, Grupo, e as 33 variáveis.
# Por isso a importação abaixo usa skip = 3 para pular direto para o cabeçalho real.
#
# Coluna 1: ID da amostra (ex.: "B09-PIAC-0124", "BC-C5-P1")
# Coluna 2: Grupo -- preencha com "A", "B" ou "C" nas amostras, e "O" (de Óleo) nas 5 referências
#           da Bacia de Campos. É esse preenchimento que ativa a análise focada por grupo (seção 6).
# Colunas 3 em diante: as 33 variáveis, NESTA ORDEM FIXA -- 16 de m/z 191, 16 de m/z 217, 1 de m/z 259.
#
# Lendo direto do .xlsx evita o problema de separador decimal/ponto-e-vírgula da exportação para
# .csv — o Excel já guarda os números como número, não como texto formatado por localidade.
#
# Ajuste ID_COLS abaixo se sua planilha tiver mais colunas de identificação (ex.: bacia, campanha, praia).
#-----------------------------------------------------------------------------------------------------------------------------

# Pacotes necessários -------------------------------------------------------------------------------------------------------
# install.packages(c("readxl","writexl","dplyr","factoextra","ggplot2","ggcorrplot","cowplot","dendextend","psych","fmsb","pheatmap","ggrepel"))
# Opcionais (só para o diagrama ternário e o SIMPROF -- o script pula essas duas etapas com aviso
# se não estiverem instalados, o resto roda normalmente): install.packages(c("ggtern","clustsig"))

library(readxl)        # Importação direta do .xlsx
library(writexl)       # Exportação dos resultados direto em .xlsx
library(dplyr)         # Manipulação de dados
library(factoextra)    # HCA, PCA, visualizações
library(ggplot2)        # Gráficos
library(ggcorrplot)    # Matriz de correlação
library(cowplot)       # Painéis de gráficos
library(dendextend)    # Comparação de dendrogramas
library(fmsb)          # Gráficos estrela (radar)
library(pheatmap)      # Shade plot + dendrograma alinhado
library(ggrepel)       # Rótulos sem sobreposição nos cross-plots
# ggtern e clustsig NÃO são carregados com library() de propósito -- o ggtern substitui várias
# funções centrais do ggplot2 (ggplot, theme_bw, ggsave etc.) quando anexado, o que bagunçaria
# silenciosamente todos os OUTROS gráficos do script. Em vez disso, usamos ggtern::/clustsig::
# diretamente nas duas únicas funções que precisam deles (ver 5.5 e a seção de SIMPROF).

#=============================================================================================================================
# 1. PASTAS DE RESULTADOS
#=============================================================================================================================

# Cada "conjunto" analisado (Geral, Grupo_A, Grupo_B, Grupo_C...) ganha sua própria subpasta em
# "Resultados", cada uma com 4 subpastas: Tabelas, Graficos_Analise_Multivariada (WSS, dendrograma,
# SIMPROF, shade plot, PCA, silhueta -- o "motor" estatístico), Graficos_Estrela (radares) e
# Graficos_CrossPlots_Referencias (cross-plots e correlação vs. referências -- comparações
# geoquímicas diretas com os óleos da Bacia de Campos e o que elas implicam sobre fonte/intemperismo).
criar_pastas_conjunto <- function(nome_conjunto) {
  base <- file.path("Resultados", nome_conjunto)
  pastas <- list(
    tabelas     = file.path(base, "Tabelas"),
    multi       = file.path(base, "Graficos_Analise_Multivariada"),
    estrela     = file.path(base, "Graficos_Estrela"),
    crossplots  = file.path(base, "Graficos_CrossPlots_Referencias")
  )
  invisible(lapply(pastas, dir.create, recursive = TRUE, showWarnings = FALSE))
  pastas
}

#=============================================================================================================================
# 2. IMPORTAÇÃO DOS DADOS (direto do .xlsx)
#=============================================================================================================================

# file.choose() abre o seletor de arquivo; escolha o .xlsx já preenchido.
# sheet = "Dados_Biomarcadores" garante que lê a aba certa (não a "Legenda").
# skip = 3 pula título/instruções/banda de grupo, indo direto para o cabeçalho real (linha 4).
dados <- read_excel(file.choose(), sheet = "Dados_Biomarcadores", skip = 3)

dados <- as.data.frame(dados)
str(dados)              # Confirma estrutura e classes das colunas — TODAS as 33 variáveis devem aparecer como num/dbl.
print(summary(dados))   # Resumo — verificar quantidade de NA por variável.

# Se alguma variável aparecer como "chr" (texto) em vez de número no str() acima, é sinal de que
# alguma célula daquela coluna foi preenchida com texto (ex.: "n.d.", espaço, vírgula solta) em vez
# de número — corrija a célula no Excel e rode a importação de novo.

# Número de colunas de identificação (ID + Grupo). Ajuste se necessário.
ID_COLS <- 2

# Nome da coluna de agrupamento (preencher com A/B/C nas amostras e "O" nas referências).
GRUPO_COL <- "Grupo"

#-----------------------------------------------------------------------------------------------------------------------------
# CONTROLES DE ESCOPO DESTA RODADA
#-----------------------------------------------------------------------------------------------------------------------------

# Por decisão de vocês (05/08/2026), esta rodada foca só em: gráficos estrela, PCA, HCA,
# dendrograma e dendrograma+shade plot, usando SOMENTE as 33 razões originais. Os cross-plots,
# ternário, correlação vs. referências e PCA "recalcitrante" (tudo que depende de colunas extras
# como TPP/H30, TAS etc.) ficam DESLIGADOS aqui -- mas o código continua no script, pronto pra
# ligar de novo quando vocês quiserem: é só trocar RODAR_CROSSPLOTS_E_EXTRAS para TRUE.
USAR_SOMENTE_33_VARIAVEIS <- TRUE
RODAR_CROSSPLOTS_E_EXTRAS <- FALSE

# Cores FIXAS para os grupos A/B/C/O -- usadas em todo gráfico que colore por Grupo (GC-FID), pra
# cada grupo manter sempre a mesma cor em qualquer gráfico/conjunto, em vez da paleta automática
# reatribuir cores diferentes a cada plot.
CORES_GRUPO <- c(A = "#2CA02C", B = "#1F77B4", C = "#D62728", O = "#000000")

#=============================================================================================================================
# 3. ORGANIZAÇÃO DA MATRIZ DE VARIÁVEIS
#=============================================================================================================================

# Selecionando apenas as 33 variáveis numéricas (m/z 191, 217, 259):
vars <- dados[, -(1:ID_COLS)]

if (USAR_SOMENTE_33_VARIAVEIS && ncol(vars) > 33) {
  cat("USAR_SOMENTE_33_VARIAVEIS = TRUE -- ignorando", ncol(vars) - 33,
      "coluna(s) extra(s) nesta rodada (ficam disponíveis no Excel pra quando vocês quiserem religar).\n")
  vars <- vars[, 1:33, drop = FALSE]
}

#-----------------------------------------------------------------------------------------------------------------------------
# 2.9 REMOÇÃO DE COLUNAS INTEIRAMENTE VAZIAS (ainda não preenchidas)
#-----------------------------------------------------------------------------------------------------------------------------

# Diferente de um NA pontual (não-detecção numa amostra específica, que TEM significado analítico
# e é preservado -- ver 3.1 abaixo), uma coluna 100% vazia normalmente significa que vocês ainda
# não preencheram aquele dado (ex.: TAS/Phen, DBT/P antes de terem os picos de m/z184/228
# selecionados). Se essas colunas ficassem no na.omit() de baixo, TODA amostra teria NA nelas e a
# análise inteira zeraria (foi exatamente isso que aconteceu: 'x' is empty no cor()). Por isso são
# excluídas aqui, automaticamente, com aviso -- e voltam a entrar sozinhas assim que forem preenchidas.
colunas_vazias <- sapply(vars, function(x) all(is.na(x)))
if (any(colunas_vazias)) {
  cat("Coluna(s) totalmente vazia(s) -- ainda não preenchida(s), excluída(s) da análise por enquanto:",
      paste(names(vars)[colunas_vazias], collapse = ", "), "\n")
  vars <- vars[, !colunas_vazias, drop = FALSE]
}

#-----------------------------------------------------------------------------------------------------------------------------
# 3.0 REMOÇÃO DE LINHAS COMPLETAMENTE VAZIAS E CHECAGEM DE ID DUPLICADO
#-----------------------------------------------------------------------------------------------------------------------------

linhas_vazias <- rowSums(!is.na(vars)) == 0
if (any(linhas_vazias)) {
  cat("Linhas completamente vazias removidas do arquivo:", sum(linhas_vazias), "\n")
  dados <- dados[!linhas_vazias, ]
  vars  <- vars[!linhas_vazias, ]
}

ids <- dados[[1]]
if (any(duplicated(ids))) {
  cat("ATENÇÃO -- ID(s) duplicado(s) com dados em mais de uma linha:\n")
  print(unique(ids[duplicated(ids)]))
  stop("Corrija as linhas duplicadas no Excel antes de continuar (script interrompido).")
}

rownames(vars) <- ids
str(vars)

#-----------------------------------------------------------------------------------------------------------------------------
# 3.1 TRATAMENTO DE VALORES AUSENTES (NA)
#-----------------------------------------------------------------------------------------------------------------------------

# IMPORTANTE: razões diagnósticas de biomarcadores NÃO devem ser imputadas estatisticamente
# (mice/pmm) — um NA aqui normalmente significa não-detecção, co-eluição ou DPR >5%, ou seja, tem
# significado analítico, não é ausência aleatória. Por isso a abordagem é listwise deletion (na.omit).

cat("Amostras com pelo menos um NA:\n")
print(rownames(vars)[!complete.cases(vars)])

vars.completo <- na.omit(vars)

cat("\nAmostras removidas por dados incompletos:", nrow(vars) - nrow(vars.completo), "\n")
cat("Amostras remanescentes para a análise multivariada:", nrow(vars.completo), "\n")

# Grupo de cada amostra remanescente, já alinhado linha-a-linha com vars.completo:
grupo.completo <- dados[[GRUPO_COL]][complete.cases(vars)]

# Índices fixos das colunas por m/z, conforme a ordem do template (191 -> 217 -> 259):
# cols_217_259 usa ncol() em vez de um número fixo, para se adaptar automaticamente se você
# adicionar colunas novas no final (ex.: TPP/H30, usada no cross-plot da seção 5.6) sem quebrar nada.
cols_191     <- 1:16
cols_217_259 <- 17:ncol(vars.completo)

# Escala FIXA para os gráficos estrela (igual a todos os eixos, como no Excel) -- calculada a
# partir de TODAS as amostras (vars.completo), para que Geral e todos os grupos usem a mesma
# escala e fiquem visualmente comparáveis entre si.
#
# Usamos o percentil 90 em vez do máximo absoluto: algumas razões (ex.: Tr29/Tr28, Hop/Ster) têm
# outliers bem mais altos que a maioria dos valores (~9 e ~55, respectivamente), e usar o máximo
# absoluto faz a escala inteira "esticar" pra acomodar 1-2 pontos extremos, espremendo todo o
# resto perto do centro -- exatamente o efeito que ficou diferente do gráfico do Excel. Com o
# percentil 90, a régua reflete a faixa típica dos dados; os poucos pontos acima do percentil 90
# simplesmente "estouram" o anel externo do gráfico (visualmente cortados), em vez de dominar a escala.
max_estrela_191     <- ceiling(quantile(as.matrix(vars.completo[, cols_191]), 0.90, na.rm = TRUE) * 10) / 10
max_estrela_217_259 <- ceiling(quantile(as.matrix(vars.completo[, cols_217_259]), 0.90, na.rm = TRUE) * 10) / 10

cat("Escala fixa usada nos gráficos estrela -- m/z191: 0 a", max_estrela_191,
    "| m/z217+259: 0 a", max_estrela_217_259,
    "(baseada no percentil 90 dos dados; ajuste manualmente as duas linhas acima se quiser outro valor,",
    "ex.: max_estrela_191 <- 1.4 para igual ao Excel)\n")

#=============================================================================================================================
# 4. MATRIZ DE CORRELAÇÃO ENTRE VARIÁVEIS (checagem de redundância -- feita uma vez, com todas as amostras)
#=============================================================================================================================

pastas_geral <- criar_pastas_conjunto("Geral")

Cor.dados <- cor(vars.completo, method = "pearson", use = "pairwise.complete.obs")

p_corr <- ggcorrplot(Cor.dados,
                      hc.order = TRUE,
                      type = "lower",
                      lab = FALSE,
                      method = "circle",
                      colors = c("tomato2", "white", "springgreen3"),
                      legend.title = "Correlação",
                      ggtheme = theme_bw) +
  theme(axis.text.x = element_text(angle = 90, size = 6),
        axis.text.y = element_text(size = 6))
print(p_corr)
ggsave(file.path(pastas_geral$multi, "00_Matriz_Correlacao_Variaveis.png"), plot = p_corr, width = 10, height = 9, dpi = 300)

# Pares com |r| muito próximo de 1 indicam redundância — considere discutir com a Eliane se
# vale reduzir alguma variável antes da PCA/HCA. Essa checagem é sobre as VARIÁVEIS (as 33 razões)
# e não muda entre Geral/grupos, por isso só é feita uma vez.

#=============================================================================================================================
# 5. FUNÇÕES REUTILIZÁVEIS
#=============================================================================================================================

# 5.1 Estatística descritiva por razão (DP amostral e DPR%) -------------------------------------------------------------------
# Critério de confiabilidade (Bárbara Diniz, UENF 2017): DPR < 5% indica razão reprodutível dentro
# de um conjunto de amostras que se espera pertencerem à mesma fonte.
resumo_dpr <- function(df) {
  data.frame(
    Variavel = names(df),
    N        = sapply(df, function(x) sum(!is.na(x))),
    Media    = round(sapply(df, function(x) mean(x, na.rm = TRUE)), 4),
    DP       = round(sapply(df, function(x) sd(x, na.rm = TRUE)), 4),
    DPR_pct  = round(sapply(df, function(x) 100 * sd(x, na.rm = TRUE) / mean(x, na.rm = TRUE)), 2),
    row.names = NULL
  )
}

# 5.2 Gráfico estrela (radar) reutilizável --------------------------------------------------------------------------------------
grafico_estrela <- function(subset_vars, titulo, arquivo_png,
                             cores = NULL, maximo_manual = NULL, minimo_manual = NULL,
                             largura = 11, altura = 9,
                             fonte = "Formato baseado em Silva e Silva 2001 (UFRJ) e nos radares de terpanos/esteranos usados em Azevedo/Nascimento et al. 2025 (Energy & Fuels)") {

  if (is.null(maximo_manual)) {
    maximos <- apply(subset_vars, 2, max, na.rm = TRUE)
  } else {
    maximos <- rep(maximo_manual, ncol(subset_vars))
  }
  if (is.null(minimo_manual)) {
    minimos <- pmin(apply(subset_vars, 2, min, na.rm = TRUE), 0)
  } else {
    minimos <- rep(minimo_manual, ncol(subset_vars))
  }

  dados_radar <- rbind(Max = maximos, Min = minimos, as.data.frame(subset_vars))

  if (is.null(cores)) cores <- rainbow(nrow(subset_vars))

  n_series    <- nrow(subset_vars)
  legend_cex  <- if (n_series > 20) 0.45 else if (n_series > 10) 0.55 else 0.7
  legend_ncol <- max(1, ceiling(n_series / 15))

  desenhar <- function() {
    radarchart(dados_radar,
               pcol = cores, plwd = 1.5, plty = 1,
               cglcol = "grey70", cglty = 1,
               axislabcol = "grey30", vlcex = 0.7,
               title = titulo)
    legend("topright", legend = rownames(subset_vars), col = cores,
           lty = 1, lwd = 2, bty = "n", cex = legend_cex, ncol = legend_ncol)
    if (!is.null(fonte)) mtext(fonte, side = 1, line = 3, cex = 0.6, col = "grey45", font = 3)
  }

  desenhar()
  png(arquivo_png, width = largura, height = altura, units = "in", res = 300)
  desenhar()
  dev.off()
}

# 5.3 Checagem de sensibilidade a intemperismo entre tricíclicos -----------------------------------------------------------------
# Correlaciona cada razão tricíclica candidata (m/z191) com índices de biodegradação já presentes
# no próprio conjunto de 33 (NH28/H30, NH29/H30 -- norhopanos, indicador clássico de biodegradação
# severa). Um |r| alto sugere que a dispersão dessa razão entre as amostras é puxada por grau de
# intemperismo, não por heterogeneidade de fonte -- candidata a sair de um PCA "recalcitrante".
#
# IMPORTANTE: só o |r| não basta. Em grupos pequenos (n=10-20), é fácil qualquer par de variáveis
# emplacar |r| >= 0.5 só por ruído amostral, sem relação real -- por isso exigimos também
# SIGNIFICÂNCIA ESTATÍSTICA (p < alfa, via cor.test) nesse critério de correlação.
#
# MAS: correlação com NH28/H30 e NH29/H30 só pega degradação BIOLÓGICA. Os tricíclicos leves
# (Tr21, Tr22, Tr23) também são sensíveis a evaporação/water-washing -- um processo FÍSICO, que não
# tem por que correlacionar com norhopano (indicador biológico). Um teste baseado só em correlação
# com NH28/H30 deixaria passar essa segunda via de alteração, sinalizando poucas variáveis mesmo
# sabendo que os tricíclicos como classe são vulneráveis.
#
# Por isso o critério final é uma OU (não E) entre dois mecanismos independentes:
#   (a) Sensivel_Correlacao: |r| >= limiar E p < alfa vs. NH28/H30 ou NH29/H30 (via biodegradação)
#   (b) Sensivel_DPR: DPR% (dispersão entre as amostras do próprio conjunto) >= limiar_dpr
#                     (dispersão alta por qualquer motivo, incluindo evaporação/water-washing)
# Qualquer um dos dois já sinaliza a variável -- por isso a lista tende a ficar mais abrangente.
checar_intemperismo_triciclicos <- function(df, limiar = 0.5, alfa = 0.05,
                                             limiar_dpr = 28, resumo_dpr_df = NULL) {
  candidatos <- intersect(
    c("Tr22/Tr21", "Tr24/Tr23", "Tet24/Tr26", "Tr26/Tr25", "Tr29/Tr28", "Ts/(Ts+Tm)", "Tr23/H30"),
    colnames(df)
  )
  indices_biodeg <- intersect(c("NH28/H30", "NH29/H30"), colnames(df))

  if (length(candidatos) == 0) return(NULL)

  tabela <- data.frame(Variavel = candidatos, stringsAsFactors = FALSE)

  if (length(indices_biodeg) > 0) {
    p_valores <- data.frame(Variavel = candidatos, stringsAsFactors = FALSE)
    for (idx in indices_biodeg) {
      tabela[[idx]] <- sapply(candidatos, function(v) {
        round(suppressWarnings(cor(df[[v]], df[[idx]], use = "pairwise.complete.obs")), 3)
      })
      p_valores[[paste0("p_", idx)]] <- sapply(candidatos, function(v) {
        teste <- suppressWarnings(tryCatch(cor.test(df[[v]], df[[idx]]), error = function(e) NULL))
        if (is.null(teste)) NA_real_ else round(teste$p.value, 4)
      })
    }
    tabela$Max_abs_r    <- apply(abs(as.matrix(tabela[, indices_biodeg, drop = FALSE])), 1, max)
    tabela$Min_p_valor  <- apply(as.matrix(p_valores[, paste0("p_", indices_biodeg), drop = FALSE]), 1, min, na.rm = TRUE)
    tabela$Sensivel_Correlacao <- (tabela$Max_abs_r >= limiar) & (tabela$Min_p_valor < alfa)
  } else {
    tabela$Max_abs_r <- NA_real_; tabela$Min_p_valor <- NA_real_
    tabela$Sensivel_Correlacao <- FALSE
  }

  # Critério (b): DPR% alto dentro do próprio conjunto (pega dispersão por qualquer via de alteração)
  if (!is.null(resumo_dpr_df)) {
    tabela$DPR_pct <- resumo_dpr_df$DPR_pct[match(tabela$Variavel, resumo_dpr_df$Variavel)]
  } else {
    tabela$DPR_pct <- NA_real_
  }
  tabela$Sensivel_DPR <- !is.na(tabela$DPR_pct) & (tabela$DPR_pct >= limiar_dpr)

  tabela$Sensivel_Intemperismo <- tabela$Sensivel_Correlacao | tabela$Sensivel_DPR
  tabela
}

# 5.4 Correlação vs. referências -- reutilizável para o conjunto completo E o recalcitrante -----------------------------------
# Recebe uma matriz de correlação amostra-a-amostra já pronta (cor_amostras) e gera a tabela
# "melhor referência", o gráfico de barras e o heatmap. sufixo_arquivo/sufixo_titulo permitem
# rodar duas vezes no mesmo conjunto (ex.: "" para todas as variáveis, "_Recalcitrante" para o
# PCA sem os tricíclicos sensíveis a intemperismo) sem sobrescrever os arquivos um do outro.
gerar_correlacao_vs_referencias <- function(cor_amostras, pastas, refs_prefixos, limiar_r, nome_conjunto,
                                             sufixo_arquivo = "", sufixo_titulo = "") {
  padrao_refs      <- paste0("^(", paste(refs_prefixos, collapse = "|"), ")")
  refs_disponiveis <- colnames(cor_amostras)[grepl(padrao_refs, colnames(cor_amostras))]

  if (length(refs_disponiveis) == 0) {
    cat("Nenhuma referência (Grupo 'O') encontrada", sufixo_titulo, "-- pulando comparação com referências.\n")
    return(data.frame())
  }

  cor_vs_refs <- cor_amostras[, refs_disponiveis, drop = FALSE]

  melhor_ref <- data.frame(
    Amostra                 = rownames(cor_vs_refs),
    Referencia_Mais_Proxima = colnames(cor_vs_refs)[apply(cor_vs_refs, 1, which.max)],
    r                       = round(apply(cor_vs_refs, 1, max), 4)
  )
  melhor_ref <- melhor_ref[!(melhor_ref$Amostra %in% refs_disponiveis), ]
  melhor_ref <- melhor_ref[order(-melhor_ref$r), ]
  print(melhor_ref)

  # Gráfico de barras -- quem "bate" com as referências e quem não --------------------------------------------------------
  if (nrow(melhor_ref) > 0) {
    melhor_ref_plot <- melhor_ref
    melhor_ref_plot$Correlaciona <- ifelse(melhor_ref_plot$r >= limiar_r, "Sim", "Não")
    melhor_ref_plot$Amostra <- factor(melhor_ref_plot$Amostra,
                                       levels = melhor_ref_plot$Amostra[order(melhor_ref_plot$r)])

    p_barras_ref <- ggplot(melhor_ref_plot, aes(x = Amostra, y = r, fill = Correlaciona)) +
      geom_col() +
      geom_hline(yintercept = limiar_r, linetype = "dashed", color = "black") +
      coord_flip() +
      scale_fill_manual(values = c("Sim" = "seagreen3", "Não" = "tomato2")) +
      labs(title = paste0("Correlação com a referência mais próxima -- ", nome_conjunto, sufixo_titulo),
           subtitle = paste0("Linha tracejada = limiar de r = ", limiar_r, " (ajustável)"),
           x = NULL, y = "Maior r com uma referência", fill = "Acima do limiar?") +
      theme_bw(base_size = 10)
    print(p_barras_ref)
    ggsave(file.path(pastas$crossplots, paste0("01_Barras_Correlacao_vs_Referencias", sufixo_arquivo, ".png")),
           plot = p_barras_ref, width = 8, height = max(5, 0.28 * nrow(melhor_ref_plot)), dpi = 300)
  }

  # Heatmap amostra x referência --------------------------------------------------------------------------------------------
  cor_vs_refs_amostras <- cor_vs_refs[!(rownames(cor_vs_refs) %in% refs_disponiveis), , drop = FALSE]
  if (nrow(cor_vs_refs_amostras) >= 2) {
    ordem_amostras <- rownames(cor_vs_refs_amostras)[hclust(dist(cor_vs_refs_amostras))$order]

    long_ref <- do.call(rbind, lapply(colnames(cor_vs_refs_amostras), function(refcol) {
      data.frame(Amostra = rownames(cor_vs_refs_amostras), Referencia = refcol,
                 r = cor_vs_refs_amostras[, refcol])
    }))
    long_ref$Amostra <- factor(long_ref$Amostra, levels = ordem_amostras)

    p_heat_ref <- ggplot(long_ref, aes(x = Referencia, y = Amostra, fill = r)) +
      geom_tile(color = "white") +
      scale_fill_gradient2(low = "tomato2", mid = "white", high = "springgreen3",
                            midpoint = 0.5, limits = c(-1, 1), name = "r") +
      labs(title = paste0("Amostra x Referência -- ", nome_conjunto, sufixo_titulo), x = NULL, y = NULL) +
      theme_minimal(base_size = 9) +
      theme(axis.text.y = element_text(size = 6), axis.text.x = element_text(angle = 30, hjust = 1))
    print(p_heat_ref)
    ggsave(file.path(pastas$crossplots, paste0("02_Heatmap_Amostras_vs_Referencias", sufixo_arquivo, ".png")),
           plot = p_heat_ref, width = 7, height = max(6, 0.22 * length(ordem_amostras)), dpi = 300)
  }

  melhor_ref
}

# 5.5 Cross-plots -- reutilizável, baseado nos gráficos usados nos artigos de referência do projeto --------------------------
# Gera um cross-plot X vs Y simples (2 razões diagnósticas), colorido por cluster do HCA, com
# rótulo de amostra. Se alguma das duas variáveis não existir no conjunto, pula com aviso em vez
# de quebrar -- assim funciona tanto pros conjuntos que só têm as 33 variáveis originais quanto
# pros que já tiverem colunas extras (ex.: TPP/H30).
gerar_crossplot <- function(vars_subset, var_x, var_y, pastas, nome_conjunto, cor_grupo = NULL,
                             titulo = NULL, numero_arquivo = "03", fonte = NULL) {
  if (!(var_x %in% colnames(vars_subset)) || !(var_y %in% colnames(vars_subset))) {
    cat("Cross-plot", var_y, "vs", var_x, "pulado para", nome_conjunto,
        "-- variável não encontrada neste conjunto.\n")
    return(invisible(NULL))
  }

  df_plot <- data.frame(Amostra = rownames(vars_subset),
                         X = vars_subset[[var_x]], Y = vars_subset[[var_y]])
  if (!is.null(cor_grupo)) df_plot$Grupo <- as.factor(cor_grupo)

  p <- ggplot(df_plot, aes(x = X, y = Y, label = Amostra))
  p <- if (!is.null(cor_grupo)) p + geom_point(aes(color = Grupo), size = 2.5) else p + geom_point(size = 2.5, color = "steelblue")
  p <- p +
    geom_text_repel(size = 2.3, max.overlaps = 20, segment.size = 0.2) +
    labs(title = if (is.null(titulo)) paste0(var_y, " vs. ", var_x, " -- ", nome_conjunto) else paste0(titulo, " -- ", nome_conjunto),
         x = var_x, y = var_y, color = "Cluster (HCA)",
         caption = fonte) +
    theme_bw(base_size = 10) +
    theme(plot.caption = element_text(size = 7, face = "italic", color = "grey45", hjust = 1))

  print(p)
  sufixo <- gsub("[^A-Za-z0-9]+", "", paste0(var_x, "_", var_y))
  ggsave(file.path(pastas$crossplots, paste0(numero_arquivo, "_Crossplot_", sufixo, ".png")),
         plot = p, width = 8, height = 6, dpi = 300)
}

# Diagrama ternário C27-C28-C29 (esteranos regulares) -- derivado das razões C27/C29 e C28/C29 já
# existentes (não precisa de coluna nova). Clássico diagrama de ambiente deposicional/fonte
# (Huang & Meinschein) usado em correlação de óleos.
gerar_ternario_esteranos <- function(vars_subset, pastas, nome_conjunto, cor_grupo = NULL,
                                      fonte = "Baseado em Huang & Meinschein (1979); usado como no trabalho da Flávia Alvares (RASBQ 48)") {
  if (!all(c("C27/C29", "C28/C29") %in% colnames(vars_subset))) {
    cat("Diagrama ternário C27-C28-C29 pulado para", nome_conjunto, "-- faltam C27/C29 ou C28/C29.\n")
    return(invisible(NULL))
  }
  if (!requireNamespace("ggtern", quietly = TRUE)) {
    cat("Diagrama ternário pulado para", nome_conjunto, "-- pacote 'ggtern' não está instalado.",
        "Rode install.packages('ggtern') uma vez e tente de novo (não precisa de library(), o",
        "script chama ggtern::ggtern() diretamente).\n")
    return(invisible(NULL))
  }

  C27_rel <- vars_subset[["C27/C29"]]
  C28_rel <- vars_subset[["C28/C29"]]
  total   <- C27_rel + C28_rel + 1
  df_tern <- data.frame(Amostra = rownames(vars_subset),
                         C27 = 100 * C27_rel / total,
                         C28 = 100 * C28_rel / total,
                         C29 = 100 * 1 / total)
  if (!is.null(cor_grupo)) df_tern$Grupo <- as.factor(cor_grupo)

  # Usando ggtern::ggtern() e ggtern::theme_bw() com o namespace explícito (em vez de library(ggtern))
  # -- assim as funções especiais do ggtern não sequestram ggplot()/theme_bw()/ggsave() do resto do
  # script, que continuam sendo as versões normais do ggplot2.
  p <- ggtern::ggtern(df_tern, aes(x = C27, y = C28, z = C29))
  p <- if (!is.null(cor_grupo)) p + geom_point(aes(color = Grupo), size = 2.5) else p + geom_point(size = 2.5, color = "steelblue")
  p <- p +
    labs(title = paste0("Diagrama ternário C27-C28-C29 (esteranos regulares) -- ", nome_conjunto),
         x = "C27", y = "C28", z = "C29", caption = fonte) +
    ggtern::theme_bw() +
    theme(plot.caption = element_text(size = 7, face = "italic", color = "grey45", hjust = 1))

  print(p)
  ggtern::ggsave(file.path(pastas$crossplots, "06_Ternario_C27_C28_C29.png"), plot = p, width = 8, height = 7, dpi = 300)
}

# 5.6 Análise completa de um conjunto (Geral, ou Grupo + Referências) -----------------------------------------------------------
# Roda: DPR, gráficos estrela, correlação entre amostras (bar+heatmap vs referências), shade
# plot+dendrograma, checagem de intemperismo, HCA, PCA completo e PCA "recalcitrante".
# Salva tudo dentro de Resultados/<nome_conjunto>/...
analisar_conjunto <- function(vars_subset, nome_conjunto, K = 3, limiar_r = 0.90,
                               refs_prefixos = c("BC-C5-P1", "BC-C5-P2", "BC-C5-P3", "BC-C6-P1", "BC-CMP-MG"),
                               max_estrela_191 = NULL, max_estrela_217_259 = NULL,
                               limiar_intemperismo = 0.5, alfa_intemperismo = 0.05, limiar_dpr = 28) {

  cat("\n=====================================================================================\n")
  cat("Analisando conjunto:", nome_conjunto, "| n amostras:", nrow(vars_subset), "\n")
  cat("=====================================================================================\n")

  pastas <- criar_pastas_conjunto(nome_conjunto)

  # ---- DPR / DP ---------------------------------------------------------------------------------------------------------
  resumo <- resumo_dpr(vars_subset)
  resumo$Confiavel_DPR5 <- resumo$DPR_pct < 5
  print(resumo)
  write_xlsx(resumo, path = file.path(pastas$tabelas, "Resumo_DP_DPR.xlsx"))

  # ---- Gráficos estrela ---------------------------------------------------------------------------------------------------
  # Seleciona as colunas dinamicamente por nome para evitar erro caso alguma variável tenha sido removida
  nomes_191     <- intersect(colnames(vars_subset), colnames(vars.completo)[cols_191])
  nomes_217_259 <- intersect(colnames(vars_subset), colnames(vars.completo)[cols_217_259])

  # Cor de cada linha do radar = cor FIXA do grupo da amostra (CORES_GRUPO: A=verde, B=azul,
  # C=vermelho, O=preto -- referências da Bacia de Campos sempre em preto). Se alguma amostra não
  # tiver Grupo preenchido (ou tiver um valor fora de A/B/C/O), cai de volta pro arco-íris padrão
  # em vez de quebrar.
  idx_grupo_estrela <- match(rownames(vars_subset), dados[[1]])
  grupo_estrela      <- dados[[GRUPO_COL]][idx_grupo_estrela]
  cores_estrela <- if (all(!is.na(grupo_estrela)) && all(grupo_estrela %in% names(CORES_GRUPO))) {
    unname(CORES_GRUPO[grupo_estrela])
  } else {
    NULL
  }

  grafico_estrela(vars_subset[, nomes_191, drop = FALSE],
                  titulo = paste0("m/z 191 -- ", nome_conjunto),
                  arquivo_png = file.path(pastas$estrela, "Estrela_191.png"),
                  cores = cores_estrela,
                  maximo_manual = max_estrela_191, minimo_manual = if (is.null(max_estrela_191)) NULL else 0)

  grafico_estrela(vars_subset[, nomes_217_259, drop = FALSE],
                  titulo = paste0("m/z 217 + 259 -- ", nome_conjunto),
                  arquivo_png = file.path(pastas$estrela, "Estrela_217_259.png"),
                  cores = cores_estrela,
                  maximo_manual = max_estrela_217_259, minimo_manual = if (is.null(max_estrela_217_259)) NULL else 0)

  # ---- Padronização + correlação entre amostras --------------------------------------------------------------------------
  # scale() centraliza (média 0) e padroniza (desvio-padrão 1) cada razão -- igual ao scale() usado
  # nas Aulas 1-3 antes do cluster. É essencial aqui porque as 33+ razões têm escalas bem diferentes
  # (ex.: Pr/Ph ~0-3 vs. TPP/(TPP+Dia) ~0-1); sem padronizar, a razão de maior escala dominaria
  # sozinha a distância euclidiana do HCA e a correlação abaixo.
  # cor(t(...)) inverte a lógica da matriz de correlação de variáveis (seção 4): aqui cada AMOSTRA
  # vira uma variável, e a correlação mede o quanto duas amostras têm o "perfil" de razões parecido
  # entre si -- é a base de tudo que compara amostra com amostra daqui pra frente (correlação vs.
  # referências, cross-plots coloridos por cluster etc.).
  subset.p <- scale(vars_subset)
  cor_amostras <- cor(t(subset.p), method = "pearson")

  p_cor_amostras <- ggcorrplot(cor_amostras,
                                hc.order = TRUE, type = "lower", lab = FALSE, method = "circle",
                                colors = c("tomato2", "white", "springgreen3"), legend.title = "r") +
    theme(axis.text.x = element_text(angle = 90, size = 6), axis.text.y = element_text(size = 6))
  print(p_cor_amostras)
  ggsave(file.path(pastas$multi, "01_Correlacao_Entre_Amostras.png"), plot = p_cor_amostras,
         width = 10, height = 9, dpi = 300)

  melhor_par <- data.frame(Amostra = rownames(cor_amostras), Mais_Correlacionada_Com = NA_character_, r = NA_real_)
  for (i in seq_len(nrow(cor_amostras))) {
    linha <- cor_amostras[i, -i]
    melhor_par$Mais_Correlacionada_Com[i] <- names(which.max(linha))
    melhor_par$r[i] <- round(max(linha), 4)
  }
  melhor_par <- melhor_par[order(-melhor_par$r), ]
  print(melhor_par)

  # ---- Correlação especificamente contra as referências (Grupo "O") --------------------------------------------------------
  # Gráficos de barras/heatmap ficam sob RODAR_CROSSPLOTS_E_EXTRAS (fora do escopo desta rodada);
  # a tabela melhor_ref, se não rodar, fica vazia mas não quebra a exportação abaixo.
  melhor_ref <- if (RODAR_CROSSPLOTS_E_EXTRAS) {
    gerar_correlacao_vs_referencias(cor_amostras, pastas, refs_prefixos, limiar_r, nome_conjunto)
  } else {
    data.frame()
  }

  matriz_cor_export <- cbind(Amostra = rownames(cor_amostras), as.data.frame(cor_amostras))
  write_xlsx(
    list(Matriz_Correlacao = matriz_cor_export, Melhor_Par = melhor_par, Melhor_Referencia = melhor_ref),
    path = file.path(pastas$tabelas, "Correlacao_Entre_Amostras.xlsx")
  )

  # ---- HCA e PCA (só se houver amostras suficientes) -----------------------------------------------------------------------
  if (nrow(vars_subset) < 4) {
    cat("Conjunto com menos de 4 amostras -- pulando HCA/PCA para", nome_conjunto, "(resultado seria degenerado).\n")
    return(invisible(NULL))
  }

  # Removendo variáveis com variância zero NESTE subconjunto (ex.: um grupo pequeno e homogêneo
  # pode ter uma razão praticamente constante) -- variância zero quebra scale()/dist() e pode
  # deixar o clustering num estado degenerado.
  variancia_zero <- apply(vars_subset, 2, function(x) isTRUE(all.equal(sd(x, na.rm = TRUE), 0)))
  if (any(variancia_zero)) {
    cat("Variável(is) com variância ~zero neste conjunto, excluída(s) do HCA/PCA:",
        paste(names(vars_subset)[variancia_zero], collapse = ", "), "\n")
  }
  vars_hca <- vars_subset[, !variancia_zero, drop = FALSE]
  subset.p <- scale(vars_hca)

  K_efetivo <- min(K, max(2, floor(nrow(vars_subset) / 3)))

  # Todo o bloco de HCA/PCA fica dentro de um tryCatch: se algo inesperado além do K falhar,
  # o script AVISA e segue para o próximo grupo, em vez de travar a execução inteira.
  resultado <- tryCatch({

    # Ajusta o k.max dinamicamente para não quebrar em grupos pequenos (como n = 10)
    k_max_teste <- max(2, min(10, nrow(vars_hca) - 1))

    nc.wss <- fviz_nbclust(subset.p, hcut, method = "wss", k.max = k_max_teste)
    print(nc.wss)
    ggsave(file.path(pastas$multi, "04_WSS_NumeroClusters.png"), plot = nc.wss, width = 7, height = 5, dpi = 300)

    nc.sil <- fviz_nbclust(subset.p, hcut, method = "silhouette", k.max = k_max_teste)
    print(nc.sil)
    ggsave(file.path(pastas$multi, "05_Silhouette_NumeroClusters.png"), plot = nc.sil, width = 7, height = 5, dpi = 300)

    # ---- Tenta o HCA com K_efetivo; se o clustering sair degenerado (ex.: cluster isolado demais
    # para calcular silhueta), tenta sozinho valores menores de K até achar um que funcione. -------
    K_candidatos <- unique(pmax(2, K_efetivo:2))  # ex.: K_efetivo=3 -> tenta 3, depois 2
    res.hc  <- NULL
    K_usado <- NA

    for (k_tentativa in K_candidatos) {
      tentativa <- tryCatch(
        eclust(subset.p, "hclust", hc_metric = "euclidean", hc_method = "ward.D2", k = k_tentativa, graph = FALSE),
        error = function(e) NULL
      )
      if (!is.null(tentativa)) {
        res.hc  <- tentativa
        K_usado <- k_tentativa
        break
      }
    }

    if (is.null(res.hc)) {
      cat("HCA falhou para todos os K testados (", paste(K_candidatos, collapse = ", "),
          ") neste conjunto -- pulando HCA/PCA para", nome_conjunto,
          "(subconjunto provavelmente pequeno/homogêneo demais para clustering estável).\n")
      return(invisible(NULL))
    }
    if (K_usado != K_efetivo) {
      cat("K =", K_efetivo, "gerou clustering degenerado (cluster isolado demais) -- usando K =",
          K_usado, "automaticamente para", nome_conjunto, "em vez disso.\n")
    }

    print(res.hc$cluster)

    dend <- fviz_dend(res.hc, cex = 0.5, lwd = 0.6, k_colors = "jco", rect = TRUE,
                      color_labels_by_k = TRUE, main = "", ylab = "Distância Euclidiana", xlab = "") +
      labs(caption = "HCA: Ward.D2 + distância euclidiana") +
      theme(plot.caption = element_text(size = 7, face = "italic", color = "grey45", hjust = 1))
    print(dend)
    ggsave(file.path(pastas$multi, "06_Dendrograma.png"), plot = dend, width = 9, height = 6, dpi = 300)

    # ---- Teste SIMPROF -- valida estatisticamente se os clusters do dendrograma são reais ----------------------------------
    # Conecta com linha vermelha os nós/amostras que NÃO diferem significativamente entre si -- mesmo
    # método usado no artigo do derrame na Bahia (Martins et al. 2024, Environ. Sci. Technol.). Sem
    # isso, o dendrograma é só uma divisão visual; com SIMPROF, dá pra afirmar quais agrupamentos têm
    # respaldo estatístico e quais podem ser ruído amostral.
    fonte_simprof <- "Método SIMPROF (Clarke et al. 2008); aplicado como em Martins et al. 2024 (Environ. Sci. Technol.), Fig. 3c"
    resultado_simprof <- tryCatch({
      if (!requireNamespace("clustsig", quietly = TRUE)) {
        cat("Pulando SIMPROF para", nome_conjunto, "-- pacote 'clustsig' não está instalado.",
            "Rode install.packages('clustsig') uma vez e tente de novo.\n")
        NULL
      } else if (nrow(subset.p) < 6) {
        cat("Conjunto com menos de 6 amostras -- pulando SIMPROF para", nome_conjunto,
            "(teste instável com poucas amostras).\n")
        NULL
      } else {
        clustsig::simprof(subset.p, method.cluster = "ward.D2", method.distance = "euclidean",
                           alpha = 0.05, sample.orientation = "row", silent = TRUE)
      }
    }, error = function(e) {
      cat("Aviso -- SIMPROF não pôde ser calculado para", nome_conjunto, ":", conditionMessage(e), "\n")
      NULL
    })

    if (!is.null(resultado_simprof)) {
      clustsig::simprof.plot(resultado_simprof)
      mtext(fonte_simprof, side = 1, line = 4, cex = 0.6, col = "grey45", font = 3)
      png(file.path(pastas$multi, "21_Dendrograma_SIMPROF.png"), width = 10, height = 7, units = "in", res = 300)
      clustsig::simprof.plot(resultado_simprof)
      mtext(fonte_simprof, side = 1, line = 4, cex = 0.6, col = "grey45", font = 3)
      dev.off()
      cat("SIMPROF -- linhas VERMELHAS no dendrograma (21_Dendrograma_SIMPROF.png) = amostras que NÃO",
          "diferem estatisticamente entre si (p >= 0.05); linhas PRETAS = grupos significativamente distintos.\n")
    }

    # ---- Shade plot + dendrograma alinhado (mesma lógica do heatmap com dendrograma dos artigos --
    # linhas = razões diagnósticas, colunas = amostras ordenadas pelo próprio dendrograma do HCA,
    # com anotação de Cluster (e Grupo, se disponível) no topo de cada coluna. -------------------------
    resultado_shade <- tryCatch({
      idx_grupo    <- match(rownames(vars_hca), dados[[1]])
      grupo_subset <- if (GRUPO_COL %in% names(dados)) dados[[GRUPO_COL]][idx_grupo] else NULL

      anotacao_col <- data.frame(Cluster_HCA = factor(res.hc$cluster))
      cores_anotacao <- list()
      if (!is.null(grupo_subset) && length(unique(na.omit(grupo_subset))) > 1) {
        anotacao_col$Grupo <- factor(grupo_subset)
        # Mesmas cores fixas usadas no PCA colorido por Grupo (09c) -- consistência visual entre
        # os dois gráficos, em vez do pheatmap escolher cores automáticas próprias.
        cores_anotacao$Grupo <- CORES_GRUPO[levels(anotacao_col$Grupo)]
      }
      rownames(anotacao_col) <- rownames(vars_hca)

      mat_shade <- t(subset.p)  # linhas = razões (padronizadas), colunas = amostras
      paleta_shade <- colorRampPalette(c("white", "yellow", "orange", "red", "black"))(100)

      args_pheatmap <- list(
        mat_shade,
        cluster_rows = FALSE,
        cluster_cols = TRUE,
        clustering_method = "ward.D2",
        clustering_distance_cols = "euclidean",
        annotation_col = anotacao_col,
        annotation_colors = cores_anotacao,
        color = paleta_shade,
        fontsize_row = 6, fontsize_col = 6,
        main = paste0("Shade plot + dendrograma -- ", nome_conjunto,
                      "\nBaseado em Martins et al. 2024 (Environ. Sci. Technol.), Fig. 3c"),
        silent = TRUE
      )
      do.call(pheatmap, args_pheatmap)  # mostra na tela
      do.call(pheatmap, c(args_pheatmap,
                          list(filename = file.path(pastas$multi, "11_ShadePlot_Dendrograma.png"),
                               width = 12, height = 9)))
      TRUE
    }, error = function(e) {
      cat("Aviso -- shade plot não pôde ser gerado para", nome_conjunto, ":", conditionMessage(e), "\n")
      FALSE
    })

    # ---- Gráfico/métrica de silhueta -- isolado no seu próprio tryCatch --------------------------------------------------
    # O clustering em si (res.hc$cluster) pode ser perfeitamente válido mesmo quando o CÁLCULO da
    # silhueta degenera (isso é o que estava causando o erro "incorrect number of dimensions" mesmo
    # depois do K ser ajustado -- o eclust() não falhava, só o fviz_silhouette() mais adiante).
    # Por isso a silhueta fica isolada aqui: se falhar, pulamos só esse gráfico/coluna, sem perder
    # o dendrograma, o PCA e a tabela final que já foram gerados com sucesso.
    sil_widths <- rep(NA_real_, nrow(vars_hca))
    resultado_sil <- tryCatch({
      IS.m <- round(res.hc$silinfo$avg.width, 2)
      si.hc <- fviz_silhouette(res.hc, main = "",
                                subtitle = paste("Média do Índice de Silhouette", IS.m, sep = ": "),
                                ylab = "Índice de Silhouette", palette = "jco", legend.title = "Grupos") +
        theme(panel.background = element_rect(fill = "white"))
      print(si.hc)
      ggsave(file.path(pastas$multi, "07_Silhouette_Clusters.png"), plot = si.hc, width = 8, height = 5, dpi = 300)
      res.hc$silinfo$widths$sil_width
    }, error = function(e) {
      cat("Aviso -- gráfico de silhueta não pôde ser calculado para", nome_conjunto,
          "(clustering válido, mas a métrica de silhueta ficou degenerada neste subconjunto pequeno).",
          "Pulando só esse gráfico/coluna; o restante do HCA/PCA continua normalmente.\n")
      NULL
    })
    if (!is.null(resultado_sil)) sil_widths <- resultado_sil

    # ---- PCA -- mesma lógica da Aula 3, usando prcomp() (decomposição SVD, mais estável --------
    # numericamente que princomp()) com scale=TRUE (equivalente a rodar sobre os dados já
    # padronizados). Resume as 30+ razões em poucos eixos (componentes principais) que capturam a
    # maior parte da variação entre as amostras -- summary() mostra quanto cada eixo explica, e
    # $rotation mostra o "peso" de cada razão em cada eixo (quais razões mais empurram a separação).
    res.pca <- prcomp(vars_hca, scale = TRUE)
    print(summary(res.pca))
    print(res.pca$rotation)

    p_scree <- fviz_eig(res.pca, addlabels = TRUE)
    print(p_scree)
    ggsave(file.path(pastas$multi, "08_Scree_Plot.png"), plot = p_scree, width = 7, height = 5, dpi = 300)

    # ---- PCA das RAZÕES (variáveis), não das amostras -- mostra o quanto cada uma das 33 razões
    # "pesa" nos eixos PC1/PC2 (setas mais longas = mais influência; cor = contribuição). Isso
    # complementa o PCA de indivíduos abaixo: aqui vemos QUAIS razões estão puxando a separação
    # que aparece nos gráficos de amostras.
    p_pca_var <- fviz_pca_var(res.pca, col.var = "contrib",
                               gradient.cols = c("steelblue", "gold3", "red3"),
                               repel = TRUE, labelsize = 3, legend.title = "Contribuição")
    print(p_pca_var)
    ggsave(file.path(pastas$multi, "08b_PCA_Variaveis.png"), plot = p_pca_var, width = 8, height = 7, dpi = 300)

    # Elipses de 95% exigem pelo menos 3 pontos por cluster -- desliga automaticamente se algum
    # cluster tiver menos que isso, para não poluir o gráfico com avisos de "too few points".
    usar_elipses <- min(table(res.hc$cluster)) >= 3

    p_pca_hca <- fviz_pca_ind(res.pca, habillage = as.factor(res.hc$cluster),
                               addEllipses = usar_elipses, ellipse.level = 0.95, repel = TRUE,
                               pointsize = 2, labelsize = 3, palette = "jco", legend.title = "Cluster (HCA)")
    print(p_pca_hca)
    ggsave(file.path(pastas$multi, "09_PCA_Individuos_ClusterHCA.png"), plot = p_pca_hca, width = 8, height = 7, dpi = 300)

    p_biplot <- fviz_pca_biplot(res.pca, geom.ind = "point", pointsize = 2, labelsize = 3, repel = TRUE,
                                 addEllipses = usar_elipses, ellipse.level = 0.95, col.var = "darkblue",
                                 col.ind = as.factor(res.hc$cluster), palette = "jco",
                                 legend.title = "Cluster", axes = c(1, 2))
    print(p_biplot)
    ggsave(file.path(pastas$multi, "10_PCA_Biplot.png"), plot = p_biplot, width = 9, height = 8, dpi = 300)

    # ---- PC1 x PC3 -- mesma leitura de p_pca_hca/p_biplot acima, mas trocando o eixo Y do PC2
    # para o PC3. Às vezes duas amostras/grupos que ficam sobrepostos em PC1xPC2 se separam no
    # PC3 -- vale olhar os dois antes de decidir se o agrupamento observado é robusto.
    if (ncol(res.pca$x) >= 3) {
      p_pca_hca_13 <- fviz_pca_ind(res.pca, habillage = as.factor(res.hc$cluster), axes = c(1, 3),
                                    addEllipses = usar_elipses, ellipse.level = 0.95, repel = TRUE,
                                    pointsize = 2, labelsize = 3, palette = "jco", legend.title = "Cluster (HCA)")
      print(p_pca_hca_13)
      ggsave(file.path(pastas$multi, "09b_PCA_Individuos_PC1PC3.png"), plot = p_pca_hca_13, width = 8, height = 7, dpi = 300)

      p_biplot_13 <- fviz_pca_biplot(res.pca, geom.ind = "point", pointsize = 2, labelsize = 3, repel = TRUE,
                                      addEllipses = usar_elipses, ellipse.level = 0.95, col.var = "darkblue",
                                      col.ind = as.factor(res.hc$cluster), palette = "jco",
                                      legend.title = "Cluster", axes = c(1, 3))
      print(p_biplot_13)
      ggsave(file.path(pastas$multi, "10b_PCA_Biplot_PC1PC3.png"), plot = p_biplot_13, width = 9, height = 8, dpi = 300)
    }

    # ---- PCA colorido pelo Grupo (A/B/C/O), com CORES FIXAS -----------------------------------------------------------------
    # Diferente do gráfico acima (colorido pelo cluster do HCA, não-supervisionado), este usa a
    # classificação PRÉVIA de vocês por GC-FID -- só faz sentido no conjunto "Geral" (onde A, B, C
    # e O aparecem juntos; nos conjuntos por grupo já é só um grupo + O, então esse gráfico é pulado
    # automaticamente). Comparar este gráfico com o de cima é o ponto central da discussão: será
    # que o agrupamento estatístico (não-supervisionado) recupera a classificação que vocês já
    # tinham feito por GC-FID, ou será que discorda -- e por quê?
    if (GRUPO_COL %in% names(dados)) {
      idx_grupo_pca <- match(rownames(vars_hca), dados[[1]])
      grupo_pca <- dados[[GRUPO_COL]][idx_grupo_pca]

      if (length(unique(na.omit(grupo_pca))) > 1) {
        niveis_presentes <- levels(as.factor(grupo_pca))
        paleta_grupo <- unname(CORES_GRUPO[niveis_presentes])

        p_pca_grupo <- fviz_pca_ind(res.pca, habillage = as.factor(grupo_pca),
                                     addEllipses = TRUE, ellipse.level = 0.95, repel = TRUE,
                                     pointsize = 2, labelsize = 3, palette = paleta_grupo,
                                     legend.title = "Grupo (GC-FID)")
        print(p_pca_grupo)
        ggsave(file.path(pastas$multi, "09c_PCA_Individuos_GrupoGCFID.png"), plot = p_pca_grupo, width = 8, height = 7, dpi = 300)
      }
    }

    # ============================================================================================
    # MÉTODOS ALTERNATIVOS DE CLUSTER -- mesma ideia da Aula 2 (comparar hierárquico com k-means),
    # só que aqui comparamos TRÊS: HCA/Ward (já feito acima), k-means (particional, cada amostra
    # pertence ao cluster do centróide mais próximo) e PAM/k-medoids (parecido com k-means, mas usa
    # uma AMOSTRA real como centro de cada cluster em vez de uma média -- mais robusto a outliers,
    # que é uma preocupação real aqui com amostras tão heterogêneas). Os três usam o mesmo K, e o
    # resultado é plotado no MESMO plano de PCA (PC1xPC2) pra dar pra comparar visualmente se algum
    # método separa os grupos de forma mais nítida que o HCA. eclust() do factoextra já dá conta
    # dos três com a mesma interface (só troca FUNcluster) e já calcula a silhueta de cada um.
    res.kmeans <- tryCatch(
      eclust(subset.p, FUNcluster = "kmeans", k = K_usado, graph = FALSE, nstart = 25),
      error = function(e) {
        cat("Aviso -- k-means não pôde ser calculado para", nome_conjunto, ":", conditionMessage(e), "\n")
        NULL
      }
    )
    res.pam <- tryCatch(
      eclust(subset.p, FUNcluster = "pam", k = K_usado, graph = FALSE),
      error = function(e) {
        cat("Aviso -- PAM não pôde ser calculado para", nome_conjunto, ":", conditionMessage(e), "\n")
        NULL
      }
    )

    if (!is.null(res.kmeans)) {
      p_pca_kmeans <- fviz_pca_ind(res.pca, habillage = as.factor(res.kmeans$cluster),
                                    addEllipses = TRUE, ellipse.level = 0.95, repel = TRUE,
                                    pointsize = 2, labelsize = 3, palette = "jco", legend.title = "Cluster (k-means)")
      print(p_pca_kmeans)
      ggsave(file.path(pastas$multi, "09d_PCA_Individuos_Kmeans.png"), plot = p_pca_kmeans, width = 8, height = 7, dpi = 300)
    }
    if (!is.null(res.pam)) {
      p_pca_pam <- fviz_pca_ind(res.pca, habillage = as.factor(res.pam$cluster),
                                 addEllipses = TRUE, ellipse.level = 0.95, repel = TRUE,
                                 pointsize = 2, labelsize = 3, palette = "jco", legend.title = "Cluster (PAM)")
      print(p_pca_pam)
      ggsave(file.path(pastas$multi, "09e_PCA_Individuos_PAM.png"), plot = p_pca_pam, width = 8, height = 7, dpi = 300)
    }

    # Tabela resumo: silhueta média de cada método -- quanto MAIOR (mais perto de 1), mais bem
    # definidos/separados os clusters daquele método. É a resposta objetiva pra "qual método
    # agrupa melhor" (em vez de só olhar os gráficos "no olho").
    comparacao_metodos <- data.frame(
      Metodo = c("HCA (Ward.D2)", "K-means", "PAM (k-medoids)"),
      K = K_usado,
      Silhueta_Media = c(
        if (exists("IS.m")) IS.m else NA,
        if (!is.null(res.kmeans)) round(res.kmeans$silinfo$avg.width, 3) else NA,
        if (!is.null(res.pam)) round(res.pam$silinfo$avg.width, 3) else NA
      )
    )
    print(comparacao_metodos)
    write_xlsx(comparacao_metodos, path = file.path(pastas$tabelas, "Comparacao_Metodos_Cluster.xlsx"))

    # ============================================================================================
    # BLOCO SOB CONTROLE DE ESCOPO -- desligado nesta rodada (RODAR_CROSSPLOTS_E_EXTRAS = FALSE).
    # Cobre: checagem de intemperismo nos tricíclicos + PCA "recalcitrante", e todos os cross-plots
    # (incluindo o ternário). Todo esse código continua funcionando -- é só trocar o toggle lá no
    # topo do script para TRUE quando vocês quiserem religar.
    # ============================================================================================
    if (RODAR_CROSSPLOTS_E_EXTRAS) {

    # ---- Checagem de intemperismo nos tricíclicos + PCA "recalcitrante" ----------------------------------------------------
    # Correlaciona os tricíclicos candidatos com os norhopanos (NH28/H30, NH29/H30) DENTRO deste
    # conjunto (via biodegradação) E também olha o DPR% de cada um (via qualquer alteração, incluindo
    # evaporação/water-washing, que não aparece na correlação com norhopano). Sinalizado quem passar
    # em QUALQUER um dos dois critérios -- ver comentário na função para detalhes.
    # Um segundo PCA é gerado sem as variáveis sinalizadas, usando os MESMOS clusters do HCA
    # original (só a base de variáveis do PCA muda) -- assim dá pra ver se a separação dos grupos
    # se mantém, melhora ou piora sem essas variáveis.
    tabela_intemperismo <- checar_intemperismo_triciclicos(vars_hca, limiar = limiar_intemperismo,
                                                            alfa = alfa_intemperismo,
                                                            limiar_dpr = limiar_dpr, resumo_dpr_df = resumo)

    if (!is.null(tabela_intemperismo)) {
      print(tabela_intemperismo)
      write_xlsx(tabela_intemperismo,
                 path = file.path(pastas$tabelas, "Checagem_Triciclicos_vs_Biodegradacao.xlsx"))

      variaveis_sensiveis <- tabela_intemperismo$Variavel[tabela_intemperismo$Sensivel_Intemperismo]

      if (length(variaveis_sensiveis) > 0) {
        cat("Tricíclicos sinalizados como sensíveis a intemperismo (correlação c/ norhopano OU DPR% >=",
            limiar_dpr, ") neste conjunto:", paste(variaveis_sensiveis, collapse = ", "), "\n")

        vars_recalcitrante <- vars_hca[, !(colnames(vars_hca) %in% variaveis_sensiveis), drop = FALSE]

        if (ncol(vars_recalcitrante) >= 3) {
          res.pca.recalc <- prcomp(vars_recalcitrante, scale = TRUE)

          p_scree_recalc <- fviz_eig(res.pca.recalc, addlabels = TRUE)
          print(p_scree_recalc)
          ggsave(file.path(pastas$multi, "12_Scree_Plot_Recalcitrante.png"), plot = p_scree_recalc,
                 width = 7, height = 5, dpi = 300)

          p_pca_recalc <- fviz_pca_ind(res.pca.recalc, habillage = as.factor(res.hc$cluster),
                                        addEllipses = usar_elipses, ellipse.level = 0.95, repel = TRUE,
                                        pointsize = 2, labelsize = 3, palette = "jco",
                                        legend.title = "Cluster (HCA original)")
          print(p_pca_recalc)
          ggsave(file.path(pastas$multi, "13_PCA_Individuos_Recalcitrante.png"), plot = p_pca_recalc,
                 width = 8, height = 7, dpi = 300)

          p_biplot_recalc <- fviz_pca_biplot(res.pca.recalc, geom.ind = "point", pointsize = 2, labelsize = 3,
                                              repel = TRUE, addEllipses = usar_elipses, ellipse.level = 0.95,
                                              col.var = "darkblue", col.ind = as.factor(res.hc$cluster),
                                              palette = "jco", legend.title = "Cluster (HCA original)", axes = c(1, 2))
          print(p_biplot_recalc)
          ggsave(file.path(pastas$multi, "14_PCA_Biplot_Recalcitrante.png"), plot = p_biplot_recalc,
                 width = 9, height = 8, dpi = 300)

          cat("PCA 'recalcitrante' gerado sem:", paste(variaveis_sensiveis, collapse = ", "),
              "-- compare os arquivos 12-14 com os 08-10 (PCA completo) para ver se a separação muda.\n")

          # ---- Correlação vs. referências usando SÓ as variáveis recalcitrantes ---------------------------------------------
          # Este é o teste direto da hipótese: será que amostras que hoje aparecem com baixa
          # correlação com as referências passam a correlacionar melhor quando tiramos as razões
          # sensíveis a intemperismo? Compara r ANTES (todas as 33 variáveis) vs. DEPOIS (só
          # recalcitrantes), amostra por amostra.
          cor_amostras_recalc <- cor(t(scale(vars_recalcitrante)), method = "pearson")
          melhor_ref_recalc <- gerar_correlacao_vs_referencias(
            cor_amostras_recalc, pastas, refs_prefixos, limiar_r, nome_conjunto,
            sufixo_arquivo = "_Recalcitrante", sufixo_titulo = " (sem tricíclicos sensíveis a intemperismo)"
          )

          if (nrow(melhor_ref) > 0 && nrow(melhor_ref_recalc) > 0) {
            comparacao_r <- merge(
              data.frame(Amostra = melhor_ref$Amostra, r_Completo = melhor_ref$r,
                         Referencia_Completo = melhor_ref$Referencia_Mais_Proxima),
              data.frame(Amostra = melhor_ref_recalc$Amostra, r_Recalcitrante = melhor_ref_recalc$r,
                         Referencia_Recalcitrante = melhor_ref_recalc$Referencia_Mais_Proxima),
              by = "Amostra", all = TRUE
            )
            comparacao_r$Delta_r <- round(comparacao_r$r_Recalcitrante - comparacao_r$r_Completo, 4)
            comparacao_r <- comparacao_r[order(-comparacao_r$Delta_r), ]
            print(comparacao_r)
            write_xlsx(comparacao_r,
                       path = file.path(pastas$tabelas, "Comparacao_Correlacao_Completo_vs_Recalcitrante.xlsx"))

            cat("Comparação salva em Comparacao_Correlacao_Completo_vs_Recalcitrante.xlsx --",
                "Delta_r positivo = a amostra correlacionou MAIS com as referências depois de tirar",
                "os tricíclicos sensíveis (a favor da hipótese de que o intemperismo mascarava a",
                "correlação real); Delta_r negativo ou perto de zero = a remoção não ajudou nessa amostra.\n")
          }
        }
      } else {
        cat("Nenhum tricíclico passou dos critérios (correlação c/ norhopano OU DPR% >=", limiar_dpr,
            ") neste conjunto -- PCA recalcitrante não gerado (seria igual ao completo). Veja a tabela",
            "Checagem_Triciclicos_vs_Biodegradacao.xlsx pra ver os valores de r, p e DPR% de cada um mesmo assim.\n")
      }
    }

    # ---- Cross-plots dos artigos de referência -----------------------------------------------------------------------------
    # (c)/(d) da Figura 5 de Azevedo, Nascimento et al. 2025 (Energy & Fuels, óleo engarrafado/derrame
    # misterioso 2022) e o cross-plot de tricíclico C26/C25 vs. hopano C31R/C30 da tese de óleos pesados
    # da Bacia de Campos -- os três já dão pra fazer com as 33 variáveis atuais, sem coluna nova.
    gerar_crossplot(vars_hca, var_x = "H31(R)/H30", var_y = "TPP/(TPP+Dia)", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "TPP/(TPP+Dia27) vs. C31HH(R)/C30H",
                     numero_arquivo = "03",
                     fonte = "Baseado em Azevedo, Nascimento et al. 2025 (Energy & Fuels), Fig. 5c; mesmo par usado pela Flávia Alvares (RASBQ 48)")

    gerar_crossplot(vars_hca, var_x = "H31S/(S+R)", var_y = "H32S/(S+R)", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "C31HH(S)/(S+R) vs. C32HH(S)/(S+R)",
                     numero_arquivo = "04",
                     fonte = "Baseado em Azevedo, Nascimento et al. 2025 (Energy & Fuels), Fig. 5d")

    gerar_crossplot(vars_hca, var_x = "H31(R)/H30", var_y = "Tr26/Tr25", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "Tricíclico C26/C25 vs. Hopano C31R/C30",
                     numero_arquivo = "05",
                     fonte = "Baseado na tese de óleos pesados da Bacia de Campos (UFRJ)")

    # Precisa da coluna extra "TPP/H30" (ver Legenda/instruções) -- pula automaticamente se ainda não existir.
    gerar_crossplot(vars_hca, var_x = "Hop/Ster", var_y = "TPP/H30", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "Hopano/Esterano vs. TPP (fonte)",
                     numero_arquivo = "07",
                     fonte = "Baseado na tese de óleos pesados da Bacia de Campos (UFRJ)")

    gerar_ternario_esteranos(vars_hca, pastas, nome_conjunto, cor_grupo = res.hc$cluster)

    # Precisa das colunas extras "H30/Ph" e "H30/AC" (ver Extensao_Colunas_CrossPlots.xlsx) -- pula
    # automaticamente se ainda não existirem.
    gerar_crossplot(vars_hca, var_x = "H30/AC", var_y = "H30/Ph", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "H30/Ph vs. H30/AC (avaliação de biodegradação)",
                     numero_arquivo = "08",
                     fonte = "Baseado em Nascimento et al. 2025 (Marine Environmental Research), Fig. 7d")

    # ---- Cross-plots "prováveis por analogia" com o trabalho da Flávia Alvares (RASBQ 48) --------------------------------
    # NÃO confirmados diretamente (não temos o resumo/pôster dela nos arquivos) -- só o padrão
    # metodológico do grupo LENEP/UFC. Precisam de colunas que ainda não existem no template
    # ("Tr21/Tr23", "Pr/Ph", "DBT/P") -- pulam automaticamente até vocês confirmarem e preencherem.
    gerar_crossplot(vars_hca, var_x = "Hop/Ster", var_y = "Tr21/Tr23", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "Hopano/Esterano vs. Tricíclico C19/C21 (ambiente deposicional)",
                     numero_arquivo = "09",
                     fonte = "Provável por analogia com Flávia Alvares (RASBQ 48) -- NÃO confirmado, resumo não disponível")

    gerar_crossplot(vars_hca, var_x = "Pr/Ph", var_y = "DBT/P", pastas, nome_conjunto,
                     cor_grupo = res.hc$cluster,
                     titulo = "Pristano/Fitano vs. DBT/Fenantreno (ambiente deposicional)",
                     numero_arquivo = "10",
                     fonte = "Provável por analogia com Martins et al. 2024 (Environ. Sci. Technol.), Fig. 5a -- NÃO confirmado para o trabalho da Flávia")

    } # fim do bloco RODAR_CROSSPLOTS_E_EXTRAS

    # ---- Tabela final -- reúne num único lugar o cluster do HCA, a qualidade desse cluster
    # (silhueta) e a posição de cada amostra nos 5 primeiros componentes principais (scores.pca) --
    # a "planilha resumo" pra levar pra discussão com o Prof. Laercio/Eliane, sem precisar abrir
    # cada gráfico separado pra saber onde cada amostra caiu.
    scores.pca <- round(res.pca$x[, 1:min(5, ncol(res.pca$x)), drop = FALSE], 3)
    tabela.final <- data.frame(
      Amostra     = rownames(vars_hca),
      Cluster_HCA = res.hc$cluster,
      Silhouette  = round(sil_widths, 3)
    )
    tabela.final <- cbind(tabela.final, scores.pca)
    print(tabela.final)
    write_xlsx(tabela.final, path = file.path(pastas$tabelas, "Resultado_HCA_PCA.xlsx"))

    TRUE
  }, error = function(e) {
    cat("\nATENÇÃO -- HCA/PCA falhou para", nome_conjunto, "(provavelmente clustering degenerado nesse",
        "subconjunto pequeno). Erro original:", conditionMessage(e), "\n")
    cat("DPR, gráficos estrela e correlação vs. referências deste grupo já foram salvos normalmente;",
        "só o HCA/PCA foi pulado. Tente rodar analisar_conjunto() de novo para este grupo com outro K.\n")
    FALSE
  })

  invisible(NULL)
}

#=============================================================================================================================
# 6. EXECUÇÃO -- ANÁLISE GERAL + POR GRUPO (se a coluna Grupo estiver preenchida com A/B/C + O)
#=============================================================================================================================

# 6.1 Geral -- todas as amostras juntas, como antes ---------------------------------------------------------------------------
analisar_conjunto(vars.completo, "Geral", K = 3, limiar_r = 0.90,
                  max_estrela_191 = max_estrela_191, max_estrela_217_259 = max_estrela_217_259)

# 6.2 Por grupo -- cada grupo de amostra (A, B, C...) combinado com as referências ("O") -----------------------------------------
grupos_totais   <- unique(grupo.completo)
grupos_amostra  <- setdiff(grupos_totais, c("O", NA))
tem_referencias <- "O" %in% grupos_totais

if (length(grupos_amostra) > 0 && tem_referencias) {
  for (g in grupos_amostra) {

    if (g == "B") {
      # --- REGRA EXCLUSIVA PARA O GRUPO B ---
      # 1. Busca as amostras originais do Grupo B e Referências (antes do corte global de NAs)
      linhas_grupo_B_bruto <- dados[[GRUPO_COL]] %in% c("B", "O")
      vars_bruto_g <- vars[linhas_grupo_B_bruto, ]

      # 2. Exclui as duas variáveis problemáticas
      colunas_remover <- c("Homopreg/Preg", "Hop/Ster")
      vars_reduzido_g <- vars_bruto_g[ , !(names(vars_bruto_g) %in% colunas_remover)]

      # 3. Agora sim, remove amostras que tenham NA nas 31 variáveis restantes
      subset_g <- na.omit(vars_reduzido_g)

      cat("\n>>> AVISO: Analisando Grupo B com 31 variáveis (", paste(colunas_remover, collapse=" e "), "removidas).\n")

    } else {
      # --- REGRA NORMAL PARA OS OUTROS GRUPOS (A, C, etc.) ---
      linhas_grupo <- grupo.completo %in% c(g, "O")
      subset_g <- vars.completo[linhas_grupo, ]
    }

    # Executa a análise para o grupo da vez
    analisar_conjunto(subset_g, paste0("Grupo_", g), K = 3, limiar_r = 0.90,
                      max_estrela_191 = max_estrela_191, max_estrela_217_259 = max_estrela_217_259)
  }
} else {
  cat("\nColuna Grupo ainda não preenchida com A/B/C (amostras) + O (referências) -- ",
      "rodando só a análise Geral. Preencha a coluna Grupo no Excel para ativar a análise por grupo.\n")
}

#=============================================================================================================================
# 7. ANÁLISE FATORIAL (OPCIONAL — usar com cautela)
#=============================================================================================================================

# ATENÇÃO: com 33 variáveis e poucas amostras (ainda mais em subconjuntos por grupo), a relação
# variáveis/amostras é desfavorável para Análise Fatorial (recomenda-se em geral n >> p). PCA
# (dentro de analisar_conjunto) lida melhor com esse cenário. Descomente só se a Eliane concordar
# que faz sentido testar, e troque vars.completo pelo subconjunto que quiser (ex.: para Grupo A).

# library(psych)
# cortest.bartlett(vars.completo)
# KMO(vars.completo)
