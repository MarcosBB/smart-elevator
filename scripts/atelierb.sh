#!/bin/bash
# Roda o Atelier B pela linha de comando (bbatch) sobre as máquinas do projeto.
#
#   scripts/atelierb.sh gerar   -> type check, B0 Check e tradução para C;
#                                  copia os .c/.h gerados para codigo/gerado/
#   scripts/atelierb.sh provar  -> type check, gera as obrigações de prova,
#                                  roda o provador automático e grava o
#                                  resumo em docs/provas.txt
#
# O Atelier B fica em ATELIERB_HOME (padrão: instalação do Atelier B free
# no macOS). O projeto Atelier B é temporário, em build/atelierb/.
set -euo pipefail

ACAO="${1:-gerar}"
RAIZ="$(cd "$(dirname "$0")/.." && pwd)"
ATELIERB_HOME="${ATELIERB_HOME:-/Applications/atelierb-free-arm64-24.04.2.app/Contents/Resources}"
BBATCH="$ATELIERB_HOME/bin/bbatch"
RECURSOS="$ATELIERB_HOME/etc/AtelierB"
PROJETO="smart_elevator_build"
TRABALHO="$RAIZ/build/atelierb"
FORCA_PROVA="${FORCA_PROVA:-2}"

if [ ! -x "$BBATCH" ]; then
    echo "bbatch não encontrado em $BBATCH (ajuste ATELIERB_HOME)" >&2
    exit 1
fi

bbatch() {
    "$BBATCH" -r="$RECURSOS" "$@"
}

# recria o projeto Atelier B do zero
printf 'rp %s\nquit\n' "$PROJETO" | bbatch >/dev/null 2>&1 || true
rm -rf "$TRABALHO"
mkdir -p "$TRABALHO/bdp" "$TRABALHO/lang"

COMANDOS="$TRABALHO/comandos.txt"
{
    # caminhos relativos: o crp não aceita caminhos com espaço
    echo "crp $PROJETO bdp lang"
    echo "op $PROJETO"
    echo "af \"$RAIZ/ElevatorContext.mch\" \"$RAIZ/ElevatorContext_i.imp\" \"$RAIZ/ElevatorSystem.mch\" \"$RAIZ/ElevatorSystem_i.imp\""
    for componente in ElevatorContext ElevatorContext_i ElevatorSystem ElevatorSystem_i; do
        echo "t $componente"
    done
    case "$ACAO" in
        gerar)
            echo "b0c ElevatorContext_i"
            echo "b0c ElevatorSystem_i"
            echo "b2c ElevatorContext_i"
            echo "b2c ElevatorSystem_i"
            ;;
        provar)
            for componente in ElevatorContext ElevatorContext_i ElevatorSystem ElevatorSystem_i; do
                echo "po $componente 0"
                echo "pr $componente $FORCA_PROVA"
            done
            for componente in ElevatorContext ElevatorContext_i ElevatorSystem ElevatorSystem_i; do
                echo "s $componente"
            done
            ;;
        *)
            echo "uso: $0 [gerar|provar]" >&2
            exit 1
            ;;
    esac
    echo "clp"
    echo "quit"
} > "$COMANDOS"

SAIDA="$TRABALHO/saida.txt"
(cd "$TRABALHO" && bbatch -i="$COMANDOS" > "$SAIDA" 2>&1) || true

if grep -q -E "Interpretation aborted|error" "$SAIDA"; then
    grep -E "error|Error|aborted" "$SAIDA" >&2
    echo "Atelier B terminou com erro; saída completa em $SAIDA" >&2
    exit 1
fi

case "$ACAO" in
    gerar)
        mkdir -p "$RAIZ/codigo/gerado"
        rm -f "$RAIZ/codigo/gerado/"*.c "$RAIZ/codigo/gerado/"*.h
        cp "$TRABALHO/lang/c/"*.c "$TRABALHO/lang/c/"*.h "$RAIZ/codigo/gerado/"
        echo "Código C gerado pelo Atelier B em codigo/gerado/:"
        ls "$RAIZ/codigo/gerado"
        ;;
    provar)
        sed -n '/Printing the status/,/End of Printing the status/p' "$SAIDA" > "$RAIZ/docs/provas.txt"
        grep -E '^\| (ElevatorContext|ElevatorContext_i|ElevatorSystem|ElevatorSystem_i) ' "$RAIZ/docs/provas.txt" || true
        echo "Resumo completo em docs/provas.txt"
        ;;
esac
