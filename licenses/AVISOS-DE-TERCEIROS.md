# Licenças de terceiros

O código-fonte do GeoForense é distribuído sob a licença MIT (arquivo LICENSE). Os pacotes de instalação incluem componentes de terceiros, cada um sob a sua própria licença.

| Componente | Uso | Licença |
|---|---|---|
| Qt 6 (Core, Gui, Widgets, Sql, PrintSupport, Svg, Network) | Interface, banco e relatórios | LGPL v3 |
| Qt Charts | Gráficos | GPL v3 |
| Qt WebEngine (quando incluído) | Mapa online | LGPL v3; inclui o Chromium, sob licenças BSD e outras |
| SQLite | Banco de dados | Domínio público |
| Eigen | Análise multivariada | MPL 2.0 |
| Leaflet 1.9.4 (carregado da internet) | Mapa online | BSD 2-Clause |
| OpenStreetMap (carregado da internet) | Imagens do mapa | Dados sob ODbL, © OpenStreetMap contributors |

Como o programa usa o Qt Charts, o executável distribuído como um todo fica sujeito aos termos da GPL v3. Os textos da GPL v3 e da LGPL v3 acompanham a instalação, na pasta `licenses`.

O código-fonte do Qt está em https://download.qt.io/ . As bibliotecas do Qt são ligadas dinamicamente e podem ser substituídas por versões compatíveis. Para obter o código-fonte do GeoForense correspondente ao pacote recebido, contate o Laboratório de Geoquímica Forense do LENEP/UENF.

## Dados e rede

O banco de dados fica no computador do usuário e pode conter o nome do operador de cada injeção. O mapa online acessa os servidores unpkg.com e openstreetmap.org, que recebem o endereço IP de quem usa.
