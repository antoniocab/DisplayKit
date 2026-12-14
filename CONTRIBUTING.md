# Contributing to DisplayKit

[Español](#contribuir-a-displaykit)

Run `./build.sh` and `./Tests/check.sh` from the repository root. Tests use synthetic data and substitute display configuration calls. No external display is required.

Keep EDID validation and unambiguous display matching in place. Do not write to physical monitor memory. Add a regression test for bug fixes. Never commit real EDID files, local profiles, user paths or IOKit dumps.

For UI changes, update both `Resources/en.lproj/Localizable.strings` and `Resources/es.lproj/Localizable.strings`. Keep format arguments in the same order. Check the menu in both languages.

## Release checklist

1. Keep the built-in display available for recovery.
2. Test EDID import, application, cancellation and reset.
3. Save standard and HiDPI modes on separate displays.
4. Test login with and without a display, late connection and a different model.
5. Check that ambiguous, mirrored and unconfigured displays are skipped.
6. Confirm the helper exits but stays registered. Remove the last profile and verify the registration is removed.
7. Extract the ZIP in another test account and verify that it contains no personal settings.

Report the exact chip, display and adapter combination. Distinguish hardware tests from simulations.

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
