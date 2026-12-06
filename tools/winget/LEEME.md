# Manifiestos de winget

Copia de los manifiestos que se envían al repositorio comunitario
[microsoft/winget-pkgs](https://github.com/microsoft/winget-pkgs). Una vez aceptados:

```powershell
winget install DonatellaTech.LulumoyStudio
```

## En cada versión nueva

1. Generar el instalador (`./empaquetar_windows.sh --instalador --fuentes`) y publicar el
   release `vX.Y.Z` con `LulumoyStudio-X.Y.Z-win64.exe`, `SHA256SUMS.txt` y las fuentes.
2. En MSYS2, desde la carpeta del proyecto:
   ```bash
   tools/winget/preparar_manifiesto.sh X.Y.Z
   ```
   Crea `manifests/d/DonatellaTech/LulumoyStudio/X.Y.Z/` a partir de la versión anterior (si
   no existe) y escribe `InstallerSha256` y `ReleaseDate`. El instalador local debe ser el
   mismo archivo que se subió al release.
3. Comprobar en PowerShell como administrador:
   ```powershell
   winget validate --manifest "<carpeta>"
   winget install --manifest "<carpeta>"
   ```
4. Enviar: `wingetcreate submit "<carpeta>"`, marcar el checklist del pull request y, al
   terminar, revocar el acceso de Winget-Create en GitHub (ver GUIA_DISTRIBUCION.md, punto 5).

## Notas

- El instalador es NSIS (CPack): se instala en silencio con `/S` y pide permisos de
  administrador (`Scope: machine`).
- El programa se registra en Windows con la clave fija `Lulumoy Studio` desde la versión
  1.0.0 (`ProductCode`), así que cada versión reemplaza a la anterior. No hace falta el
  script de migración que necesitó Ibanasca.
- `Architecture: x64` se declara a mano: el ejecutable del instalador NSIS es de 32 bits,
  pero instala el programa de 64 bits.
