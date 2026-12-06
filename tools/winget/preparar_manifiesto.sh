#!/usr/bin/env bash
# Prepara los manifiestos de winget de una versión a partir del instalador ya
# publicado en GitHub (el archivo local debe ser idéntico al del release).
#
# Uso (MSYS2, desde la carpeta del proyecto):
#   tools/winget/preparar_manifiesto.sh 1.1.0
#
# - Si no existe la carpeta de esa versión, la crea copiando la más reciente y
#   cambiando el número de versión.
# - Escribe InstallerSha256 (del instalador en instalador/) y ReleaseDate (hoy).
set -euo pipefail

version="${1:-}"
if [[ ! "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Uso: $0 X.Y.Z" >&2
    exit 2
fi

raiz="$(cd "$(dirname "$0")/../.." && pwd)"
base="$raiz/tools/winget/manifests/d/DonatellaTech/LulumoyStudio"
destino="$base/$version"
instalador="$raiz/instalador/LulumoyStudio-$version-win64.exe"

if [[ ! -f "$instalador" ]]; then
    echo "No existe $instalador. Genérelo con ./empaquetar_windows.sh --instalador" >&2
    exit 1
fi

if [[ ! -d "$destino" ]]; then
    anterior="$(ls -1 "$base" | sort -V | tail -n 1)"
    echo "Creando $version a partir de $anterior"
    cp -r "$base/$anterior" "$destino"
    sed -i "s/${anterior//./\\.}/$version/g" "$destino"/*.yaml
    sed -i -E 's/^(ReleaseDate: ).*/\1PENDIENTE-FECHA/; s/^(  InstallerSha256: ).*/\1PENDIENTE-SHA256/' \
        "$destino/DonatellaTech.LulumoyStudio.installer.yaml"
fi

huella="$(sha256sum "$instalador" | awk '{ print toupper($1) }')"
fecha="$(date +%Y-%m-%d)"
manifiesto="$destino/DonatellaTech.LulumoyStudio.installer.yaml"
sed -i -E "s/^(  InstallerSha256: ).*/\1$huella/; s/^(ReleaseDate: ).*/\1$fecha/" "$manifiesto"

echo "Manifiestos: $destino"
echo "SHA256:      $huella"
echo "Fecha:       $fecha"
echo
echo "Compruebe en PowerShell como administrador:"
echo "  winget validate --manifest \"$(cygpath -w "$destino" 2>/dev/null || echo "$destino")\""
echo "  winget install --manifest \"$(cygpath -w "$destino" 2>/dev/null || echo "$destino")\""
