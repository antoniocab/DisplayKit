<p align="center"><img src="Resources/DisplayKit.png" width="100" alt="DisplayKit"></p>
<h1 align="center">DisplayKit</h1>
<p align="center">Gestiona HiDPI, frecuencias de refresco y perfiles EDID desde la barra de menús de macOS. Usa el Modo Papel en una pantalla y conserva el color en las demás.</p>

<p align="center">
  <a href="https://github.com/antoniocab/DisplayKit/releases/tag/v0.5.0-beta"><img alt="Versión" src="https://img.shields.io/github/v/release/antoniocab/DisplayKit?include_prereleases&amp;label=versi%C3%B3n&amp;color=6554cb"></a>
  <a href="https://github.com/antoniocab/DisplayKit/releases"><img alt="Descargas totales" src="https://img.shields.io/github/downloads/antoniocab/DisplayKit/total?label=descargas&amp;color=167959"></a>
  <img alt="macOS 15+ · Apple silicon" src="https://img.shields.io/badge/macOS_15%2B-Apple_silicon-374151">
  <a href="https://github.com/antoniocab/DisplayKit/actions/workflows/macOS.yml"><img alt="CI" src="https://github.com/antoniocab/DisplayKit/actions/workflows/macOS.yml/badge.svg"></a>
  <a href="LICENSE"><img alt="MIT" src="https://img.shields.io/badge/licencia-MIT-blue"></a>
</p>

<p align="center">
  <a href="https://github.com/antoniocab/DisplayKit/releases/download/v0.5.0-beta/DisplayKit-0.5.0-beta-macOS-arm64.zip"><img alt="Descargar DisplayKit 0.5.0 beta (ZIP · arm64)" src="https://img.shields.io/badge/Descargar_DisplayKit-0.5.0_beta_%C2%B7_ZIP-2563eb?style=for-the-badge&amp;logo=apple"></a>
</p>
<p align="center">
  <a href="README.md">English</a> · <a href="README.es.md">Español</a> · <a href="https://github.com/antoniocab/DisplayKit/releases/tag/v0.5.0-beta">Novedades</a> · <a href="#roadmap">Roadmap</a> · <a href="https://github.com/antoniocab/DisplayKit/issues/new/choose">Comunicar un problema</a>
</p>

<p align="center"><img src="docs/images/panels-es.jpg" width="740" alt="Menú de DisplayKit con los controles de HiDPI y frecuencia junto al panel de Modo Papel"></p>

## Instalar en el Mac

1. [Descarga el ZIP de la 0.5.0 beta](https://github.com/antoniocab/DisplayKit/releases/download/v0.5.0-beta/DisplayKit-0.5.0-beta-macOS-arm64.zip) para **Apple Silicon con macOS 15 o posterior**. La app tiene firma ad hoc y Apple no la ha notarizado.
2. Cierra la versión anterior, descomprime el ZIP y mueve **DisplayKit.app** a Aplicaciones. Ábrela una vez desde ahí para actualizar cualquier automatización existente.
3. Pulsa el icono del monitor en la barra de menús y elige una pantalla. Puedes probar el **Modo Papel** o cambiar la resolución y la frecuencia sin importar un EDID.

DisplayKit usa el primer idioma compatible de macOS. En **Idioma** puedes elegir **Español**, **English** o **Usar idioma del sistema**. El cambio se ve al volver a abrir el menú. Si el sistema no tiene ninguno de los dos idiomas, se utiliza el inglés.

## Funciones

| Función | Qué puedes hacer |
| --- | --- |
| [Modo Papel](#modo-papel) | Aplica un filtro de lectura a una pantalla y conserva el color en las demás. |
| [HiDPI avanzado](#hidpi-avanzado) | Solicita resoluciones lógicas adicionales y restaura el escalado original. |
| [Perfiles EDID](#configurar-un-monitor) | Exporta el EDID actual, prueba otro y guárdalo junto al modo de vídeo. |
| [Aplicar y salir](#configurar-un-monitor) | Recupera los modos guardados al iniciar sesión o conectar el monitor. El proceso termina tras verificarlos. |
| [Perfiles de escritorio](#hidpi-y-vídeo) | Recupera la disposición del escritorio extendido con un atajo. |
| [Pantallas virtuales](#hidpi-y-vídeo) | Crea un escritorio virtual y duplícalo en otra pantalla. |
| [Vídeo flotante](#hidpi-y-vídeo) | Mantén una ventana, región o pantalla completa a la vista sobre el escritorio. |

**Compatibilidad de la beta.** Los ajustes de EDID, las pantallas virtuales y los filtros avanzados usan API privadas de macOS. Su funcionamiento puede cambiar con las actualizaciones del sistema. Consulta [Funcionamiento y límites](#funcionamiento-y-límites) antes de activar la automatización.

## Modo Papel

La misma carta de prueba con los seis ajustes predeterminados. Compara los círculos de colores y la escala de grises para ver cómo cambia el contraste.

![Papel, Color, Atardecer, Ámbar, Brasa y Rojo](docs/images/filters-es.jpg)

Elige una pantalla en la barra de menús, abre **Modo Papel** y selecciona Papel, Color, Atardecer, Ámbar, Brasa o Rojo. Ajusta la calidez, la atenuación, la textura de algodón, la escala de grises y el acabado mate de cada modo. Pulsa **Restablecer este ajuste** para recuperar los valores iniciales o **Desactivado** para quitar el efecto y el horario de esa pantalla.

- El **Horario diario** permite elegir cuatro franjas. Ordena las horas de menor a mayor. Al seleccionar un modo manualmente se desactiva el horario.
- Pulsa **⌃⌥⌘Esc** para pausar los efectos en todas las pantallas y vuelve a pulsarlo para reanudarlos. Puedes cambiar o desactivar el atajo. Al salir se quitan los efectos y se detiene el horario. Al abrir la app se recuperan tus ajustes.
- Cada pantalla debe poder identificarse de forma inequívoca y estar fuera de un grupo de duplicación. Los filtros experimentales usan API privadas de QuartzCore. Si no están disponibles, DisplayKit ofrece un tinte básico sin escala de grises. El modo Papel no captura la pantalla ni modifica el EDID, los perfiles ICC o el modo de vídeo.

## Configurar un monitor

1. Conecta el monitor en modo extendido. Cierra otras utilidades que apliquen EDID. Mantén una segunda pantalla disponible para recuperar la imagen.
2. En **monitor → EDID → Exportar EDID leído** guarda una copia de la lectura actual. Si otra utilidad ha aplicado un perfil, la lectura podría incluirlo.
3. En **EDID → Importar perfil .bin** elige un EDID de tu propia unidad. Se comprueban cabecera, longitud, sumas de comprobación e identidad. Al importar otro perfil se retira el ajuste automático anterior para ese monitor.
4. Pulsa **Probar EDID**. Confirma solo si ves bien la imagen. Si no confirmas en 20 segundos la app intentará revertir el cambio.
5. Elige el modo deseado en **Resoluciones estándar** o **HiDPI** y confirma. Cada entrada combina resolución y frecuencia. Si aparece «Auto», macOS gestiona la frecuencia.
6. Pulsa **Guardar perfil actual** en el panel principal y confirma. El botón se desactiva si el modo coincide con el perfil. El aviso naranja indica cambios sin guardar. **Aplicar y salir** recupera los perfiles guardados y cierra la interfaz.
7. En el menú principal activa **Aplicar y salir → Al iniciar sesión y conectar pantallas**. La opción manual **Aplicar ahora y salir** ejecuta los perfiles guardados una vez y cierra la interfaz, incluidas las pantallas virtuales creadas por ella.

Cuando la automatización ya está activa, los perfiles nuevos se incorporan al siguiente evento. La opción de reaplicar solo el EDID al despertar necesita la interfaz abierta y se omite para monitores gestionados por el disparador.

Usa **⏻** junto al engranaje, **Ajustes → Salir de DisplayKit** o **⌘Q** para salir sin guardar ni aplicar perfiles. La automatización sigue registrada. Si hay pantallas virtuales activas, se pide confirmación antes de desconectarlas.

## Funcionamiento y límites

Al actualizar DisplayKit, abre la app una vez en su ubicación definitiva para que macOS reconozca la nueva compilación del disparador. El agente aplica el modo a la sesión actual, verifica cinco lecturas consecutivas y termina. Se permiten hasta tres intentos de cambio por pantalla en cada ciclo.

- Se comparan fabricante, producto y serie del EDID. Una identidad ambigua o una pantalla en duplicación se omiten. Dos unidades con la misma identidad EDID no admiten perfiles independientes.
- Se guarda el tamaño lógico, el tamaño del búfer y la frecuencia. El modo debe figurar en la lista de macOS tras aplicar el EDID. Se admite una diferencia inferior a 0,02 Hz por redondeo. La utilidad no genera frecuencias ni fuerza una señal que macOS no enumere.
- El agente de usuario se registra en `~/Library/LaunchAgents/local.antoniocab.DisplayKit.auto.plist`. Un evento externo de IOKit inicia una comprobación de todos los perfiles guardados. Si un adaptador no vuelve a publicar el servicio al reconectar el HDMI, puede faltar el evento. Despertar del reposo tampoco garantiza una reconexión.
- El menú muestra la última comprobación. El agente intenta revertir los cambios si no puede confirmar el modo. Una lectura correcta de macOS no garantiza una imagen visible.
- El flujo original se probó en un Mac M4 con un LG UltraGear a 2560 × 1440 y 144 Hz. Las pruebas de varios perfiles de la versión 0.3 son simuladas. Se agradecen informes con otras configuraciones.

## HiDPI avanzado

En **Opciones de pantalla → HiDPI avanzado**, marca las resoluciones lógicas que quieras solicitar. Para añadir otra, introduce el ancho y el alto en números enteros y pulsa **Añadir**. Desmarca una entrada para quitarla. Las casillas indican qué se pide en el perfil. «Disponible» y las frecuencias reflejan los modos que macOS ofrece ahora.

1. Pulsa **Aplicar escalado**, revisa el resumen y autoriza el cambio como administrador. Afecta a todas las unidades del mismo fabricante y modelo en este Mac, para todos los usuarios.
2. Reconecta el monitor y abre el panel. Si hace falta, reinicia. Activa HiDPI y elige una resolución y una frecuencia disponibles. macOS puede omitir algunos modos.
3. Para volver atrás, abre el editor y pulsa **Deshacer último cambio** o **Restaurar original**. Revisa las casillas y pulsa **Aplicar escalado**. Si no puedes conectar el monitor, usa **Ajustes → Pantallas → Restaurar escalado original** desde otra pantalla. Reconecta el monitor tras restaurar.

El perfil original es el que existía antes de la primera edición con DisplayKit. Si no existía, restaurar elimina el perfil añadido. Los cambios de escalado persisten al cerrar o eliminar la app. Restaura antes de desinstalar. La configuración de escalado y las copias se guardan en `/Library/Displays/Contents/Resources/Overrides` y `/Library/Displays/.DisplayKit`. DisplayKit solo edita perfiles de escalado compatibles. Conserva los que contienen un EDID u otros ajustes. El escalado no modifica el EDID ni el modo guardado en «Aplicar y salir».

## HiDPI y vídeo

- El menú HiDPI muestra los modos nativos que enumera macOS. Para otras dimensiones crea una pantalla virtual con el tamaño lógico y la frecuencia deseados. En la pantalla física elige Duplicación y la pantalla virtual como origen. macOS puede cambiar la frecuencia o rechazar la combinación. La frecuencia virtual no garantiza la de la salida física.
- Los perfiles guardan posiciones y modos del escritorio extendido. Los atajos opcionales son Control + Opción + Comando + 1, 2 o 3. Se requiere el mismo conjunto de pantallas.
- Vídeo flotante usa ScreenCaptureKit y necesita permiso de grabación de pantalla. Procesa localmente una pantalla, una región o una ventana, con un máximo de 1920 píxeles en el lado largo. El menú permite girar, invertir, estirar o ampliar el vídeo. No graba archivos ni transmite por red.
- La atenuación y el tono cálido usan capas de color. No modifican la retroiluminación ni calibran el panel. El inicio automático, los atajos y la prevención del reposo son opcionales.

## Recuperar la imagen y desinstalar

Si pierdes la señal, usa la pantalla integrada para desactivar **Aplicar y salir → Al iniciar sesión y conectar pantallas** antes de reconectar el cable. Selecciona **EDID → Restaurar EDID y apagar automatización** en el monitor afectado. DisplayKit aplica un EDID temporal y no escribe en la memoria del monitor.

Puedes quitar un perfil incluso sin conectar el monitor desde el menú principal **Aplicar y salir**. Quitar el último perfil retira el agente. Antes de mover o borrar la aplicación desactiva la automatización y, si procede, el inicio de la interfaz al iniciar sesión.

## Privacidad

Los perfiles se guardan en `~/Library/Application Support/DisplayKit/Profiles.plist`. Las preferencias locales también pueden contener EDID importados y confirmados. Usa **Olvidar perfil importado** para retirarlos. No publiques estos archivos ni vuelques los datos de identificación del monitor en incidencias. Ninguna compilación necesita incluir un EDID personal.

## Roadmap

Estos hitos son propuestas. El alcance y el orden pueden cambiar a medida que probemos más monitores y adaptadores.

| Versión | Trabajo previsto |
| --- | --- |
| 0.6 | Control desde Terminal, salida JSON, importación y exportación de perfiles y diagnóstico de automatizaciones. |
| 0.7 | Restaurar posiciones y pantalla principal al reconectar. Ofrecer modos HiDPI comunes cuando sean compatibles. |
| 0.8 | Investigar DDC/CI para controlar el brillo físico, el volumen y la entrada de monitores compatibles. |
| 0.9 | Ampliar las pruebas de hardware, mejorar la recuperación y revisar el rendimiento. |
| 1.0 | Versión estable con compatibilidad documentada y procedimientos de recuperación probados. |

## Obtener el código

Clona el repositorio y entra en la carpeta del proyecto.

```sh
git clone https://github.com/antoniocab/DisplayKit.git
cd DisplayKit
```

## Compilar

Con las herramientas de línea de comandos de Xcode instaladas, ejecuta desde la raíz del proyecto

```sh
./build.sh
open build/DisplayKit.app
```

Aparecerá un icono de monitor en la barra superior. Antes de registrar el disparador deja la app en su ubicación definitiva. Cierra la versión anterior antes de abrir una compilación nueva.

## Pruebas y distribución

```sh
Tests/check.sh
build/DisplayKit.app/Contents/MacOS/DisplayKit --list
./build.sh --public
```

El ZIP de distribución se genera en `build/DisplayKit.zip`. Las pruebas verifican perfiles sintéticos, la firma y el empaquetado. Consulta [cómo contribuir](CONTRIBUTING.md#contribuir-a-displaykit) para las pruebas de hardware.

## Autoría y licencia

DisplayKit © 2026 [antoniocab](https://github.com/antoniocab). Distribuido bajo [licencia MIT](LICENSE). Conserva el aviso de autoría y el texto de la licencia en copias o partes sustanciales del software.
