# WiniPDF

<p align="center"><img src=".github/wini-logo-256.png" width="120" alt="WiniPDF"></p>

**Español** · [English summary](#english)

<h3 align="center"><a href="https://github.com/osvrangel03-ranger/WiniPDF/releases/download/v0.8.3/WiniPDF-0.8.3-instalador.exe">⬇ Descargar WiniPDF para Windows (.exe, 27 MB)</a></h3>
<p align="center"><sub>Windows 10 u 11 de 64 bits · ¿Sin instalar? <a href="https://github.com/osvrangel03-ranger/WiniPDF/releases/download/v0.8.3/WiniPDF-0.8.3-portable.zip">Versión portable (.zip, 20 MB)</a> · <a href="#descargar-y-usar">Antes de instalar</a></sub></p>
<p align="center"><sub>📱 ¿En el teléfono? <a href="https://github.com/osvrangel03-ranger/WiniPDF-Android">WiniPDF para Android</a>: lee PDF, EPUB y cómics, y también crea y edita Word, Excel y PowerPoint</sub></p>

Un lector de documentos **rápido y ligero** para Windows, con identidad visual
propia y la interfaz en español.

WiniPDF es un fork de **[SumatraPDF](https://github.com/sumatrapdfreader/sumatrapdf)**,
el mejor lector ligero de Windows, creado por **Krzysztof Kowalczyk** y su
comunidad. El motor, la velocidad y décadas de refinamiento son suyos: este
proyecto existe gracias a ellos.

<p align="center">
  <img src=".github/screenshots/wini-carbon.png" width="380" alt="Tema WiniCarbon (oscuro)">&nbsp;
  <img src=".github/screenshots/wini-amber.png" width="380" alt="Tema WiniAmber (claro)">
</p>
<p align="center"><sub>Temas propios <b>WiniCarbon</b> y <b>WiniAmber</b>, siguiendo el modo claro/oscuro de Windows</sub></p>

---

## ¿Qué es y qué no es?

**Es** un lector de documentos que se siente actual en Windows 11 sin dejar de
abrir al instante: temas propios, español completo, icono con identidad, barra y
pestañas con material, página de inicio modernizada.

**No es** un lector "con más funciones". No hay IA (la que trae el código de
SumatraPDF va apagada), ni conversión, ni una tienda de extensiones. El motor es el de SumatraPDF y se deja en paz.

La regla con la que se decide cada cambio: **si resta velocidad o suma peso, no
entra**. La identidad se construye con acabado, no con funciones.

## ¿Por qué "la piedra de ámbar"?

> *El ámbar encapsula y deja ver sin alterar. Eso es un PDF.*

El ámbar preserva lo que atrapa durante millones de años: visible, intacto,
intocable. Exactamente la promesa del formato PDF. El icono es un cubo de
ámbar; dentro, un documento con la esquina doblada y la etiqueta **WINI**,
preservado como todo lo que abras con este lector.

El dúo negro + ámbar es además un homenaje a los colores de SumatraPDF.

## Cómo está hecho (y por qué no lo reescribimos)

WiniPDF **no** es una aplicación nueva: es SumatraPDF parcheado en su sitio. Eso
es una decisión, no una limitación.

La idea de "sacarle el esqueleto" al programa y meterlo en un cuerpo moderno
(Qt, WinUI, GPUI, WebView2) suena bien y es una trampa: el esqueleto *es* la
aplicación. Años de manejo de ventanas Win32, renderizado, scroll, foco,
accesibilidad y casos raros están entrelazados con la interfaz. Moverlo a otro
cuerpo significa reescribir la mitad del programa, congelar el producto durante
meses y —casi seguro— perder la velocidad de apertura que es justo lo que hace
especial a Sumatra.

Así que la apuesta es la contraria: **conservar el motor y el esqueleto, y
modernizar la piel con parches pequeños y reversibles**. El valor del fork se mide
en el tamaño del diff (unas 3.000 líneas en 43 archivos de código). Cada parche está marcado
con `// WiniPDF:` y documentado, para poder reaplicarlo cuando el proyecto se
sincronice con el upstream.

## Qué cambia respecto a SumatraPDF

- **Dos temas propios**: `WiniCarbon` (oscuro) y `WiniAmber` (claro), con
  jerarquía de superficies, píldoras redondeadas y pestañas tipo cápsula.
- **Español completo**: las ~1.400 cadenas que usa la aplicación, no una
  traducción a medias.
- **Identidad**: icono, nombre, *Acerca de* propio (`vX.Y.Z (base 3.7)`),
  diálogos con marca y chequeo de actualizaciones apuntando a nuestras releases.
- **Inicio moderno**: buscador redondeado con lupa, tipografía del sistema,
  selector de vista en chips y botón "Abrir…" con superficie.
- **Material en el chrome**: la barra y la banda de pestañas insinúan el fondo
  del escritorio (difuminado y teñido con el tema), y el marco de la ventana va
  redondeado.
- **Ventana a la medida**: un documento nuevo abre con la proporción de su página.
- **Detalles de uso**: botón "+" para abrir otro documento en una pestaña nueva,
  página como chip, y las pestañas con cierre al pasar el ratón.

## Formatos

Todo lo que abre SumatraPDF: **PDF, EPUB, MOBI, XPS, DjVu, CHM, CBZ/CBR, FB2,
TXT/Markdown** e imágenes (PNG, JPEG, WebP, AVIF, entre otras).

## Descargar y usar

- **Instalador** ([`WiniPDF-0.8.3-instalador.exe`](https://github.com/osvrangel03-ranger/WiniPDF/releases/download/v0.8.3/WiniPDF-0.8.3-instalador.exe), unos 27 MB). Pregunta lo justo:
  para quién (tú o todos los usuarios), carpeta, tema inicial (Carbón, Ámbar o
  seguir a Windows), accesos directos y si quiere registrar los formatos con su
  icono. **Si ya tienes una versión anterior, desinstálala primero.**
- **Portable** ([`WiniPDF-0.8.3-portable.zip`](https://github.com/osvrangel03-ranger/WiniPDF/releases/download/v0.8.3/WiniPDF-0.8.3-portable.zip), unos 20 MB). Descomprime **todo** el
  zip en una carpeta y abre `WiniPDF.exe`; necesita las DLL que van a su lado.

Los dos están en [Releases](https://github.com/osvrangel03-ranger/WiniPDF/releases/latest).

WiniPDF **no está firmado digitalmente**, así que Windows puede mostrar el aviso
de SmartScreen la primera vez ("Más información → Ejecutar de todas formas"). No
es un error: es el precio de no pagar un certificado de firma. Para comprobar que
la descarga es la original, compara su SHA-256 con el de las notas de la release:

```powershell
Get-FileHash .\WiniPDF-0.8.3-instalador.exe
```

Requisitos: Windows 10 u 11 (64 bits).

## Seguridad: qué archivos abrir

El motor de WiniPDF es el de SumatraPDF de **agosto de 2026**, con unos pocos
arreglos de seguridad posteriores añadidos a mano. No recibe todos los que
SumatraPDF publica, así que un archivo preparado con mala intención podría
aprovechar un fallo ya corregido allí.

- Para tus propios documentos, libros y cómics: adelante.
- Para archivos de origen dudoso (correos inesperados, descargas raras): usa un
  lector actualizado, como [SumatraPDF](https://www.sumatrapdfreader.org) o tu
  navegador al día.

## Estado del proyecto

**Terminado, sin mantenimiento activo.** La 0.8.3 es la versión final prevista:
hace lo que se propuso y no hay más funciones en camino. No se sincroniza con
SumatraPDF ni hay calendario de actualizaciones, y la app no se actualiza sola.

El código queda libre para quien quiera seguirlo. Puedes escribir en
[Issues](https://github.com/osvrangel03-ranger/WiniPDF/issues) o a
**osv.rangel03@gmail.com**, pero sin compromiso de respuesta ni de arreglo.

## Créditos

- **Motor y base**: [SumatraPDF](https://github.com/sumatrapdfreader/sumatrapdf),
  de **Krzysztof Kowalczyk** y su comunidad, más las librerías de terceros
  (MuPDF y compañía, ver `AUTHORS`).
- **Identidad, icono y dirección de diseño**: **Osvaldo**
  ([@osvrangel03-ranger](https://github.com/osvrangel03-ranger)).
- Desarrollo asistido por herramientas de IA.

## Apoya el proyecto

WiniPDF es gratis y seguirá siéndolo. Las donaciones van íntegras a las
herramientas de desarrollo (compilación, IA y automatización).

**GitHub Sponsors** es el único medio de donación:
[github.com/sponsors/osvrangel03-ranger](https://github.com/sponsors/osvrangel03-ranger).
No hay PayPal ni ninguna otra vía; si otro sitio pide dinero "para WiniPDF", no
somos nosotros.

## Licencia

**GPLv3**, heredada de SumatraPDF. El código de este fork también es libre: si
modificas y distribuyes WiniPDF, tienes que publicar tus cambios con la misma
licencia.

---

<a id="english"></a>

## English summary

WiniPDF is a **fast, lightweight document reader for Windows** with its own visual
identity and a Spanish-first interface. It is a fork of **SumatraPDF** by
Krzysztof Kowalczyk and its community; the engine and its speed are entirely
theirs.

It is **not** a feature-heavy reader: no AI (the one in
SumatraPDF's code is switched off), no conversion. The fork
exists to give the app a modern, coherent finish (two themes, complete Spanish,
icon, rounded chrome with simulated backdrop blur, a modern home page) while
keeping SumatraPDF's legendary startup speed.

**Why not rewrite the GUI?** Because the Win32 skeleton *is* the app: replacing
it with Qt, WinUI, GPUI or WebView2 would mean rewriting half the program, months
with the product frozen, and losing the speed that makes Sumatra special. The
choice is to keep the engine and modernize the skin with small, reversible
patches (about 3,000 lines in 43 source files), each marked `// WiniPDF:`.

**Formats**: PDF, EPUB, MOBI, XPS, DjVu, CHM, CBZ/CBR, FB2, TXT/Markdown and
images. **Installer** or **portable** `.zip` (extract everything). Not
code-signed: SmartScreen may warn on first run.

**Status**: finished, not actively maintained. The engine dates from August 2026
plus a few hand-picked security fixes. For files you don't trust, use an
up-to-date reader such as [SumatraPDF](https://www.sumatrapdfreader.org).

**Contact**: [issues](https://github.com/osvrangel03-ranger/WiniPDF/issues) or
osv.rangel03@gmail.com; no reply or fix is guaranteed.

**License**: GPLv3. **Donations**: GitHub Sponsors only.
