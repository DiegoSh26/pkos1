# MusicOS — Acciones manuales, pruebas y preparación

Este documento separa lo que deberá realizar manualmente el propietario del dispositivo. No hay que ejecutar todavía las conexiones o pruebas eléctricas hasta aprobar el plan y documentar el hardware.

## A. Lo que necesito que proporciones antes de implementar

1. Confirmación práctica de que el touch responde al stylus en toda la superficie.
2. Confirmación de si recibiste un altavoz y una batería compatibles, sin conectarlos todavía.
3. Capacidad, tensión, polaridad y fotografía de la etiqueta de la batería, si existe.
4. Lista de accesorios recibidos con la placa.
5. Confirmación visual de los accesorios que utilizarás:
   - microSD;
   - jack de 3.5 mm;
   - altavoz;
   - micrófono;
   - batería;
   - botones o encoder.
6. Preferencia de control: touch, botones, rueda/encoder o combinación.
7. Preferencia de audio inicial: altavoz mono integrado, futura salida estéreo, Bluetooth o combinación.

No conectes un altavoz, batería, DAC o microSD por cables improvisados hasta confirmar voltajes y pinout.

## B. Preparación para las pruebas

Cuando se autorice la implementación, prepara:

- cable USB de datos confiable;
- fuente USB estable;
- microSD de buena calidad, inicialmente de 8 a 32 GB;
- copia de seguridad de la microSD;
- entre 20 y 50 archivos MP3 de prueba legalmente disponibles;
- archivos con distintos bitrates, duraciones y metadatos;
- uno o dos WAV;
- audífonos o bocina apropiados para la salida elegida;
- red Wi-Fi 2.4 GHz con acceso a Internet;
- teléfono con Bluetooth y BLE;
- posibilidad de cortar alimentación durante pruebas OTA controladas.

La colección de prueba debería incluir:

- nombres con acentos y `ñ`;
- artista/álbum desconocido;
- carátula grande y carátula ausente;
- pista corta y pista de más de una hora;
- MP3 válido y un archivo deliberadamente truncado;
- carpetas anidadas y playlist.

## C. Prueba física inicial

Sólo después de recibir el firmware de bring-up:

1. Conecta únicamente USB.
2. Comprueba que no hay calentamiento, olor o ruido eléctrico.
3. Observa la prueba de pantalla y reporta colores, orientación y zonas defectuosas.
4. Pulsa cada botón una sola vez y anota si responde doble o no responde.
5. Si tiene touch, toca centro, esquinas y bordes.
6. Inserta la microSD sólo cuando la pantalla lo solicite.
7. Ejecuta la prueba de audio a volumen bajo.
8. Desconecta y vuelve a encender diez veces.

Detén inmediatamente la prueba si un componente se calienta de forma anormal, la pantalla parpadea por alimentación o aparece olor eléctrico.

## D. Prueba manual del reproductor

1. Inicia con microSD insertada.
2. Confirma que el sistema muestra la biblioteca.
3. Abre Canciones, Álbumes, Artistas y Playlists.
4. Reproduce una pista.
5. Prueba play/pausa, anterior, siguiente y seek.
6. Cambia volumen gradualmente.
7. Navega por la biblioteca mientras continúa el audio.
8. Apaga la pantalla y usa los controles físicos, si existen.
9. Pausa, apaga y reinicia; confirma que recuerda pista, posición y volumen seguro.
10. Reproduce al menos una hora y registra cualquier corte.
11. Prueba nombres con acentos y pistas sin metadatos.
12. Con reproducción detenida, retira la microSD y confirma el aviso.
13. Reinserta la tarjeta y verifica recuperación.

No retires la microSD mientras MusicOS indique que está indexando o escribiendo.

## E. Prueba manual de Wi-Fi y OTA

1. Abre Ajustes → Wi-Fi.
2. Configura una red de 2.4 GHz.
3. Reinicia y confirma que reconecta.
4. Abre Ajustes → Actualización.
5. Comprueba versión actual y versión disponible.
6. Conecta alimentación externa.
7. Inicia la actualización estable.
8. No desconectes durante la primera prueba normal.
9. Confirma que reinicia, conserva música/configuración y muestra la versión nueva.
10. Repite el proceso para volver al otro slot OTA.

Las pruebas de cortar Wi-Fi o alimentación se harán únicamente cuando exista un respaldo USB validado y se indique expresamente en el reporte de prueba.

Resultado esperado ante un firmware defectuoso:

- intenta arrancar la nueva versión;
- detecta el fallo;
- vuelve automáticamente a la versión anterior;
- muestra un aviso y código de diagnóstico;
- sigue reproduciendo sin conectarlo a la computadora.

## F. Prueba manual de Bluetooth

Cuando se habilite:

1. Activa Bluetooth en MusicOS.
2. Empareja audífonos o una bocina.
3. Reproduce, pausa y cambia de pista.
4. Apaga la bocina y confirma que MusicOS no se bloquea.
5. Enciéndela y prueba reconexión.
6. Reinicia MusicOS y verifica que recuerda el dispositivo autorizado.
7. Usa Olvidar dispositivo y confirma que ya no reconecta.
8. Prueba Wi-Fi y Bluetooth juntos.

No aceptes emparejamientos desconocidos. MusicOS deberá ocultar el modo detectable después del tiempo configurado.

## G. Información que deberás registrar en cada prueba

- versión de MusicOS;
- hora aproximada;
- nivel de batería y si estaba conectado a USB;
- modelo/capacidad de microSD;
- salida de audio usada;
- acción que estabas realizando;
- mensaje o código mostrado;
- si se recuperó solo;
- fotografía o video corto cuando sea útil;
- pasos exactos para repetir el problema.

## H. Mantenimiento normal previsto

Una vez terminado el sistema:

- copiarás música a la microSD desde una computadora o mediante una futura sincronización Wi-Fi;
- instalarás firmware desde Ajustes → Actualización;
- usarás USB sólo para recuperación excepcional;
- mantendrás una copia de seguridad de la música y playlists;
- evitarás retirar la tarjeta durante escrituras;
- cargarás el dispositivo antes de actualizar;
- podrás elegir entre canal estable y beta.

## I. Extras recomendados para una versión física mejor

- encoder rotatorio o rueda con clic central;
- botones físicos de play/pausa, anterior, siguiente y bloqueo;
- DAC I2S dedicado;
- amplificador y protección de audición;
- jack con detección de inserción;
- microSD accesible sin desmontar el dispositivo;
- batería con circuito de protección y medidor de carga;
- interruptor de encendido controlado;
- carcasa con ventilación y acceso a USB de recuperación;
- versión futura del hardware con PSRAM y 8/16 MB de flash.

## J. Acciones que no debes realizar todavía

- no flashear binarios genéricos de Internet;
- no borrar la flash;
- no cambiar la tabla de particiones;
- no activar Secure Boot ni Flash Encryption;
- no conectar una batería sin verificar cargador y polaridad;
- no conectar un altavoz directamente a un GPIO;
- no formatear la microSD con música sin respaldo;
- no ejecutar pruebas destructivas OTA hasta tener respaldo restaurable.
