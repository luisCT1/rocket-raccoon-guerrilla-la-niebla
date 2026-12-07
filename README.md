# Guerrilla de La Niebla (1816)

Run and gun 2D, al estilo Metal Slug, ambientado en la Guerrilla de La Niebla. Rocket se cuela entre las tropas realistas para cortar un aviso, sabotear un patio y enfrentarse al capitán en el peñón.

Proyecto final de Informática II. C++17 y Qt (Widgets y Multimedia). La interfaz está hecha en código, sin archivos `.ui`.

Equipo 6: Luis Miguel Cohen Teherán y David Santiago Aguirre Mejía.

Tráiler: https://www.youtube.com/watch?v=nspRH9hWCIs

## Niveles

1. **Emboscada.** El convoy trae el aviso. Hay que volar las tres carretas disparando a sus barriles antes de que lleguen al punto de partida. Cada carreta va con un soldado y un jinete.
2. **Asalto.** Vista cenital. Hay que volar el polvorín, tumbar la bandera y callar el cañón en dos minutos. Al caer los tres, la misión queda cumplida. El cañón apunta, los barriles rojos estallan en cadena y la alarma llama refuerzos.
3. **El Peñón.** Duelo contra el capitán. Al entrar se elige fácil o difícil. Las losas suben y bajan. Al derrotarlo, la bandera queda en la cima.

En los tres niveles se recogen balas, granadas, furia y vida. La furia se llena al hacer daño.

## Controles

Vista lateral (niveles 1 y 3):

- A y D, o las flechas, caminan
- S, o flecha abajo, agacha
- W, o flecha arriba, salta
- Espacio dispara
- G lanza una granada
- Shift es el impulso
- F activa la furia
- Esc vuelve al menú

Vista cenital (nivel 2): W, A, S y D mueven, y el disparo y la granada salen hacia el cursor. El resto de teclas es igual.

## Físicas

Hay tres modelos, todos hijos de `ModeloFisico` y creados con memoria dinámica:

- **Parabólica.** Balas, granadas y proyectiles de cañón.
- **Oscilatoria.** El puente del primer nivel y las losas del peñón.
- **Circular.** El giro del capitán y la rotación de las torres de vigilancia.

## Compilar y ejecutar

Hace falta Qt 6 con MinGW. Desde la carpeta del proyecto:

```bat
qmake GuerrillaLaNiebla.pro
mingw32-make
```

El ejecutable queda en `bin\GuerrillaLaNiebla.exe`. Al compilar se genera al lado `bin\recursos.rcc` (imágenes y sonidos). El juego lo carga al arrancar, así que hay que dejarlo en esa misma carpeta.
