# Mapas offline do Wintz Car

Arquivos de ruas e lugares do Brasil usados pelo aplicativo Wintz Car para calcular rotas e
procurar endereços **sem internet**. Aqui só existem dados públicos de mapa e o programa que os monta.

- `montar/`: programas que baixam os dados abertos e geram os arquivos.
- `.github/workflows/`: tarefas automáticas (faixas, radares e lombadas; a atualização mensal está sendo montada).
- Ramo `dados`: os arquivos prontos que o aplicativo baixa.

## Origem e licença dos dados

| Dado | Origem | Licença |
|---|---|---|
| Ruas, conversões, faixas, saídas, semáforos | © colaboradores do [OpenStreetMap](https://www.openstreetmap.org/copyright), via Overture Maps e Geofabrik | [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) |
| Lugares | [Overture Maps Foundation](https://overturemaps.org) | [CDLA Permissive 2.0](https://cdla.dev/permissive-2-0/) e as dos provedores |
| Endereços e estabelecimentos | IBGE, Censo Demográfico 2022 (CNEFE) | dados abertos |

O banco de ruas gerado aqui é derivado do OpenStreetMap e segue a mesma licença ODbL 1.0.

## Onde ficam os arquivos

- Ramo `dados`: os mapas prontos, cortados em partes, e o `indice.json` com tamanho e resumo (SHA-256) de cada uma. É o que o app baixa.
- Ramo `pecas`: faixas, radares e lombadas tirados do OpenStreetMap, usados na montagem.
- Ramo `main`: este programa.
