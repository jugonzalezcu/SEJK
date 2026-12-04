# SEJK
Proyecto de Taller de Ing. Electrónica.

Integrantes:

Mahia Alejandra Vanegas Parrado

Julián González Cuellar

David Santiago Farfán

# S.E.J.K. – Sistema de Estudio Julick

**Universidad Nacional de Colombia – Sede Bogotá**  
**Departamento de Ingeniería Eléctrica y Electrónica**  
**ODS 4 – Educación de calidad**

## 1. Descripción del proyecto

S.E.J.K. (Sistema de Estudio Julick) es un proyecto tecnológico y educativo orientado al fortalecimiento de las habilidades de aprendizaje, concentración, memoria y estudio de los estudiantes mediante herramientas interactivas.

El proyecto se fundamenta en las técnicas de aprendizaje y memorización propuestas por Ramón Campayo y Jaime García Serrano, buscando ofrecer una herramienta accesible que se adapte a las necesidades de los estudiantes.

Para su desarrollo se realizaron dos implementaciones:

- **Aplicación informática:** desarrollada mediante MIT App Inventor.
- **Dispositivo electrónico:** desarrollado mediante una pantalla táctil con un microcontrolador ESP32 integrado y programado mediante Arduino IDE.

La implementación electrónica cuenta con dos versiones de PCB, diseñadas mediante KiCad, que incorporan funcionalidades adicionales al dispositivo.

---

## 2. Versiones de la implementación electrónica

### V1.0 – LED

La primera versión incorpora un circuito electrónico que permite controlar la intensidad luminosa de un LED mediante una señal PWM proveniente del GPIO 22 del ESP32.

La intensidad del LED se sincroniza con el ejercicio de seguimiento visual de la aplicación, aumentando y disminuyendo conforme cambia el tamaño de la figura presentada en la pantalla.

Esta implementación conserva las funcionalidades originales del sistema S.E.J.K.

### V2.0 – LED y Audio

La segunda versión conserva las funcionalidades de la V1.0 e incorpora un sistema de conexión para un parlante.

La PCB permite conducir la señal de audio proveniente de la salida SPEAK de la pantalla ESP32 hacia el parlante, reproduciendo una melodía de inicio cuando se enciende el dispositivo.

De esta manera, se integran dos funcionalidades adicionales:

- Control de intensidad luminosa mediante PWM.
- Reproducción de audio durante el inicio del sistema.

Ambas versiones permiten conectar y desconectar el módulo electrónico de la pantalla.

---

## 3. Estructura del repositorio

El repositorio se encuentra organizado en diferentes carpetas y documentos que permiten consultar el proceso de desarrollo, la programación, el diseño electrónico y los archivos necesarios para la fabricación de las PCB.

### 📁 Diagramas de cajas negras

En esta carpeta se encuentran los cuatro diagramas de cajas negras elaborados durante las diferentes etapas del proyecto.

Estos diagramas permiten visualizar la evolución de la implementación electrónica, las modificaciones realizadas y la incorporación progresiva de nuevos componentes y funcionalidades.

La cuarta versión corresponde a la implementación que integra tanto el LED como el sistema de audio.

### 📁 SEJK_KiCad

Esta carpeta contiene el diseño electrónico correspondiente a la primera versión de la PCB, denominada **V1.0 – LED**.

En ella se encuentran:

- Archivos originales del proyecto desarrollado en KiCad.
- Diseño de la placa de circuito impreso (PCB).
- Esquema eléctrico.
- Archivos Gerber y de perforación necesarios para su fabricación.
- Imágenes de la PCB en dos dimensiones (2D).
- Representaciones tridimensionales de la PCB (3D).

Las imágenes fueron obtenidas mediante las herramientas de visualización de KiCad, permitiendo observar la distribución de los componentes y la apariencia de la placa antes de su fabricación.

Los archivos Gerber permiten que las personas interesadas puedan solicitar la fabricación de esta primera versión.

### 📁 SEJK_KiCad_V2.0_LED_AUDIO

Esta carpeta contiene el diseño electrónico correspondiente a la segunda versión de la PCB, denominada **V2.0 – LED y Audio**.

Esta versión incorpora las conexiones necesarias para integrar un parlante utilizando la salida de audio de la pantalla ESP32, conservando el circuito de control del LED de la primera versión.

En esta carpeta se encuentran:

- Archivos originales del proyecto desarrollado en KiCad.
- Diseño actualizado de la PCB.
- Esquema eléctrico de la segunda versión.
- Archivos Gerber y de perforación necesarios para su fabricación.
- Imágenes de la PCB en dos dimensiones (2D).
- Representaciones tridimensionales de la PCB (3D).

Estos archivos permiten consultar, modificar y reproducir el diseño electrónico de la segunda versión.

### 📁 V1.0 - LED

En esta carpeta se encuentra la programación correspondiente a la primera versión de la implementación electrónica.

Se incluyen los archivos de código y las configuraciones utilizadas en Arduino IDE para programar el microcontrolador ESP32, incluyendo los recursos necesarios para el funcionamiento de la pantalla táctil y la implementación del LED.

Esta versión permite controlar la intensidad luminosa del LED de manera sincronizada con el ejercicio de seguimiento visual.

### 📁 V2.0 - LED Y AUDIO

En esta carpeta se encuentra la programación correspondiente a la segunda versión de la implementación electrónica.

Se incluyen los archivos de código y las configuraciones utilizadas en Arduino IDE para conservar las funcionalidades de la primera versión e incorporar la reproducción de una melodía al iniciar el dispositivo.

Esta versión integra el control del LED y la reproducción de audio mediante un parlante conectado a la salida de audio de la pantalla ESP32.

---

## 4. Documentación del proyecto

### 📄 Proyecto taller de electrónica.pdf

Este documento corresponde al desarrollo inicial del proyecto, elaborado de acuerdo con los requerimientos establecidos en la asignatura de Taller de Electrónica.

En él se encuentra la información relacionada con la fundamentación, planificación, alcance y viabilidad del proyecto, incluyendo los siguientes aspectos:

- Identificación y estudio de la problemática.
- Caracterización de la población afectada.
- Justificación del proyecto.
- Objetivo general y objetivos específicos.
- Relación con el ODS 4: Educación de calidad.
- Descripción del prototipo.
- Fundamentación y marco teórico.
- Business Model Canvas.
- Requerimientos funcionales.
- Requerimientos no funcionales.
- Evaluación de viabilidad de los requerimientos funcionales y no funcionales.
- Alcance del dispositivo electrónico.
- Alcance de la aplicación informática.
- Aspectos que quedan fuera del alcance inicial del proyecto.
- Referencias bibliográficas utilizadas para el desarrollo de la implementación.

Este documento permite comprender los fundamentos académicos, técnicos y metodológicos que dieron origen al proyecto S.E.J.K.

### 📄 S.E.J.K semana 4.pdf

Debido a que S.E.J.K. también fue desarrollado como proyecto de la asignatura de Introducción a la Ingeniería Electrónica, se incluye la bitácora del proceso de trabajo realizado durante su desarrollo.

Este documento recopila el proceso de investigación, planificación, diseño, programación y desarrollo de las dos implementaciones:

- Aplicación informática desarrollada mediante MIT App Inventor.
- Dispositivo electrónico desarrollado mediante una pantalla táctil con ESP32 integrado.

Asimismo, documenta las actividades realizadas, las modificaciones efectuadas, las herramientas utilizadas y los avances obtenidos durante las diferentes etapas del proyecto.

### 📄 SEJK_BOM.csv

Este archivo corresponde a la lista de materiales (Bill of Materials – BOM) de la PCB V2.0.

Contiene información sobre los componentes y puntos de conexión contemplados en el diseño electrónico, incluyendo sus referencias, cantidades, valores y huellas asignadas mediante KiCad.

Esta información facilita la identificación de los elementos necesarios para la fabricación y el ensamblaje de la placa de circuito impreso.

---

## 5. Herramientas utilizadas

| Herramienta | Aplicación |
|---|---|
| MIT App Inventor | Desarrollo de la aplicación informática. |
| Arduino IDE | Programación del microcontrolador ESP32. |
| KiCad | Diseño de esquemas eléctricos y PCB. |
| Visor Gerber | Verificación de los archivos de fabricación. |
| GitHub | Almacenamiento, documentación y control de versiones. |
| ESP32 | Procesamiento y control del dispositivo electrónico. |

---

## 6. Conclusión

El desarrollo de S.E.J.K. permitió integrar conocimientos de programación, electrónica, diseño de circuitos impresos y técnicas de aprendizaje en una propuesta tecnológica orientada a contribuir al Objetivo de Desarrollo Sostenible 4: Educación de calidad.

La organización de este repositorio permite consultar la evolución del proyecto, acceder a sus diferentes versiones y disponer de los recursos técnicos y documentales necesarios para comprender y reproducir las implementaciones desarrolladas.

Con la publicación de los códigos, configuraciones, diseños electrónicos, archivos de fabricación, diagramas y documentos académicos, se da por finalizada la documentación del desarrollo de las versiones V1.0 y V2.0 del proyecto S.E.J.K.

**Gracias por consultar este repositorio.**

**S.E.J.K. – Sistema de Estudio Julick**  
**Universidad Nacional de Colombia – 2026**

