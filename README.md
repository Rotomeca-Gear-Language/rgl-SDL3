# SDL3 pour RGL

Fenêtres, rendu 2D, clavier et souris avec [SDL3](https://libsdl.org), pour RGL.

Le paquet embarque SDL 3.4.20 (en-têtes, `SDL3.dll` pour Windows x64 et `libSDL3.so.0` pour Linux x86_64, licence zlib dans `third_party/`) et une fine couche C (`shim/`) qui garde les pointeurs de SDL de son côté : RGL ne voit que des numéros de fenêtre et de rendu. Les événements se lisent par sondage (`pollEvent`).

## Installer

```sh
rgl add github.com/rotomeca-gear-language/rgl-sdl3
```

Le paquet contient du C et une bibliothèque précompilée : le projet doit les autoriser, dans son `rgl.json` :

```json
{
    "package-trust": {
        "cpp": ["github.com/rotomeca-gear-language/rgl-sdl3"],
        "binaries": ["github.com/rotomeca-gear-language/rgl-sdl3"]
    }
}
```

`SDL3.dll` (Windows) ou `libSDL3.so.0` (Linux x86_64) est copiée à côté de l'exécutable. Sous Linux, il faut que le chargeur la trouve à l'exécution : lancer le programme avec `LD_LIBRARY_PATH=.` (le lien n'ajoute pas de `rpath`). Voir `third_party/README-linux.md` pour les détails de cette bibliothèque (version, options de build, empreinte).

## Utiliser

```
import package SDL3 as Sdl;

gear run(): uint {
    if (not Sdl.init()) {
        return 1;
    }
    var window: Sdl.createWindow("Bonjour", 640, 360, false);
    if (window eq null) {
        return 2;
    }
    var renderer: Sdl.createRenderer(window);
    if (renderer eq null) {
        return 3;
    }
    Sdl.setColor(renderer, 20, 30, 60, 255);
    Sdl.clear(renderer);
    Sdl.present(renderer);
    Sdl.delay(1000);
    Sdl.quit();
    return 0;
}

!train |> $ run();
```

Voir `rgl-SDL3-demo` pour un carré que l'on déplace aux flèches.

## Ce qui est couvert

Initialisation, fenêtres, rendu 2D (couleur, effacer, rectangle plein, présenter), événements (quitter, clavier, souris, molette, redimensionnement), temps et attente. Le reste de SDL3 (audio, manettes, images, texte) n'est pas encore là.

## Une boucle de jeu en RGL

RGL n'a pas de `while` : la boucle est un gear qui s'appelle lui-même en dernière instruction (`return _loop(…)`). Le compilateur la transforme en vraie boucle, mais seulement si ce gear n'appelle **aucun autre gear récursif** ; sinon la profondeur est limitée (200 par défaut). Ou alors, avec un guard dans un train avec `*`.

## Mise à jour de SDL

Les en-têtes viennent de `SDL3-devel-3.4.20-mingw.zip` (release officielle `libsdl-org/SDL`, `x86_64-w64-mingw32/include` et `bin/SDL3.dll`). Pour changer de version : remplacer `include/SDL3`, `lib/windows-x64/SDL3.dll` et `third_party/SDL3-LICENSE.txt`, puis incrémenter `version` dans `rgl.json`.
