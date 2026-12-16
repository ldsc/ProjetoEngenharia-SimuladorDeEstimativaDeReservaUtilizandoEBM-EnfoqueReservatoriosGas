# Material de Referência — Migração para LyX (Fase 13)

Este material NÃO faz parte do GeoBanco Forense. É uma cópia de referência,
extraída de um projeto real da mesma disciplina (Programação Prática, Prof.
André Duarte Bueno), guardada aqui só para consulta quando a Fase 13
(migração da monografia para LyX) começar. Não editar nem publicar como se
fosse conteúdo do nosso projeto.

Fonte original: repositório `ProjetoEngenharia-BancoDeDadosFluidosPerfuracao`
(autoras: Anna e Raiza), pasta
`4-Execucao-Detalhamento-Construcao-Versao-1/doc/`.

Também existe um template genérico (vazio, sem conteúdo de exemplo) apontado
pelo próprio professor em `Instrucoes_para_o_master.txt`:
`git clone https://github.com/ldsc/ModeloDocumento-ProjetoEngenharia-ProgramacaoPratica`
— não confirmamos se ainda está no ar; se estiver, vale clonar direto em vez
de usar só esta cópia estática.

## O que tem aqui

- **ManualDoDesenvolvedor/** — equivalente aos nossos Capítulos 1-7 (tudo
  técnico: especificação, análise OO, projeto, implementação, testes,
  documentação). `DocumentoMestre-Trabalho-ProgramacaoPratica.lyx` é o
  master — abre ele no LyX, ele inclui os `CapN-*.lyx` via `\include`.
  `Makefile` + `gera` mostram o pipeline de compilação por LaTeX
  (`latex` → `bibtex` → `latex` → `dvi`/`ps`/`pdf`). `abntex2.layout` é o
  layout ABNT usado pelo LyX.

- **ManualDoUsuario/** — equivalente ao nosso Capítulo 8 (telas, screenshots,
  passo a passo). É um documento/master SEPARADO do ManualDoDesenvolvedor
  nesse modelo — não um capítulo dentro do mesmo master. Decisão em aberto
  (registrada na Fase 13 do Planejamento.md): seguir essa separação ou manter
  tudo num documento só como está hoje no nosso .docx.
  `Cap2-Interface-ComoUsar.lyx` mostra o padrão de inserir screenshot
  (`\begin_inset Graphics filename imagens/Arquivo.png ...`).

## Convenções mais importantes pra migração

- **Imagem:** `\begin_inset Graphics` com `filename` relativo e
  `width`/`height` em `theight%`/`text%`. Simples, mapeia direto dos nossos
  PNGs já existentes.

- **Código-fonte (nosso Capítulo 6) — NÃO copiar texto de código pro LyX.**
  Ver `Cap6-Implementacao.lyx`: usa `\lstinputlisting{caminho/Arquivo.cpp}`
  (pacote LaTeX `listings`) apontando pro arquivo de verdade no repositório.
  O `listings` cuida de monoespaçamento, numeração de linha e destaque de
  sintaxe automaticamente na hora de compilar — evita o problema de fonte
  que tivemos no .docx (Capítulo 6, sessão de ago/2026). Cada trecho de
  código vira só um parágrafo curto de contexto + uma chamada
  `\lstinputlisting`, nada colado.

- **Saída final é PDF**, não ODF — confirmado com o usuário. Três formas
  equivalentes: `Ctrl+R` no LyX (view PDF), `File → Export → PDF`, ou
  `make pdflatex` / `make dvi` usando o Makefile.
