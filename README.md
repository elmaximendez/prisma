# Prisma

Brillo en paralelo para voces y mezclas: tu señal original no se toca, solo se le suma luz.

![Prisma](docs/pantalla.png)

- `motor/Prisma.h`: el sonido, en C++17 y sin dependencias.
- `motor/pruebas.cpp`: pruebas del motor. `motor/comparar.js` lo compara con el de la demo web.
- `plugin/`: el VST3 y su ventana (JUCE 8 y OpenGL).
- `prototipo/`: la demo web de la que salió.
- `instalador/Prisma.iss`: el instalador de Windows (Inno Setup).

## Controles

- **Foco** (hasta +10 dB): Cuerpo 900 Hz, Cara 2,4 kHz, Filo 4,8 kHz.
- **Aire** (hasta +14 dB): Seda 8 kHz, Brillo 13 kHz, Cristal 21 kHz.
- **Cuidar las eses**: baja lo que suma Prisma solo en cada ese.
- **Mismo volumen**: compensa la salida para que más brillo no parezca mejor solo por sonar más fuerte. Aprende de lo que suena y lo guarda en el proyecto.
- **Oír original**: el audio intacto.

También se arrastra la luz: arriba Aire, abajo Foco. Con Shift, más fino. Doble clic en un anillo lo apaga.

Agrega 4 ms de latencia, que FL compensa solo: los usa para llegar a tiempo a las eses.

## Instalar en Windows

Cada cambio en `main` compila el plugin. En **Actions**, abrí la última corrida y bajá `Prisma-instalador-Windows`. El instalador no está firmado: Windows puede mostrar un aviso.

## Compilar y probar

```bash
cmake -S plugin -B build -DCMAKE_BUILD_TYPE=Release -DPRISMA_PRUEBAS=ON && cmake --build build --config Release --target Prisma_VST3 PrismaPruebas
g++ -std=c++17 -O2 motor/pruebas.cpp -o pruebas && ./pruebas && node motor/comparar.js ./pruebas
```

`PrismaPruebas --ver salida=captura.png` abre la pantalla con una voz sintética y saca una captura (Linux).

Para subir de versión: `plugin/CMakeLists.txt` e `instalador/Prisma.iss`.

JUCE y la tipografía Archivo (licencia en `plugin/fuentes/OFL.txt`) tienen sus propias licencias.
