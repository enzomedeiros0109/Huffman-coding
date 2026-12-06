#!/bin/sh
# Testes automaticos: ida e volta (compacta + descompacta + cmp) e
# descompactacao de arquivos montados a mao no formato especificado.
cd "$(dirname "$0")/.." || exit 1
BIN=./huffman
BOOK=file/book.txt
OUT=tests/out
rm -rf "$OUT"; mkdir -p "$OUT"
fail=0

roundtrip() {   # $1 = nome, $2 = arquivo original
    if $BIN -c "$2" "$OUT/$1.huff" && $BIN -d "$OUT/$1.huff" "$OUT/$1.rest" \
       && cmp -s "$2" "$OUT/$1.rest"; then
        printf 'OK   %-22s %10s -> %10s bytes\n' "$1" \
            "$(wc -c < "$2" | tr -d ' ')" "$(wc -c < "$OUT/$1.huff" | tr -d ' ')"
    else
        echo "FALHA $1"; fail=1
    fi
}

decode_expect() {   # $1 = nome, $2 = compactado, $3 = esperado
    if $BIN -d "$2" "$OUT/$1.rest" && cmp -s "$3" "$OUT/$1.rest"; then
        echo "OK   $1"
    else
        echo "FALHA $1"; fail=1
    fi
}

# --- arquivos de teste -------------------------------------------------------
: > "$OUT/vazio.txt"
printf 'a' > "$OUT/um_char.txt"
printf 'aaaaaaa' > "$OUT/aaaaaaa.txt"
head -c 1000000 /dev/zero | tr '\0' 'x' > "$OUT/um_char_grande.txt"
printf 'abracadabra' > "$OUT/abracadabra.txt"
printf '0\n1\n0\n1\n\n\n0011' > "$OUT/zeros_uns_quebras.txt"
printf '\n\n\n\n' > "$OUT/so_quebras.txt"
printf 'ab' > "$OUT/dois_chars.txt"
i=0; while [ $i -lt 256 ]; do printf "\\$(printf %o $i)"; i=$((i+1)); done > "$OUT/todos_bytes.bin"
head -c 3000000 /dev/urandom > "$OUT/aleatorio.bin"
for k in 1 2 3 4 5 6 7 8 9 10; do cat "$BOOK"; done > "$OUT/book_x10.txt"

roundtrip book              "$BOOK"
roundtrip vazio             "$OUT/vazio.txt"
roundtrip um_char           "$OUT/um_char.txt"
roundtrip aaaaaaa           "$OUT/aaaaaaa.txt"
roundtrip um_char_grande    "$OUT/um_char_grande.txt"
roundtrip abracadabra       "$OUT/abracadabra.txt"
roundtrip zeros_uns_quebras "$OUT/zeros_uns_quebras.txt"
roundtrip so_quebras        "$OUT/so_quebras.txt"
roundtrip dois_chars        "$OUT/dois_chars.txt"
roundtrip todos_bytes       "$OUT/todos_bytes.bin"
roundtrip aleatorio_3MB     "$OUT/aleatorio.bin"
roundtrip book_x10          "$OUT/book_x10.txt"

# --- arquivos "de outro programa", montados a mao ----------------------------
# abracadabra com uma arvore diferente da que este programa gera:
#   arvore 0 1a 0 0 1b 1r 0 1c 1d -> a=0 b=100 r=101 c=110 d=111
#   bits 0 100 101 0 110 0 111 0 100 101 0 (+0) = 0x4A 0xCE 0x94
printf '11\n01a001b1r01c1d\n\112\316\224' > "$OUT/ext_abra.huff"
decode_expect externo_abracadabra "$OUT/ext_abra.huff" "$OUT/abracadabra.txt"

# folha unica, sem nenhum byte de dados
printf '7\n1a\n' > "$OUT/ext_folha_unica.huff"
decode_expect externo_folha_unica "$OUT/ext_folha_unica.huff" "$OUT/aaaaaaa.txt"

# folhas com '\n', '0' e '1': arvore 0 1\n 0 1'0' 1'1'; texto "1\n0" = 11 0 10
printf '3\n01\n01011\n\320' > "$OUT/ext_especiais.huff"
printf '1\n0' > "$OUT/esperado_especiais.txt"
decode_expect externo_folhas_especiais "$OUT/ext_especiais.huff" "$OUT/esperado_especiais.txt"

# arquivo vazio escrito apenas como "0\n"
printf '0\n' > "$OUT/ext_vazio.huff"
decode_expect externo_vazio "$OUT/ext_vazio.huff" "$OUT/vazio.txt"

# --- entradas invalidas devem falhar sem travar -------------------------------
printf '5\n01a' > "$OUT/inv_arvore.huff"
printf '50\n01a1b\n\001' > "$OUT/inv_truncado.huff"
head -c 100000 /dev/zero | tr '\0' '0' | sed '1s/^/9\n/' > "$OUT/inv_profundo.huff"
for f in inv_arvore inv_truncado inv_profundo; do
    if $BIN -d "$OUT/$f.huff" "$OUT/$f.rest" 2>/dev/null; then
        echo "FALHA $f (deveria dar erro)"; fail=1
    else
        echo "OK   $f (erro detectado)"
    fi
done

[ $fail -eq 0 ] && echo "TODOS OS TESTES PASSARAM" || echo "HA TESTES FALHANDO"
exit $fail
