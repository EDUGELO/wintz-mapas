#!/bin/bash
# Monta do zero os mapas do Brasil usados pelo app. uso: tudo.sh PASTA_DE_TRABALHO
# Retoma de onde parou: cada etapa pronta deixa um arquivo .feito_NOME. Precisa de ~16 GB livres e 7 GB de memória.
set -euo pipefail
M=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"; cd "$1"
N1=${N1:-24000}; N2=${N2:-30000}                 # quantos trajetos sortear para achar as estradas de passagem
JAVA=${JAVA_HOME_17_X64:+$JAVA_HOME_17_X64/bin/}java
ANDROID=${ANDROID_JAR:-$(ls -d ${ANDROID_HOME:-/usr/local/lib/android/sdk}/platforms/android-[0-9]*/android.jar 2>/dev/null | sort -V | tail -1)}
ferramenta() { "$JAVA" -Dfile.encoding=UTF-8 -Dstdout.encoding=UTF-8 -Xmx3g -cp "$M/ferramentas.jar:$ANDROID" "com.wintz.myspin.$@"; }

etapa() {
  local n=$1; shift
  [ -f ".feito_$n" ] && return 0
  echo "== $n  $(date +%H:%M:%S)  livre $(df -h --output=avail . | tail -1 | tr -d ' ')"; local s=$SECONDS
  "$@"
  touch ".feito_$n"; echo "== $n: $((SECONDS - s)) s"
}

prepara() {
  cp "$M"/base/* .; mkdir -p flat g h k lug pronto cnefe bin
  for f in "$M"/cpp/*.cpp; do g++ -O3 -march=native -std=c++20 -w -o "bin/$(basename "$f" .cpp)" "$f" -lz -lpthread; done
  cp cats.tsv lug/; python3 "$M/overture.py" versao
}
plano()  { python3 "$M/flat.py"; python3 "$M/pontos.py"; rm -rf ruas agua agua.parquet infra.parquet; }
grafo()  { ./bin/grafo; rm -rf flat; ./bin/prep; ./bin/ordena; rm -rf h; find g -name '*.bin' ! -name 'txt*' -delete; }
niveis() { ./bin/niveis2 "$N1" "$N2" k/niv1.bin; ./bin/fecha k/niv1.bin k/niv.bin; }
rotas()  { ./bin/escreve k/ pronto/rotas_br.wrt g/ Brasil "$(cut -c1-10 versao.txt | tr -d -)"; }
lugares() { python3 "$M/lugares.py"; rm -f lugares.parquet; }

# endereços do Censo 2022 (IBGE), um arquivo por estado
cnefe() {
  local B=https://ftp.ibge.gov.br/Cadastro_Nacional_de_Enderecos_para_Fins_Estatisticos/Censo_Demografico_2022/Arquivos_CNEFE/CSV/UF
  baixa() {
    for t in 1 2 3 4 5 6 7 8; do
      unzip -tqq "cnefe/$1" 2>/dev/null && return 0
      curl -sS -m 1800 -C - -o "cnefe/$1" "$2/$1" || sleep $((t * 5))
    done
    echo "FALHOU $1"; return 1
  }
  export -f baixa
  echo 51_MT 11_RO 12_AC 14_RR 16_AP 17_TO 53_DF 28_SE 50_MS 27_AL 13_AM 22_PI 24_RN 25_PB 32_ES 21_MA 15_PA 42_SC 52_GO 23_CE 26_PE 41_PR 43_RS 33_RJ 29_BA 31_MG 35_SP |
    tr ' ' '\n' | xargs -P 3 -I{} bash -c "baixa {}.zip $B"
}
buscas() {
  printf '%s\n' 'sudeste Sudeste MG ES RJ SP' 'nordeste Nordeste MA PI CE RN PB PE AL SE BA' 'sul Sul PR SC RS' 'centro_oeste Centro-Oeste MT MS GO DF' 'norte Norte RO AC AM RR PA AP TO' |
    xargs -P "${PARALELO:-2}" -L1 bash -c './bin/busca "pronto/busca_$0.wbs" "$@" > "busca_$0.log" 2>&1; r=$?; tail -1 "busca_$0.log"; exit $r'
}
# faixas, radares e lombadas: só existem no mapa completo do OpenStreetMap
extras() {
  [ -f extras/via_x0.bin ] && return 0
  curl -sSL --retry 5 -o br.osm.pbf https://download.geofabrik.de/south-america/brazil-latest.osm.pbf
  osmium tags-filter br.osm.pbf w/turn:lanes w/turn:lanes:forward w/turn:lanes:backward w/lanes w/junction=roundabout,circular,mini_roundabout w/toll=yes n/highway=speed_camera,traffic_signals n/traffic_calming n/barrier=toll_booth r/type=enforcement -o extras.osm.pbf --overwrite
  python3 "$M/extras.py" extras.osm.pbf extras
  osmium fileinfo -g header.option.osmosis_replication_timestamp br.osm.pbf > extras/data.txt || true
  rm -f br.osm.pbf extras.osm.pbf
}
faixas() {
  ferramenta GeraFaixas pronto/rotas_br.wrt extras pronto/faixas_br.bin pronto/pistas_br.bin
  ferramenta GeraAlertas pronto/rotas_br.wrt extras - radares.bin pronto/alertas_br.bin
}
confere() { ferramenta ConfereMapa pronto; ls -la pronto; }

etapa prepara prepara
etapa ruas    python3 "$M/ruas.py"
etapa pontos  python3 "$M/overture.py" pontos
etapa plano   plano
etapa grafo   grafo
etapa niveis  niveis
etapa rotas   rotas
etapa baixa_lugares python3 "$M/overture.py" lugares
etapa lugares lugares
etapa cnefe   cnefe
etapa buscas  buscas
etapa extras  extras
etapa faixas  faixas
etapa confere confere
echo "PRONTO em $((SECONDS / 60)) min, dados de $(cat versao.txt)"
