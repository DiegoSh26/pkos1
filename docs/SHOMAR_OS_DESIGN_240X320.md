# Shomar OS — Diseño horizontal para ESP32-2432S024R

Estado: especificación de diseño para revisión; todavía no implementada en la placa.

## Dirección del producto

Shomar OS será un reproductor portátil dedicado, inspirado en la claridad y rapidez de un iPod pero con identidad propia. La función principal será escuchar música sin depender del teléfono. Grabadora y Studio permanecerán como módulos posteriores.

Nombre visible propuesto: **Shomar OS Music**.

Principios:

- Música primero.
- Una acción primaria por pantalla.
- Navegación predecible y reversible.
- Controles utilizables con touch resistivo.
- Cero animaciones que puedan interrumpir el audio.
- Funcional sin Wi-Fi; conectividad sólo cuando aporta valor.
- Errores explicados con lenguaje directo.

## Restricciones que gobiernan el diseño

- pantalla horizontal de 320 × 240;
- touch resistivo XPT2046;
- ESP32 clásico sin PSRAM confirmada;
- 4 MB de flash;
- RAM compartida por LVGL, audio, Wi-Fi y Bluetooth;
- microSD como biblioteca principal;
- altavoz integrado mono mediante FM8002A;
- salida estéreo futura por Bluetooth o DAC adicional.

El touch resistivo no debe depender de gestos finos. Toda función esencial tendrá botones visibles y objetivos de al menos 40 × 40 px cuando sea posible.

## Arquitectura de navegación V1

```text
Arranque
  └─ Inicio
      ├─ Continuar escuchando
      ├─ Canciones
      ├─ Álbumes
      ├─ Artistas
      ├─ Playlists
      ├─ Ahora suena
      └─ Ajustes
          ├─ Audio
          ├─ Pantalla
          ├─ Wi-Fi
          ├─ Bluetooth
          ├─ Actualización
          └─ Diagnóstico
```

Notas y Studio quedarán detrás de `Más` en una versión posterior; no ocuparán la navegación principal del MP3.

## Estructura permanente

### Barra superior — 27 px

- título corto o reloj;
- estado de microSD;
- salida de audio;
- Wi-Fi/Bluetooth sólo cuando estén activos;
- batería.

No se mostrarán porcentajes constantemente si reducen legibilidad. Los iconos se dibujarán como vectores simples o bitmaps monocromos pequeños.

### Área de contenido — 195 px aproximados

- cuadrícula principal de dos columnas por tres filas;
- tarjetas de aproximadamente 146 × 56 px;
- texto principal de una línea;
- texto secundario opcional de una línea;
- selección y presión claramente visibles.

### Mini reproductor — fase posterior

- título abreviado;
- estado play/pausa;
- toque abre Ahora suena;
- no compite con las filas de navegación.

## Pantallas V1

### 1. Arranque

- fondo sólido;
- símbolo original de Shomar OS;
- texto pequeño con versión;
- indicador sólo si el arranque tarda más de un segundo;
- al detectar un fallo, cambia a Diagnóstico sin bucles visuales.

Objetivo técnico: sin imagen a pantalla completa; logo pequeño RGB565 o dibujo LVGL.

### 2. Inicio

Orden:

1. Continuar escuchando.
2. Canciones.
3. Álbumes.
4. Artistas.
5. Playlists.
6. Ajustes.

La versión inicial evita tarjetas en cuadrícula porque reducen el área táctil y obligan a cargar más iconografía.

### 3. Biblioteca

- encabezado con Atrás y categoría;
- índice alfabético opcional posterior;
- cinco filas grandes;
- desplazamiento vertical;
- pulsación corta abre/reproduce;
- menú contextual mediante botón visible, no pulsación larga obligatoria;
- estado de indexación no bloqueante.

### 4. Ahora suena

- carátula lateral máxima aproximada: 130 × 130;
- título y artista, una línea cada uno;
- barra de progreso gruesa;
- tiempo actual y total;
- anterior, play/pausa y siguiente;
- volumen accesible mediante botón o pantalla independiente;
- cola y modo de reproducción en acciones secundarias.

La carátula se decodificará a una versión reducida y nunca se conservará simultáneamente en varios tamaños.

### 5. Volumen

- control de gran tamaño;
- valor numérico;
- límite seguro configurable;
- indicador de salida: Altavoz, Bluetooth o futura salida cableada.

### 6. Ajustes

Listas simples con interruptores grandes:

- salida de audio;
- volumen seguro;
- brillo;
- suspensión;
- Wi-Fi;
- Bluetooth;
- canal de actualización;
- información y diagnóstico.

### 7. Actualización

Estados inequívocos:

- buscando;
- versión disponible;
- descargando;
- verificando;
- lista para reiniciar;
- restaurando versión anterior;
- error recuperable.

Nunca se ocultará la recomendación de conectar alimentación. No se iniciará con batería insuficiente.

### 8. Diagnóstico

- versión;
- slot activo;
- causa del último reinicio;
- memoria libre mínima observada;
- estado de SD;
- estado de audio;
- código corto de error;
- exportar registro a microSD.

## Lenguaje visual

### Color

Paleta propuesta de bajo coste visual:

- `Ink`: `#0B0E14` — fondo principal;
- `Panel`: `#171C25` — superficies;
- `Text`: `#F3F5F7` — texto principal;
- `Muted`: `#9AA4B2` — texto secundario;
- `Shomar Blue`: `#4C8DFF` — selección y progreso;
- `Success`: `#39C985`;
- `Warning`: `#F2B84B`;
- `Danger`: `#EF6262`.

Se usará una paleta coherente RGB565; no habrá degradados grandes ni transparencias costosas.

### Tipografía

- una sola familia sans-serif legible;
- tamaños propuestos: 12, 14, 18 y 24 px;
- máximo dos pesos;
- subconjunto de caracteres en español y metadatos musicales;
- fuentes adicionales sólo desde microSD si la arquitectura lo permite sin afectar estabilidad.

### Iconografía

- geometría original y simple;
- trazo consistente;
- tamaños de 16, 20 y 28 px;
- evitar paquetes completos de iconos;
- incluir únicamente los símbolos compilados que utiliza V1.

## Comportamiento táctil

- calibración inicial de cinco puntos;
- matriz guardada en NVS;
- filtrado de ruido y debounce;
- estado visual al presionar;
- ninguna acción destructiva al primer toque;
- confirmación para borrar configuración o biblioteca indexada;
- scroll con umbral suficiente para no abrir filas accidentalmente;
- alternativa visible a swipe y pulsación prolongada.

## Presupuesto de rendimiento

Objetivos iniciales, sujetos a medición:

- UI estable a 25–30 FPS; no perseguir 60 FPS;
- doble buffer parcial, no framebuffer completo doble;
- refrescar sólo áreas modificadas;
- memoria libre continua suficiente para buffers de decodificación MP3;
- cero lectura de carátula desde la tarea de audio;
- ninguna operación de microSD prolongada desde la tarea LVGL;
- Wi-Fi y Bluetooth desactivados cuando no se necesitan;
- animaciones de 120–180 ms y sólo transformaciones simples;
- opción de desactivar animaciones por completo.

Puerta de aceptación: reproducción de ocho horas mientras se navega periódicamente sin cortes ni crecimiento sostenido de heap.

## Recursos gráficos

- splash y logo pequeños;
- una carátula genérica;
- iconos esenciales;
- imágenes de álbum provenientes de microSD y reducidas bajo demanda;
- caché máxima definida por medición, no ilimitada;
- sin GIF en V1;
- sin fondos fotográficos;
- sin sombras desenfocadas.

## Audio y experiencia tipo iPod

V1 tendrá dos perfiles:

1. Altavoz: mono mediante FM8002A, pensado para prueba y escucha casual.
2. Bluetooth: estéreo A2DP, fase posterior a la reproducción local estable.

Para una experiencia real de audífonos cableados se diseñará un accesorio o revisión con DAC I2S estéreo y amplificador de audífonos. No se conectarán audífonos directamente a la salida de altavoz.

## Estados críticos

- Sin microSD: explicar cómo insertarla y permitir Ajustes.
- Biblioteca vacía: explicar dónde copiar música.
- Archivo incompatible: saltar pista y registrar error.
- SD retirada: detener de forma limpia y conservar la cola.
- Batería crítica: guardar estado y apagar.
- OTA fallida: arrancar versión anterior y mostrar resumen.
- Reinicios repetidos: entrar en modo seguro sin Wi-Fi/Bluetooth.

## Evolución del simulador

Antes de portar a LVGL, el simulador web se ajustará para representar fielmente:

- viewport exacto 320 × 240;
- touch resistivo sin gestos obligatorios;
- biblioteca y Ahora suena como flujo principal;
- estados sin SD, batería baja, OTA y rollback;
- salida mono/Bluetooth;
- límites reales de texto y filas.

Después de aprobar el simulador se reproducirán componentes equivalentes en LVGL, sin trasladar HTML/CSS al firmware.

## Entregables de diseño antes del firmware final

1. Mapa de navegación aprobado.
2. Simulador Shomar OS V1 actualizado.
3. Lista cerrada de iconos y fuentes.
4. Estados de error y actualización.
5. Presupuesto de RAM/flash por módulo.
6. Prueba de legibilidad y touch en 240 × 320.
7. Aprobación visual antes de portar todas las pantallas a LVGL.
