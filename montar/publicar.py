#!/usr/bin/env python3
"""Corta os mapas prontos em partes e publica no ramo "dados", com a lista (indice.json) que o app lê.

uso: publicar.py PASTA_PRONTO PASTA_GIT ENDERECO_GIT DATA [repositorio] [arquivo ...]
     com nomes de arquivo no fim, envia só eles e deixa a lista para depois; sem nomes, completa e troca a lista

O ramo é refeito do zero a cada publicação, para o repositório não crescer todo mês.
A lista aponta para o commit exato dos arquivos: quem está baixando não mistura mapas de meses diferentes.
"""
import hashlib, json, os, re, shutil, subprocess, sys

RAMO = os.environ.get("RAMO", "dados")     # "dados" é o que o app lê; outro nome serve para testar
PARTE = 47_000_000                      # o GitHub avisa acima de 50 MB e recusa acima de 100 MB
ORDEM = ["rotas_br.wrt", "faixas_br.bin", "pistas_br.bin", "alertas_br.bin", "busca_norte.wbs", "busca_nordeste.wbs", "busca_centro_oeste.wbs", "busca_sudeste.wbs", "busca_sul.wbs"]
LEIAME = """# Mapas do Brasil sem internet

Arquivos usados pelo app Wintz Car, refeitos todo mês a partir de dados abertos. O programa que monta está no ramo `main`.

- Ruas, rotas, saídas, placas, faixas, radares e lombadas: © colaboradores do OpenStreetMap (licença ODbL) e Overture Maps Foundation
- Endereços e estabelecimentos: IBGE, Censo Demográfico 2022 (CNEFE)
- Lugares: Overture Maps Foundation

Estes arquivos são bases derivadas e seguem a licença ODbL 1.0.
"""


def git(d, *a, saida=False):
    r = subprocess.run(["git", "-C", d, *a], check=True, stdout=subprocess.PIPE if saida else None)
    return r.stdout.decode().strip() if saida else None


def sha(b):
    return hashlib.sha256(b).hexdigest()


def main():
    pronto, d, url, data = sys.argv[1:5]
    repo = sys.argv[5] if len(sys.argv) > 5 else "EDUGELO/wintz-mapas"
    so = sys.argv[6:]
    assert re.fullmatch(r"\d{4}-\d\d-\d\d", data)
    continua = os.path.exists(os.path.join(d, "envio.json"))
    feito = json.load(open(os.path.join(d, "envio.json"))) if continua else {}
    if not continua:
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        git(d, "init", "-q", "-b", RAMO)
        git(d, "config", "user.name", "wintz-mapas")
        git(d, "config", "user.email", "actions@users.noreply.github.com")
        git(d, "config", "core.compression", "0")          # os arquivos já são comprimidos
        git(d, "config", "http.postBuffer", "157286400")
        open(os.path.join(d, "LEIAME.md"), "w").write(LEIAME)
        open(os.path.join(d, ".git", "info", "exclude"), "a").write("envio.json\n")
    arquivos, junto, primeiro = [], 0, not continua

    def envia(msg):
        nonlocal junto, primeiro
        git(d, "add", "-A")
        if not git(d, "status", "--porcelain", saida=True):
            return
        git(d, "commit", "-qm", msg)
        for i in range(4):
            try:
                git(d, "push", "-q", *(["-f"] if primeiro else []), url, "HEAD:refs/heads/%s-novo" % RAMO)
                break
            except subprocess.CalledProcessError:
                if i == 3:
                    raise
        primeiro, junto = False, 0

    for nome in ORDEM:
        f = os.path.join(pronto, nome)
        if so and nome not in so:
            continue
        if not os.path.exists(f):
            print("sem", nome)
            continue
        if nome in feito and feito[nome]["bytes"] == os.path.getsize(f):
            assert hashlib.sha256(open(f, "rb").read()).hexdigest() == feito[nome]["sha256"], nome + " mudou depois de enviado"
            arquivos.append(feito[nome])
            continue
        todo, partes, n = hashlib.sha256(), [], 0
        with open(f, "rb") as e:
            while True:
                b = e.read(PARTE)
                if not b:
                    break
                n += 1
                p = "%s.%02d" % (nome, n)
                open(os.path.join(d, p), "wb").write(b)
                todo.update(b)
                partes.append({"nome": p, "bytes": len(b), "sha256": sha(b)})
                junto += len(b)
                if junto >= 80_000_000:
                    envia("Mapas de %s: %s" % (data, p))
        tam = os.path.getsize(f)
        assert sum(x["bytes"] for x in partes) == tam
        arquivos.append({"nome": nome, "bytes": tam, "sha256": todo.hexdigest(), "partes": partes})
        print("%-26s %5.1f MB em %d parte(s)" % (nome, tam / 1e6, len(partes)), flush=True)
        envia("Mapas de %s: %s" % (data, nome))
        feito[nome] = arquivos[-1]
        json.dump(feito, open(os.path.join(d, "envio.json"), "w"))
    if so:
        return
    envia("Mapas de %s" % data)
    base = "https://raw.githubusercontent.com/%s/%s/" % (repo, git(d, "rev-parse", "HEAD", saida=True))
    json.dump({"data": data, "base": base, "arquivos": arquivos}, open(os.path.join(d, "indice.json"), "w"), ensure_ascii=False, indent=1)
    envia("Lista de %s" % data)
    # só agora o ramo que o app lê passa a apontar para o mapa novo
    git(d, "push", "-qf", url, "HEAD:refs/heads/" + RAMO)
    try:
        git(d, "push", "-q", url, ":refs/heads/%s-novo" % RAMO)
    except subprocess.CalledProcessError:
        print("o ramo " + RAMO + "-novo ficou para trás (sem permissão de apagar); não atrapalha")
    print("publicado:", base, "%.1f MB" % (sum(a["bytes"] for a in arquivos) / 1e6))


main()
