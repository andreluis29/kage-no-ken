#!/usr/bin/env bash
# Compara as regras em C++ com as do jogo original. Precisa de g++ (C++20) e node.
set -euo pipefail
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++20 -O1 -Wall -Wextra -Wshadow -fno-exceptions -o "$out/rules" rules_test.cpp ../Source/KageNoKen/Core/KageRules.cpp
node original.js > "$out/original.txt"
"$out/rules" > "$out/cpp.txt"
if ! diff "$out/original.txt" "$out/cpp.txt" > "$out/diff.txt"; then
	head -40 "$out/diff.txt"
	echo "FALHOU: $(grep -c '^<' "$out/diff.txt") linhas diferentes"
	exit 1
fi
echo "OK: $(wc -l < "$out/cpp.txt") resultados iguais aos do jogo original"
