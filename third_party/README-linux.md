# libSDL3.so.0 (Linux x86_64)

- Source : SDL 3.4.20, `release-3.4.20` de https://github.com/libsdl/SDL (licence zlib, voir `SDL3-LICENSE.txt`).
- Compilation : `zig cc -target x86_64-linux-gnu.2.28`, CMake, `-DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_STATIC=OFF`, X11 seul (sans audio, sans Wayland), puis `strip --strip-unneeded`.
- glibc minimale : 2.28 (symboles les plus récents utilisés : `GLIBC_2.27`).
- Dépendances dynamiques : `libm`, `libc`, `libpthread`, `libdl`. Les bibliothèques X11 sont chargées par `dlopen` à l'exécution (il faut `libX11.so.6` sur la machine).
- Fichier `lib/linux-x64/libSDL3.so.0` (SONAME `libSDL3.so.0`), SHA-256 :
  `e779f315d4e49d7674a9b6426152a71549a4dbbce6dba8a6b4933c385e4ac825`
- Limites : pas d'audio, pas de Wayland.
