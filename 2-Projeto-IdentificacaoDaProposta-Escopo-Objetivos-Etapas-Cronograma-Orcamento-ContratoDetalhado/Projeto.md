# Projeto — BDLGQF (Oil Alchemy Analyzer)

Versão detalhada/contratual da proposta apresentada em
`1-PreProjeto-.../PreProjeto.md`: identificação, escopo, objetivos,
metodologia, etapas, cronograma e orçamento, mantidos consistentes com o
pré-projeto e atualizados conforme o andamento real do trabalho. Para um
projeto de disciplina com equipe de três pessoas, o nível de detalhe entre
pré-projeto e projeto não muda substancialmente — as seções abaixo
reproduzem o conteúdo do pré-projeto já revisado e mantido em dia à medida
que o desenvolvimento avança. Documentação de referência completa
(especificação, elaboração, AOO e decisões de projeto) em
`4-Execucao-Detalhamento-Construcao-Versao-1/doc/ManualDoDesenvolvedor/BDLGQF_Monografia.docx`,
Capítulos 1 a 5.

---

## 1. Identificação da Proposta

- **Título:** BDLGQF — Banco de Dados do Laboratório de Geoquímica Forense
  (Oil Alchemy Analyzer)
- **Tipo:** Trabalho de disciplina
- **Equipe:**
  - Igor Benjamin de Souza
  - Damaris Machado de Araujo
  - Leticia Gomes Campo Claro
- **Orientação:**
  - Dr. Laércio Lopes Martins (Orientador)
  - Profª Drª Georgiana Feitosa da Cruz (Coorientadora)
  - (Ambos chefes do Laboratório de Geoquímica Forense do LENEP.)
- **Vínculo institucional:** LENEP/CCT/UENF, disciplina Programação
  Prática, Prof. André Duarte Bueno
- **Palavras-chave:** Geoquímica Forense, Engenharia de Petróleo, Banco de
  Dados, Biomarcadores

---

## 2. Resumo

Este trabalho propõe o desenvolvimento de um projeto de engenharia em
linguagem orientada a objetos, utilizando o framework Qt/C++, cujo
principal objetivo é o gerenciamento, a comparação e a classificação de
informações de amostras de óleo por meio da construção de um banco de
dados relacional. O programa, denominado BDLGQF — Banco de Dados do
Laboratório de Geoquímica Forense, destina-se ao Laboratório de
Geoquímica do LENEP/UENF, com a finalidade de auxiliar pesquisadores e
alunos no armazenamento, consulta, comparação, análise estatística,
classificação, geração de relatórios e compartilhamento de dados sobre as
amostras de óleo estudadas no laboratório.

## 3. Escopo do Problema

Bancos de dados são gerenciadores de grandes grupos de informações. Esse
gerenciamento consiste em definir a estrutura para o armazenamento de
informações e o fornecimento de mecanismos para manipulá-las, tarefa
executada pelos Sistemas de Gerenciamento de Banco de Dados (SGBD),
softwares que possuem recursos para efetuar esse tipo de manipulação.

Amostras de óleo são caracterizadas por um conjunto de propriedades
geológicas e físico-químicas que variam significativamente entre si —
país de origem, bacia sedimentar, formação geológica, tipo (natural ou
derramado), estado de conservação (fresco ou biodegradado), ano de
descoberta, profundidade de ocorrência e grau API, entre outras. No
contexto do Laboratório de Geoquímica Forense do LENEP, essas amostras são
utilizadas por diversos pesquisadores e alunos — inclusive de outras
instituições —, o que exige não apenas o armazenamento estruturado desses
dados, mas também mecanismos simples de compartilhamento do banco de
dados entre diferentes usuários e laboratórios.

## 4. Objetivos

### 4.1 Objetivo geral

Desenvolver um banco de dados dotado de interface gráfica, destinado ao
Laboratório de Geoquímica do LENEP, para gerenciamento de informações de
amostras de óleo.

### 4.2 Objetivos específicos

- Possibilitar a inclusão de novas amostras de óleo com suas propriedades
  geológicas e físico-químicas;
- Possibilitar o acesso e a consulta (com filtros) às informações
  armazenadas no banco de dados;
- Possibilitar a comparação entre duas ou mais amostras de óleo;
- Possibilitar a análise estatística do conjunto de amostras cadastradas;
- Possibilitar a classificação das amostras segundo critérios definidos
  pelo próprio usuário;
- Possibilitar a geração de relatórios a partir dos dados armazenados;
- Possibilitar a exportação e a importação do banco de dados completo em
  arquivo portátil, viabilizando o compartilhamento dos dados entre
  diferentes laboratórios e pesquisadores;
- Possibilitar a visualização geográfica da origem das amostras
  cadastradas, com funcionamento garantido mesmo sem conexão à internet;
- Possibilitar o registro do perfil geoquímico de cada amostra —
  compostos e biomarcadores identificados nos cromatogramas de FID e de
  massas, com suas respectivas abundâncias, e o cálculo de razões
  diagnósticas entre compostos;
- Possibilitar a correlação de uma amostra recém-cadastrada com as
  demais amostras do banco de dados, a partir do desvio padrão relativo
  de biomarcadores escolhidos pelo usuário, retornando as amostras mais
  consistentes como possíveis correlatas;
- Projetar a camada de persistência de forma independente das camadas de
  negócio e apresentação.

## 5. Metodologia

O sistema é construído em arquitetura de camadas, definida no Capítulo 3
da monografia e organizada em pacotes: o pacote **Óleo** concentra a
entidade de domínio (`Oil`) e os serviços responsáveis pelo seu ciclo de
vida e pelo perfil geoquímico; o pacote **Persistência** concentra o
acesso ao banco SQLite (gerente de conexão e repositórios); o pacote
**Análise** concentra os serviços de comparação, estatística,
classificação e correlação; o pacote **Relatório** concentra a geração de
exportações; e a camada de **Interface** (Qt Widgets) depende de todos os
demais pacotes, mas se comunica com o restante do sistema exclusivamente
por meio dos serviços — nunca acessando o banco de dados diretamente.

O desenvolvimento segue um processo incremental, classe por classe: cada
classe é construída seguindo a ordem definida no roteiro de construção
(`6-Gestao/BDLGQF_Planejamento.md`) — núcleo do domínio primeiro, depois
uma fatia vertical mínima (interface → serviço → repositório → banco)
funcionando de ponta a ponta, e só então os demais serviços de análise,
relatórios e perfil geoquímico. A cada classe ou funcionalidade
implementada, o projeto é compilado e testado antes de se prosseguir para
a etapa seguinte — nenhuma tarefa é considerada concluída sem essa
confirmação, o que evita o acúmulo de código não verificado.

Como camada adicional de verificação, o repositório conta com integração
contínua (CI) via GitHub Actions, com dois executores independentes —
`ubuntu-latest` e `windows-latest` — que recompilam o projeto do zero a
cada push/pull request para a branch principal, garantindo que o sistema
continue compilando em ambas as plataformas-alvo (Linux e Windows) ao
longo de todo o desenvolvimento.

## 6. Etapas, Cronograma e Orçamento Preliminar

### 6.1 Etapas

As etapas de construção seguem o roteiro definido em
`6-Gestao/BDLGQF_Planejamento.md`, atualizado a cada sessão de trabalho
conforme o projeto avança. Situação atual:

| Fase | Descrição | Status |
|---|---|---|
| Fase 0 — Infraestrutura | Repositório no GitHub, `convencoes do projeto`, estrutura de pastas da disciplina, esqueleto do `CMakeLists.txt` e CI no GitHub Actions (Linux + Windows) | Completa |
| Fase 1 — Núcleo do domínio | Entidade `Oil`, filtro de consulta, gerente de banco e repositório/serviço de amostras — a fundação sem dependências de UI | Completa |
| Fase 2 — Primeira fatia vertical | Janela principal mínima e aba Biblioteca listando dados reais, provando que interface → serviço → repositório → banco fecha o ciclo; estilo visual aplicado | Completa |
| Fase 3 — Serviços de análise | Comparação, estatística e classificação (manual, pelo usuário) de amostras, cada um com sua aba na interface | Completa |
| Fase 4 — Relatórios | Exportação em CSV/JSON/texto/PDF (comparativo e estatístico) e aba de Relatórios | Completa |
| Fase 5 — Perfil geoquímico | Compostos/biomarcadores (FID e MS) com áreas e dados brutos do pico, razões diagnósticas calculadas a partir de fórmulas em texto livre, tela de perfil geoquímico com colagem em bloco do Excel, e correlação de amostras por desvio padrão relativo de biomarcadores | Completa |
| Fase 6 — Mapa | Visualização geográfica de origem das amostras, em modo híbrido: offline por padrão (imagem estática) e online opcional (`QtWebEngine`), conforme conectividade | Pendente |
| Fase 7 — Empacotamento | Exportação/importação do banco `.db` completo, instalador Windows, empacotamento Linux e início da migração de schema versionada | Pendente |
| Fase 8 — Documentação final | Capítulos 6 (código-fonte), 7 (testes) e 8 (manual do usuário) da monografia | Pendente |

### 6.2 Cronograma

O trabalho não segue um cronograma com datas fixas por fase: as etapas
descritas em 6.1 são executadas em sequência, cada uma iniciada somente
após a anterior estar implementada, compilada e testada — a ordem de
construção definida no roteiro é, ela própria, o cronograma do projeto.
As Fases 0 a 5 (fundação do domínio até o perfil geoquímico e correlação
de amostras) estão concluídas; restam as Fases 6 a 8 (mapa, empacotamento
e documentação final) para a conclusão do trabalho. Caso o prazo da
disciplina se torne um fator limitante, a própria ordem de corte já está
definida no roteiro: Fase 6 (mapa) é a primeira a ser sacrificada, seguida
de uma simplificação da Fase 7 (empacotamento só para Linux); as Fases 1
a 4, por serem a base do sistema, não são cortadas em nenhuma hipótese.

### 6.3 Orçamento Preliminar

O projeto não possui custos de equipamento — o desenvolvimento é
realizado nas máquinas próprias da equipe — nem custos externos
(bibliotecas, ferramentas e serviços utilizados são todos gratuitos e de
código aberto: Qt6, SQLite, CMake, GitHub e GitHub Actions). O único
recurso empregado é a mão de obra, correspondente ao tempo dedicado pela
própria equipe ao longo da disciplina. Não há, portanto, orçamento
monetário a ser detalhado nesta etapa.
