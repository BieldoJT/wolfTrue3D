#!/usr/bin/env bash
# Roda ./mapcheck em cada mapa de tests/maps/ e compara com a 1ª linha "// espera: ok|aviso|erro".
# Também confere que os mapas de maps/ carregam sem erro.
set -u
cd "$(dirname "$0")/.."

CATALOG=data/textures.txt
ITEMS=data/items.txt
ENEMIES=data/enemies.txt
WEAPONS=data/weapons.txt
falhas=0
total=0

for mapa in tests/maps/*.txt; do
	total=$((total + 1))
	esperado=$(head -n 1 "$mapa" | sed -n 's#^// espera: *\([a-z]*\).*#\1#p')
	saida=$(./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" "$mapa")
	if grep -q ': erro:' <<<"$saida"; then
		obtido=erro
	elif grep -q ': aviso:' <<<"$saida"; then
		obtido=aviso
	else
		obtido=ok
	fi
	if [ "$obtido" = "$esperado" ]; then
		echo "ok    $mapa ($obtido)"
	else
		echo "FALHA $mapa: esperado '$esperado', obtido '$obtido'"
		echo "$saida" | sed 's/^/      /'
		falhas=$((falhas + 1))
	fi
done

for mapa in maps/*.txt; do
	total=$((total + 1))
	if ./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" "$mapa" >/dev/null; then
		echo "ok    $mapa (carrega)"
	else
		echo "FALHA $mapa não carrega:"
		./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" "$mapa" | sed 's/^/      /'
		falhas=$((falhas + 1))
	fi
done

# Catálogos com erro: o mapcheck deve recusar (código 1 e linha de erro).
for caso in "--enemies tests/data/inimigos_conflito.txt" "--weapons tests/data/armas_invalidas.txt" "--weapons tests/data/armas_dispersao_invalida.txt" "--weapons tests/data/armas_bloom_invalido.txt" "--weapons tests/data/armas_recuo_sem_arma.txt" "--weapons tests/data/armas_recuo_ponto_invalido.txt" "--weapons tests/data/armas_recuo_recuperacao.txt" "--enemies tests/data/inimigos_tamanho_invalido.txt" "--enemies tests/data/inimigos_nome_repetido.txt" "--enemies tests/data/inimigos_animacao_invalida.txt" "--enemies tests/data/inimigos_animacao_direcoes.txt" "--enemies tests/data/inimigos_animacao_sem_inimigo.txt" "--enemies tests/data/inimigos_animacao_repetida.txt" "--sounds tests/data/sons_linha_invalida.txt" "--sounds tests/data/sons_repetido.txt"; do
	total=$((total + 1))
	saida=$(./mapcheck --catalog "$CATALOG" --items "$ITEMS" $caso tests/maps/ok.txt)
	if [ $? -eq 1 ] && grep -q ': erro:' <<<"$saida"; then
		echo "ok    catálogo $caso (erro)"
	else
		echo "FALHA catálogo $caso: esperado erro"
		echo "$saida" | sed 's/^/      /'
		falhas=$((falhas + 1))
	fi
done

# Catálogo de sons: o do jogo não tem aviso; o de avisos carrega (código 0) e avisa cada linha.
total=$((total + 1))
saida=$(./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" --sounds data/sounds.txt tests/maps/ok.txt)
if [ $? -eq 0 ] && ! grep -q ': aviso:\|: erro:' <<<"$saida"; then
	echo "ok    catálogo data/sounds.txt (sem avisos)"
else
	echo "FALHA catálogo data/sounds.txt: esperado sem avisos"
	echo "$saida" | sed 's/^/      /'
	falhas=$((falhas + 1))
fi
total=$((total + 1))
saida=$(./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" --sounds tests/data/sons_avisos.txt tests/maps/ok.txt)
if [ $? -eq 0 ] && [ "$(grep -c 'sons_avisos.txt:[0-9]*: aviso:' <<<"$saida")" -eq 4 ]; then
	echo "ok    catálogo tests/data/sons_avisos.txt (4 avisos)"
else
	echo "FALHA catálogo tests/data/sons_avisos.txt: esperado 4 avisos"
	echo "$saida" | sed 's/^/      /'
	falhas=$((falhas + 1))
fi

# Migração v0 -> v1: todo caso que carrega (ok/aviso) migra sem erro, e migrar de novo não muda nada.
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/a" "$TMP/b"
for mapa in tests/maps/*.txt; do
	esperado=$(head -n 1 "$mapa" | sed -n 's#^// espera: *\([a-z]*\).*#\1#p')
	[ "$esperado" = erro ] && continue
	total=$((total + 1))
	nome=$(basename "$mapa")
	if ./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" --migrar --saida "$TMP/a" "$mapa" >/dev/null \
		&& ./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" --migrar --saida "$TMP/b" "$TMP/a/$nome" >/dev/null \
		&& cmp -s "$TMP/a/$nome" "$TMP/b/$nome"; then
		echo "ok    $mapa (migra para v1 e é estável)"
	else
		echo "FALHA $mapa: migração com erro ou instável"
		diff "$TMP/a/$nome" "$TMP/b/$nome" 2>&1 | sed 's/^/      /'
		falhas=$((falhas + 1))
	fi
done

# Os mapas de maps/ já estão em v1 canônico: regravar dá o mesmo arquivo.
for mapa in maps/*.txt; do
	total=$((total + 1))
	nome=$(basename "$mapa")
	if ./mapcheck --catalog "$CATALOG" --items "$ITEMS" --enemies "$ENEMIES" --weapons "$WEAPONS" --migrar --saida "$TMP/b" "$mapa" >/dev/null \
		&& cmp -s "$mapa" "$TMP/b/$nome"; then
		echo "ok    $mapa (v1 canônico)"
	else
		echo "FALHA $mapa: não está em v1 canônico (rode ./mapcheck --migrar com os catálogos)"
		diff "$mapa" "$TMP/b/$nome" 2>&1 | sed 's/^/      /'
		falhas=$((falhas + 1))
	fi
done

echo
if [ "$falhas" -ne 0 ]; then
	echo "❌ $falhas de $total casos falharam."
	exit 1
fi
echo "✅ $total casos passaram."
