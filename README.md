# W.o.b.b.l.y R.a.l.l.y  (PS3 HEN)

Juego original de carreras de fisicas absurdas para PS3 con HEN, escrito en C++ sobre PSL1GHT.
**Desarrollado por Lublack766** - Discord: https://discord.gg/tD2DCQNJf

## Contenido
- 24 niveles en 6 mundos (pradera, desierto, cueva, nieve, fabrica, infierno)
- 4 vehiculos con jinete ragdoll (silla, moto, segway, triciclo), fisica Verlet propia
- Peligros: pinchos, sierras, minas explosivas, rocas, cajas, turbos y resortes; estrellas y checkpoints
- Creador de mapas (terreno libre + objetos), 8 ranuras de guardado, probar mapa al momento
- Multijugador local de carrera hasta 4 mandos
- Musica y efectos sintetizados en tiempo real (no hay archivos de audio externos)
- Icono y fondo del XMB (ICON0.PNG / PIC1.PNG)

## Compilar con GitHub Actions (recomendado)
1. Sube esta carpeta a un repositorio nuevo de GitHub.
2. Pestana **Actions** -> "Compilar PKG para PS3" -> espera (la 1a vez compila el toolchain, ~40-60 min; despues queda en cache).
3. Descarga el artefacto `WobblyRally-PS3-PKG` (el archivo `.pkg`).
4. Copialo a un USB, instalalo desde *Game > Install Package Files* con HEN activo.

## Compilar en local
```
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=$PS3DEV
export PATH=$PATH:$PS3DEV/bin:$PS3DEV/ppu/bin
make pkg
```

## Controles
Arriba/R2 acelerar - Abajo/L2 frenar - Izq/Der inclinar - X saltar - Circulo salir disparado
Triangulo reintentar desde checkpoint - Start pausa.

Editor: stick mover, X colocar, Triangulo cerrar forma, Cuadrado borrar, Select cambiar terreno/objetos,
L1/R1 tipo de objeto, stick derecho girar/tamano, L2/R2 zoom, Start menu (probar/guardar/cargar).
Los mapas se guardan en `/dev_hdd0/game/WBRL00001/USRDIR/maps/`.

## Probar la logica en PC
`host/` contiene una plataforma de prueba sin ventana que genera capturas PPM:
`g++ -std=gnu++14 -O2 -o hwapp host/platform_host.cpp source/app.cpp source/editor.cpp source/game.cpp source/render.cpp source/physics.cpp source/level.cpp source/gfx.cpp source/audio.cpp`
