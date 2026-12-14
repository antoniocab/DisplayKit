# Contribuir a DisplayKit

Compila desde la raíz con `./build.sh` y ejecuta `./Tests/check.sh`. Las pruebas usan datos sintéticos y sustituyen las llamadas de configuración de pantallas. No requieren un monitor externo.

Para cambios en EDID, mantén la validación previa y la selección inequívoca del dispositivo. No aceptamos escrituras en la memoria física del monitor. Añade una prueba que reproduzca el problema. No incluyas archivos .bin reales, perfiles, rutas de usuario ni volcados de IOKit.

## Comprobaciones manuales de una versión

1. Confirma la recuperación de imagen con la pantalla integrada disponible.
2. Prueba importar, aplicar, cancelar y restaurar el EDID.
3. Guarda un modo estándar y otro HiDPI en monitores distintos.
4. Comprueba el inicio de sesión con y sin pantallas, una reconexión posterior y la conexión de otro modelo.
5. Comprueba que se omiten las pantallas duplicadas, las ambiguas y las que no tienen perfil.
6. Comprueba que, tras aplicar los ajustes, el agente deja de ejecutarse y continúa registrado. Elimina el último perfil y comprueba que se retira el registro.
7. Descomprime el ZIP en otra cuenta de prueba y revisa que no arrastre ajustes personales.

La compatibilidad de una combinación de chip, monitor y adaptador no se extrapola a otras. Documenta qué pruebas fueron reales y cuáles simuladas.
