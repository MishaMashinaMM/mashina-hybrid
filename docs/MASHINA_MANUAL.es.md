# MASHINA DRUM SAMPLER — Manual de usuario
v0.1 · FM-1_920 · Restauración completa por USB verificada en un FM1 real.

## 1. Instalación
**Cada instalación es destructiva, incluso al reinstalar la misma versión.** Se restablecen las muestras, los ocho kits, la interpretación actual, las macros CC y los ajustes globales (incluidos los emparejamientos Bluetooth). Guarde una copia con la Web Library correspondiente al firmware instalado. No hay migración ni compatibilidad retroactiva.

Abra Web Installer en Chrome o Edge por HTTPS o localhost. Conecte un único FM1 por USB de datos, cierre otras aplicaciones MIDI, permita MIDI/SysEx, confirme la advertencia y pulse Install. No desconecte USB ni alimentación. Si se interrumpe, reanude con exactamente el mismo paquete; termine primero una actualización interrumpida de otro firmware. La identidad es FM-1_920. USER 001 incluye 32 sonidos iniciales; USER 002–008 están vacíos. Un reinicio normal conserva los datos guardados. Antes de instalar, guarde el JSON completo y exporte un .MSB (sección 7). Tras instalar, cargue el MSB desde USB; vuelva a emparejar Bluetooth y a configurar las preferencias del sistema si es necesario.

## 2. Grupos y controles
G1 y G2 tienen 16 pads cada uno, con capas A/B independientes y 32 muestras compartidas. El kit inicial usa una capa por pad, CH1 para G1 y CH2 para G2, notas MIDI 36–51 en ambos. Conecte MIDI USB, TRS o hasta dos controladores Bluetooth. Ajuste el canal en GLO → MIXER. Ambos grupos pueden compartir canal; las notas coincidentes activan ambos. Cada kit guarda las asignaciones de los dos grupos.

| Control | Función |
|---|---|
| SEL | Cambia G1/G2 sin abandonar la pantalla. |
| LFO | Cuadrícula 4×4 de nombres de muestras; otra pulsación cambia de grupo. |
| PRESET / ALGORITHM | Seleccionan pad y capa A/B. |
| SEQ / PLAY | Explora muestras con SELECT o PRESET; PLAY inicia/detiene escucha sin efectos. |
| ENV | PAD MAP, MIX, VELOCITY, PERFORMANCE; SELECT cambia página, K1–K4 editan valores. |
| EDIT / FX / ARP | Edita muestra, efectos, humanización, alternancia y bancos de capas. |
| GLO | Mezcla, afinación, envíos, EQ, sistema, Bluetooth y USB. |
| REC | Abre/cierra las macros CC (fuera de SAVE). |
| SAVE | Kits USER y SAVE ALL / LOAD ALL. |
| HOME / GLO + OCT− | Menú del sistema / todas las notas apagadas. |

En ENV → PAD MAP: K1 nota MIDI, K2 habilita pad, K3 asigna muestra. MIX ofrece capa activa, nivel, panorama y tono. VELOCITY ajusta rango, curva y desplazamiento. PERFORMANCE controla choke, retrigger y otros parámetros.

## 3. Muestras
SEQ muestra nombre, frecuencia, duración, bytes y uso en el kit actual. PLAY permite escuchar sin modificar la asignación; cambiar de muestra o página detiene la escucha. Las 32 ranuras comparten **490.496 bytes PCM8 (479 KiB)**. Frecuencias: 8, 11,025, 16, 22,05 y 32 kHz. A 11,025 kHz hay unos 44,5 segundos de audio mono total; las frecuencias mayores ocupan más memoria. Los kits referencian ranuras: sustituir una muestra afecta a todos los kits que la usan.

## 4. Macros MIDI CC
Hasta 64 asignaciones por canal para parámetros compatibles. Abra REC, pulse OCT+ y envíe un CC desde el controlador. Navegue al grupo, pad, capa y página deseados; gire el mando del parámetro para capturarlo. PRESET selecciona la fila, ALGORITHM activa/desactiva, K1 modo continuo/conmutado, K2/K3 límites inferior/superior, K4 invierte respuesta. OCT− inicia eliminación; OCT+ confirma, OCT− cancela. Guarde con SAVE ALL.

## 5. Guardar y recuperar
SAVE → USER: PRESET o K1 selecciona 001–008, K2 LOAD, K3 ERASE, K4 SAVE; OCT+ confirma. Confirme explícitamente sobrescritura/borrado de kits ocupados. En el nombre, SELECT/ALGORITHM mueve el cursor; PRESET o K cambia caracteres. OCT+ acepta, OCT− cancela. El kit contiene ambos grupos pero no copia las muestras.

Con SELECT en SAVE vaya a herramientas de interpretación: K1 SAVE ALL, K2 LOAD ALL, OCT+ confirma. Conservan canales, mezcla, macros y estado actual. Suelte todas las notas y detenga reproducción externa antes de guardar/cargar. Verifique con reinicio normal, no reinstalación.

## 6. Web Library
Use Chrome/Edge y USB MIDI/SysEx. Android Chrome necesita host USB/OTG; mantenga navegador visible y teléfono despierto. Bluetooth solo transmite MIDI.
- USER: lea el dispositivo, gestione los ocho kits dobles y escriba explícitamente los cambios preparados.
- SAMPLES: lea FM1, importe audio, elija frecuencia y ranura. Guarde JSON o exporte banco SMP4 (.SMP). Escribir sustituye todo el banco: guarde el anterior primero.
- BACKUP: la copia completa contiene kits, interpretación/CC y audio; no incluye emparejamientos Bluetooth ni preferencias del sistema. La restauración verifica cada escritura pero no es atómica. Use SAVE ALL después de restaurar la interpretación a RAM.

## 7. Memoria USB
En una memoria FAT32 coloque uno o varios archivos .SMP SMP4 de nombre libre en la carpeta raíz `MASHINA-DRUM-SAMPLER`. Use un adaptador OTG compatible con alimentación externa. GLO → USB STORAGE, OCT+ para modo host; siga la pantalla para elegir/cargar. OCT− sale. Nunca conecte un ordenador en modo host. SMP3 y copias SEQUENCER son incompatibles.

Para restaurar todo, en BACKUP lea/guarde una copia completa o abra un JSON completo de DRUM SAMPLER y elija **Export USB Backup (.MSB)**. Copie el .MSB en `MASHINA-DRUM-SAMPLER`, en la raíz FAT32; los archivos .SMP son opcionales. Conserve el JSON por separado. Puede guardar varios MSB con nombres distintos y cambiar de configuración musical completa entre actuaciones. En GLO → USB STORAGE, OCT+ y PRESET eligen el archivo MSB; confirme con OCT+. SMP solo reemplaza muestras; MSB restaura los ocho kits, las muestras, la interpretación actual y las macros. Detenga MIDI externo y suelte las teclas. Espere BACKUP VERIFIED: se comprueba el archivo completo antes de escribir y se ejecuta SAVE ALL automáticamente, sin reiniciar. Los ajustes del sistema y emparejamientos Bluetooth no cambian. No desconecte la memoria ni la alimentación; una interrupción durante la escritura puede dejar una restauración parcial.

## 8. Polifonía y emulador
Máximo adaptativo: 60 voces de **capa** más cuatro colas de fundido. Dos capas pueden consumir dos voces por golpe. Pruebas nativas: 60 sin efectos, 48 con distorsión, 40 con distorsión y todos los envíos; no son medidas físicas. Pruebe 2 núcleos/320 MHz con Bluetooth, controladores, CC, efectos, liberación de notas y almacenamiento. En Web Emulator pulse Switch on; WASM y flash/Bluetooth simulados permiten ensayar sin FM1. Las copias del emulador son independientes de las copias físicas. El rendimiento real requiere pruebas.
