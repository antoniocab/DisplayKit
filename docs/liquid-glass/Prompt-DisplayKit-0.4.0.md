# Prompt — DisplayKit 0.4.0 · Liquid Glass Redesign

## Contexto

DisplayKit es una aplicación nativa para macOS, gratuita y de código abierto, desarrollada en Objective-C y AppKit, destinada a gestionar monitores externos, EDID personalizados, resoluciones, frecuencias de refresco y pantallas virtuales HiDPI.

- **Repositorio:** https://github.com/antoniocab/DisplayKit
- **Directorio local:** `~/Documents/DisplayKit`
- **Versión actual:** 0.3.1 Beta.
- **Versión objetivo:** 0.4.0 Beta.
- **Compatibilidad mínima:** macOS 15.
- **Arquitectura principal:** Apple Silicon.
- **Idiomas:** Español e inglés.
- **Licencia:** MIT.

La aplicación funciona correctamente y su motor de gestión de pantallas ya ha sido probado en hardware real.

## Objetivo

Rediseñar completamente la interfaz gráfica de DisplayKit siguiendo el lenguaje visual Liquid Glass de Apple, tomando como referencia la maqueta conceptual adjunta.

El resultado debe parecer una utilidad nativa desarrollada por Apple, con una estética similar al Centro de Control de macOS.

La prioridad es mejorar la experiencia de usuario, la organización y la presentación visual, conservando el comportamiento actual del motor.

## 1. Referencia visual

Utilizar como referencia principal la [maqueta conceptual](./referencia.png) incluida junto a este documento.

![Panel Liquid Glass de DisplayKit con un LG UltraGear+, EDID activo y resolución de 2560 × 1440 a 144 Hz](./referencia.png)

Respetar especialmente los siguientes elementos.

- Panel flotante translúcido.
- Esquinas redondeadas.
- Materiales de cristal nativos.
- Representación gráfica del monitor.
- Indicador de EDID activo.
- Selectores independientes de resolución y frecuencia.
- Interruptor HiDPI.
- Iconografía SF Symbols.
- Separadores sutiles.
- Botón destacado «Aplicar y salir».
- Acceso a preferencias mediante engranaje.

Adaptar las proporciones al tamaño real de una aplicación de barra de menús de macOS.

## 2. Arquitectura de interfaz

Sustituir el menú tradicional basado exclusivamente en `NSMenu` por una interfaz interactiva mediante `NSPopover`, AppKit o SwiftUI integrado con el código Objective-C existente.

Evaluar la solución más adecuada antes de implementar.

- Utilizar las API nativas de Liquid Glass disponibles desde macOS 26.
- Mantener compatibilidad con macOS 15 mediante `NSVisualEffectView` y materiales nativos equivalentes.
- Respetar los modos claro y oscuro.
- Respetar las preferencias de accesibilidad del sistema.
- Evitar dependencias externas innecesarias.
- Mantener la compilación mediante `build.sh`.
- No utilizar Electron, tecnologías web ni interfaces HTML.

Separar la interfaz gráfica de la lógica de negocio.

## 3. Barra de menús

Mantener el comportamiento actual.

- Únicamente el icono de pantalla monocromático.
- Sin texto «DK».
- Sin icono permanente en el Dock.
- Adaptación automática al color de la barra superior.
- Apertura mediante clic izquierdo.
- Cierre al pulsar fuera del panel.
- Soporte para Escape.

El panel deberá tener una anchura aproximada de entre 340 y 380 puntos, con altura adaptable al contenido y al espacio disponible.

## 4. Panel principal

La estructura visual deberá aproximarse a la siguiente distribución.

```text
╭─────────────────────────────────────╮
│ DisplayKit                       ⚙  │
│                                     │
│  ┌───────────┐                      │
│  │           │   LG UltraGear+    ⌄ │
│  │   🖥️      │   ● EDID activo      │
│  └───────────┘                      │
│                                     │
│ ─────────────────────────────────── │
│                                     │
│ Resolución         2560 × 1440  ⌄   │
│ Frecuencia              144 Hz  ⌄   │
│ HiDPI                         [●]   │
│                                     │
│ ─────────────────────────────────── │
│                                     │
│ ◫  Perfiles de escritorio       ›   │
│ ▣  Pantallas virtuales          ›   │
│ ◈  Gestionar EDID               ›   │
│ ☀  Imagen y brillo              ›   │
│ ▷  Vídeo flotante               ›   │
│                                     │
│ ─────────────────────────────────── │
│                                     │
│   ╭─────────────────────────────╮   │
│   │      ✓ Aplicar y salir      │   │
│   ╰─────────────────────────────╯   │
╰─────────────────────────────────────╯
```

### Cabecera

- Nombre de la aplicación.
- Botón de preferencias.
- Información de versión accesible desde preferencias.
- Diseño limpio y compacto.

### Representación del monitor

Mostrar una ilustración del dispositivo seleccionado.

Diferenciar visualmente entre:

- Pantalla integrada de MacBook.
- Monitor externo convencional.
- Monitor ultrawide.
- Pantalla virtual.

La ilustración deberá respetar aproximadamente la relación de aspecto del dispositivo.

Utilizar una ilustración vectorial nativa o recursos gráficos propios. Evitar capturar el escritorio real para mostrar la miniatura.

### Selector de monitor

Cuando existan varias pantallas conectadas, permitir cambiar entre ellas desde la cabecera.

Mostrar:

- Nombre del monitor.
- Tipo de pantalla.
- Resolución activa.
- Frecuencia actual.
- Estado del EDID.

Recordar la última pantalla seleccionada cuando siga disponible.

### Estado del EDID

Utilizar indicadores visuales claros.

| Estado | Indicador |
|---|---|
| EDID personalizado activo | Verde |
| EDID original | Gris |
| Perfil pendiente de aplicar | Naranja |
| Error de aplicación | Rojo |
| Estado desconocido | Neutro |

El estado deberá corresponderse con una comprobación real del EDID activo. La existencia de un perfil guardado por sí sola resulta insuficiente para mostrarlo como activo.

## 5. Resoluciones y frecuencias

Implementar controles independientes para resolución y frecuencia de refresco.

### Resolución

- Agrupar modos equivalentes.
- Evitar duplicados.
- Ordenar las resoluciones.
- Identificar las favoritas.
- Mostrar la resolución activa.
- Diferenciar resolución lógica y resolución de renderizado cuando corresponda.

### Frecuencia

- Mostrar exclusivamente frecuencias compatibles con la resolución seleccionada.
- Presentar 143,993 Hz como 144 Hz cuando corresponda.
- Mantener diferenciadas frecuencias como 59,94 Hz y 60 Hz.
- Conservar internamente los valores originales proporcionados por macOS.
- Mantener compatibilidad con frecuencias gestionadas automáticamente.

### HiDPI

Implementar un interruptor nativo.

- Activado cuando el modo actual sea HiDPI.
- Desactivado cuando sea estándar.
- Deshabilitado cuando no exista un modo compatible.
- Evitar generar modos o combinaciones incompatibles.
- Ofrecer acceso a las pantallas virtuales si se necesita una resolución personalizada.

Mantener el mecanismo actual de confirmación y reversión de cambios de pantalla.

## 6. Navegación interna

Los apartados secundarios deberán abrirse dentro del mismo panel mediante navegación jerárquica y transiciones suaves.

Incluir un botón para volver a la pantalla anterior.

Evitar cadenas interminables de submenús tradicionales y ventanas independientes innecesarias.

### Gestión de EDID

Conservar todas las funciones existentes.

- Importar EDID.
- Exportar EDID.
- Probar EDID.
- Restaurar EDID original.
- Olvidar perfil importado.
- Validación de integridad.
- Identificación del monitor.
- Asociación con la automatización.
- Información del perfil activo.

### Pantallas virtuales

- Listado de pantallas virtuales activas.
- Creación mediante resoluciones predefinidas.
- Creación personalizada.
- Configuración de frecuencia.
- Duplicación.
- Eliminación individual.
- Identificación visual de cada pantalla.

La eliminación deberá ser fácilmente localizable.

### Perfiles de escritorio

- Guardar configuraciones.
- Restaurar configuraciones.
- Mostrar los perfiles disponibles.
- Conservar los atajos globales.
- Identificar claramente las acciones que sobrescriben perfiles.

### Imagen y brillo

Conservar las funcionalidades actuales de atenuación por software, tono cálido y sincronización.

Representar la atenuación mediante un deslizador nativo cuando sea viable.

### Vídeo flotante

Conservar todas las funciones existentes de ScreenCaptureKit.

- Captura de pantalla.
- Captura de ventanas.
- Selección de región.
- Frecuencia de captura.
- Rotación.
- Inversión horizontal.
- Pantalla completa.
- Ocultación del cursor.

## 7. Aplicar y salir

Esta funcionalidad es prioritaria y constituye una característica diferencial del proyecto.

Incluir un botón principal destacado con estética Liquid Glass y color de acento del sistema.

El usuario deberá poder realizar las siguientes operaciones:

- Guardar la configuración actual del monitor.
- Consultar los perfiles automatizados.
- Activar o desactivar el disparador.
- Consultar el estado de registro en macOS.
- Consultar la última ejecución.
- Eliminar perfiles.
- Aplicar los ajustes manualmente y cerrar la aplicación.

**Preservar íntegramente el funcionamiento actual de LaunchAgent, launchd y los eventos de IOKit.**

El rediseño debe mantener estas garantías:

- Sin procesos residentes después de aplicar y salir.
- Sin sondeo permanente.
- Sin reaplicaciones innecesarias del EDID.
- Sin duplicidad entre la interfaz y el disparador.
- Sin modificar el EDID al abrir o cerrar el panel.
- Sin restaurar el EDID automáticamente al cerrar la aplicación.

## 8. Ventana de preferencias

Crear una ventana de preferencias nativa, accesible mediante el engranaje de la cabecera.

Organizarla en los siguientes apartados:

| Apartado | Contenido |
|---|---|
| General | Inicio de sesión, idioma y comportamiento |
| Automatización | Estado del disparador y perfiles |
| Pantallas | Información y opciones disponibles |
| Atajos | Configuración de atajos existentes |
| Acerca de | Versión, autoría, licencia y GitHub |

Incluir enlaces al repositorio y a la gestión de incidencias.

Mantener la autoría de `antoniocab` y la licencia MIT.

## 9. Diseño y experiencia de usuario

Seguir las Human Interface Guidelines de Apple.

- Tipografía SF Pro del sistema.
- SF Symbols.
- Materiales nativos.
- Espaciado consistente.
- Controles accesibles mediante teclado.
- Compatibilidad con VoiceOver.
- Animaciones discretas.
- Respeto a Reducir movimiento y Reducir transparencia.
- Contraste suficiente en todos los fondos.
- Adaptación a diferentes escalados HiDPI.
- Estados de error y estados vacíos correctamente diseñados.

Evitar efectos excesivos, degradados artificiales, bordes llamativos y elementos decorativos innecesarios.

El panel debe transmitir la sensación de formar parte del propio sistema operativo.

## 10. Internacionalización

Mantener el sistema de traducciones existente.

- Español.
- Inglés.
- Detección automática del idioma.
- Cambio de idioma sin reiniciar.
- Todas las nuevas cadenas deberán estar localizadas.
- Ningún texto deberá quedar cortado al cambiar de idioma.

## 11. Restricciones críticas

El alcance de esta versión es el rediseño visual y la mejora de usabilidad.

**No modificar innecesariamente el motor existente.**

Preservar especialmente:

- Gestión de EDID mediante `IOAVServiceSetVirtualEDIDMode`.
- Identificación de monitores.
- Configuración de resoluciones.
- Creación de pantallas virtuales.
- Automatización mediante LaunchAgent.
- Persistencia de perfiles.
- Sistema de recuperación de pantalla.
- Compatibilidad con configuraciones anteriores.

Queda expresamente excluido:

- Incorporar telemetría.
- Añadir publicidad.
- Introducir suscripciones.
- Incorporar dependencias de servicios externos.
- Escribir en la EEPROM física del monitor.
- Incluir EDID personales en el repositorio o los binarios.
- Eliminar funcionalidades existentes.
- Crear varias copias permanentes de la aplicación.
- Publicar cambios o releases sin autorización expresa.

## 12. Metodología de desarrollo

1. Auditar el código existente y documentar las funcionalidades actuales.
2. Crear una rama `feature/liquid-glass-ui`.
3. Separar progresivamente la presentación de la lógica de negocio.
4. Implementar los componentes visuales reutilizables.
5. Construir el panel principal.
6. Implementar las vistas secundarias.
7. Crear la ventana de preferencias.
8. Integrar las traducciones.
9. Ejecutar las pruebas existentes.
10. Añadir pruebas de regresión.
11. Compilar y verificar la nueva versión.
12. Presentar capturas del resultado antes de fusionar los cambios.

## 13. Criterios de aceptación

La tarea se considerará terminada cuando:

- [ ] La interfaz sea visualmente coherente con la maqueta.
- [ ] Todas las funciones anteriores sigan disponibles.
- [ ] La aplicación compile correctamente.
- [ ] Se conserve una única aplicación instalada.
- [ ] El panel no provoque cambios de resolución al abrirse.
- [ ] El EDID permanezca activo al cerrar DisplayKit.
- [ ] El disparador continúe funcionando independientemente de la interfaz.
- [ ] La configuración existente se conserve.
- [ ] Las traducciones estén completas.
- [ ] Las pruebas automáticas hayan pasado.
- [ ] No existan regresiones conocidas en las funciones comprobadas.
- [ ] La compilación de distribución esté libre de información personal.
- [ ] Se documenten las pruebas de hardware pendientes.

Las pruebas que impliquen modificar la señal real del monitor deberán realizarse de forma controlada y reversible.

---

**Prioridad absoluta:** conseguir una interfaz de calidad profesional manteniendo la estabilidad, ligereza y privacidad que caracterizan a DisplayKit.
