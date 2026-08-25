# MusicOS — Perfil de hardware

Estado: unidad física identificada visualmente; mapa GPIO completo y mediciones eléctricas pendientes antes de flashear.

## Identidad confirmada

- Marca de la publicación: DIYTZT.
- Familia: ESP32-2432S024.
- Variante mostrada: ESP32-2432S024R (`R` = touch resistivo).
- MCU detectado: ESP32-D0WD-V3 revisión 3.1, doble núcleo a 240 MHz.
- Módulo: familia ESP-WROOM-32.
- Flash detectada: 4 MB.
- SRAM interna documentada: 520 KB.
- Conectividad: Wi-Fi 2.4 GHz, Bluetooth clásico y BLE.
- USB-serie: CH340 en `/dev/cu.usbserial-110`.

## Pantalla y touch

- Tipo real: TFT IPS, no OLED.
- Tamaño: 2.4 pulgadas.
- Resolución: 240 × 320.
- Color: RGB565, 65K colores.
- Controlador documentado: ILI9341.
- Touch de la variante mostrada: resistivo.
- Stylus pasivo incluido.
- Controlador táctil visible: XPT2046.
- Área visible documentada: 48.96 × 36.72 mm.

La descripción comercial que dice “capacitiva” contradice la fotografía, que indica “IPS Resistive Touch”. La fotografía, el stylus y la letra `R` son coherentes; se tratará como resistiva hasta verificar la unidad física.

## Periféricos integrados identificados

- ranura microSD/TF;
- USB-C;
- botones BOOT y RESET;
- control de retroiluminación;
- amplificador mono FM8002A y conector de altavoz;
- conector y circuito de carga/protección para batería de litio;
- sensor fotosensible;
- LED RGB;
- interfaz serie, GPIO reservados e interfaz anunciada para DHT11.

La fotografía trasera permite leer además:

- PCB serigrafiada como familia `ESP32-024`;
- conversor USB-serie CH340C;
- conector de expansión superior con `GND`, `IO22`, `IO21` y `3.3V`;
- segundo conector con `GND`, `IO35`, `IO22` e `IO21`;
- conector serie/alimentación rotulado `+5V`, `TX`, `RX`, `GND`;
- conectores separados `SPK` y `BAT`;
- ranura TF/microSD integrada;
- antena PCB del ESP32 despejada en el extremo superior.

## Alimentación y tamaño documentados

- entrada del módulo: 5 V;
- consumo de referencia: aproximadamente 100 mA, no necesariamente el máximo con audio, SD, radio y brillo completo;
- dimensiones: 74.4 × 42.9 mm;
- peso: aproximadamente 40 g.

Las cifras comerciales de 1 × 1 × 1 cm y 0.001 kg son incorrectas y no se usarán para la carcasa.

## Firmware y particiones encontrados

- demo Arduino/LVGL sobre ESP-IDF 4.4.3;
- fecha interna: 20 de diciembre de 2022;
- slot activo: `app0`; `app1` no presenta una cabecera válida.

La demo visible reporta aproximadamente 324 KB usados (68%), 33 FPS, 52% de CPU y 8% de fragmentación en la escena fotografiada. Estas cifras no son todavía una medición controlada, pero confirman que el margen de RAM es reducido y que la UI final debe limitar fuentes, imágenes, animaciones y buffers.

| Nombre | Offset | Tamaño | Uso |
|---|---:|---:|---|
| `nvs` | `0x9000` | `0x5000` | configuración |
| `otadata` | `0xE000` | `0x2000` | selección OTA |
| `app0` | `0x10000` | `0x140000` | firmware A |
| `app1` | `0x150000` | `0x140000` | firmware B |
| `spiffs` | `0x290000` | `0x160000` | datos internos |
| `coredump` | `0x3F0000` | `0x10000` | diagnóstico |

La tabla anterior pertenece al respaldo de fábrica. Shomar OS 0.2.0 usa dos slots OTA ampliados para incluir Wi-Fi y Bluetooth:

| Nombre | Offset | Tamaño | Uso Shomar OS |
|---|---:|---:|---|
| `nvs` | `0x9000` | `0x5000` | configuración y credenciales |
| `otadata` | `0xE000` | `0x2000` | selección OTA |
| `ota_0` | `0x10000` | `0x1D0000` | firmware A, 1.81 MB |
| `ota_1` | `0x1E0000` | `0x1D0000` | firmware B, 1.81 MB |
| `spiffs` | `0x3B0000` | `0x40000` | recursos internos, 256 KB |
| `coredump` | `0x3F0000` | `0x10000` | diagnóstico |

## Aptitud como reproductor MP3

La placa integra pantalla, touch, microSD, conectividad, amplificador y batería, por lo que es adecuada para un prototipo MusicOS tipo iPod.

Limitaciones:

- 4 MB de flash y sin PSRAM confirmada;
- slots OTA de sólo 1.25 MB con la tabla actual;
- touch resistivo, apropiado para botones/listas pero menos para gestos;
- GPIO limitados y buses compartidos;
- el FM8002A es un amplificador mono para altavoz; no proporciona por sí solo una salida estéreo de audífonos tipo iPod;
- Wi-Fi y Bluetooth comparten radio y memoria;
- autonomía aún sin medición real.

## Verificaciones pendientes

1. Respaldar los 4 MB de flash.
2. Fotografiar la serigrafía de la unidad física.
3. Contrastar el esquema exacto de esa revisión.
4. Confirmar GPIO del ILI9341.
5. Confirmar GPIO SPI e interrupción del XPT2046 y guardar su calibración en NVS.
6. Confirmar bus y GPIO de microSD.
7. Confirmar backlight, RGB, sensor de luz y botones.
8. Confirmar GPIO de audio hacia el FM8002A, potencia, impedancia admitida y nivel de ruido.
9. Medir polaridad y tensión del conector de batería.
10. Confirmar cargador para una celda Li-ion/LiPo de 3.7 V.
11. Medir RAM con pantalla, SD, Wi-Fi y audio activos.
12. Comprobar expresamente si existe PSRAM.

No se copiará el pinout de la ESP32-2432S028R de 2.8 pulgadas: revisiones similares pueden usar mapas distintos.

## Decisión preliminar para Shomar OS

- orientación: horizontal 320 × 240;
- UI: LVGL, RGB565 y buffers parciales;
- entrada: touch resistivo con objetivos grandes;
- música: microSD;
- audio inicial: FM8002A mono integrado, sujeto a prueba; para audífonos estéreo se necesitará hardware adicional o Bluetooth;
- actualización: HTTPS OTA con rollback;
- BLE: configuración y control;
- A2DP: fase posterior;
- controles físicos externos: recomendados para una carcasa final.

## Fuentes

- fotografía aportada por el propietario;
- diagnóstico directo mediante esptool;
- ficha técnica Guition ESP32-2432S024N/R/C;
- manual de la familia ESP32-2432S024.
