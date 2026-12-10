# Operación Punto de Préstamo
**Universidad Rafael Urdaneta · Programación 2 · Ing. Victor Kneider**

El laboratorio presta equipos a tres zonas. El programa funciona, pero guarda códigos, zonas, estados y contadores en arreglos globales paralelos. Tu equipo debe reorganizarlo para que cada objeto controle su estado y el programa se pueda compilar por módulos.

**En parejas o equipos de hasta cuatro · 100 minutos para hasta seis equipos · 20 puntos**

## Alcance del rescate

El monolito de 527 líneas incluye préstamos, mantenimiento, traslados, consultas, reportes e historial. Localicen y refactoricen los comandos de la tarjeta: `prestar`, `devolver`, `disponibles`, `prestamos`, `mantenimiento`, `habilitar`, `trasladar` y `fin`. El programa entregado debe conservar las salidas de esos comandos. Los reportes, el historial y las consultas de catálogo quedan como extensión opcional. Incluyan en el mapa una dependencia que encontraron entre el núcleo y alguna operación opcional.

## Roles del equipo

| Rol | Responsabilidad | Evidencia |
|---|---|---|
| Arquitectura e integración | Define los módulos y sus interfaces. Integra Equipo, Inventario y consola. | Mapa breve de módulos y comando de compilación. |
| Modelado POO | Encapsula el estado del equipo y valida los préstamos y las devoluciones. | Método que rechaza el segundo préstamo sin incrementar el contador. |
| Auditoría de calidad | Ejecuta la tarjeta desde cero en ambas versiones y compara sus salidas. | Salidas antes y después y primera diferencia, si aparece. |
| Documentación | Registra las decisiones del equipo, sus responsables y el uso de IA. | Hoja de respuestas con roles y evidencias. |

En equipos de cuatro, asignen un rol por persona. En tríos, combinen auditoría y documentación. En parejas, una persona asume arquitectura e integración más documentación, y la otra modelado POO más auditoría.

Los roles asignan responsabilidades. Todos pueden colaborar en el código y cada integrante debe poder explicar el flujo completo en la defensa.

## Misión 1 · Levanta la línea base

Compila el programa con `g++ -std=c++17 monolito.cpp -o original`. Al ejecutarlo, introduce los comandos de tu tarjeta en orden, empezando desde un proceso nuevo. Registra todas las salidas. También puedes usar redirección de entrada si tu terminal la admite.

El inventario inicia disponible y con cero préstamos por equipo. Cada préstamo aceptado incrementa su contador. Una devolución vuelve a dejarlo disponible. Un código inexistente se rechaza en ambas operaciones y devuelve -1 al consultar su contador. Consultar una zona inexistente devuelve 0.

Un equipo disponible puede entrar en mantenimiento. Mientras esté en ese estado, no cuenta como disponible y rechaza préstamos y traslados. Habilitarlo lo vuelve a dejar disponible. Solo se puede trasladar un equipo disponible a una zona válida y distinta. Trasladarlo conserva su contador de préstamos.

## Misión 2 · Encapsula un equipo

Crea una clase que agrupe código, zona, estado y contador de cada equipo de laboratorio. Inicializa el objeto mediante un constructor. Sus atributos deben ser privados y sus métodos de préstamo, devolución, mantenimiento, habilitación y traslado deben proteger las transiciones descritas en la misión 1. Conserva la salida del programa.

Comprueba que un segundo préstamo consecutivo se rechaza y que el contador conserva el valor 1. Escribe en la hoja qué método protege esa regla.

## Misión 3 · Divide las responsabilidades

Crea una segunda clase que posea la colección de equipos, resuelva búsqueda y consultas y valide las zonas de destino. Usa un arreglo de objetos o una colección que conozcas. Elimina los arreglos paralelos y el estado global mutable. Deja en `main.cpp` la construcción inicial del inventario y la entrada y salida. Las clases deben poder usarse sin pedir datos por consola ni imprimir resultados.

Entrega dos pares de archivos `.h` y `.cpp`, uno por clase, y `main.cpp`. Protege cada cabecera con guardas de inclusión o `#pragma once`. Compila indicando los tres archivos fuente. Ejemplo, si llamaste a tus clases Equipo e Inventario:

```sh
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp Equipo.cpp Inventario.cpp -o rescate
```

Ejecuta de nuevo la tarjeta completa y compara línea por línea. Reporta qué archivo cambiarías para añadir una opción de consola que muestre los préstamos de un equipo usando la consulta existente, y qué archivo cambiarías para que una devolución reinicie el contador.

## Entrega y defensa

Entrega los cinco archivos y una hoja breve con el número de tarjeta, integrantes y roles, salidas antes y después, la regla protegida y las respuestas sobre qué archivos tocarías. Si usaste IA, indica herramienta, para qué y cómo verificaste su aporte. El taller puede completarse sin IA.

Al minuto 70 se cierra la entrega. En la defensa de cuatro minutos, el equipo ejecuta su caso y cada integrante explica, en el orden sorteado, cómo el código protege una regla de POO y en qué módulo la ubica. El facilitador puede pedir una prueba corta adicional. La entrega aporta 10 puntos grupales y la defensa aporta 10 puntos individuales.
