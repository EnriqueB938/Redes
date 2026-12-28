# Redes: juego de conquista por turnos

Juego de estrategia para dos personas que se juega por la red desde la terminal. Un servidor en C atiende a los jugadores, los empareja y aplica las reglas. Es una práctica de la asignatura de Redes, programada con sockets TCP.

- Hasta **10 jugadores** conectados y **4 partidas** a la vez.
- Registro e inicio de sesión con usuario y contraseña.
- Un solo proceso atiende todas las conexiones con `select()`, sin hilos.
- Si alguien se desconecta en mitad de una partida, el servidor avisa a su rival.

## Cómo se juega

El tablero tiene 5 × 5 territorios, de `A1` a `E5`. Cada jugador empieza en uno, elegido al azar, con 30 soldados. En cada turno se hace una sola acción, siempre entre territorios vecinos en horizontal o vertical.

| Acción | Efecto |
| :-- | :-- |
| `CONQUISTAR` | Ocupa un territorio vacío |
| `ATACAR` | Ataca un territorio rival. Gana quien tenga más soldados; con empate, queda vacío |
| `REFORZAR` | Mueve soldados entre dos territorios propios |
| `PASAR` | Cede el turno |

Siempre hay que dejar al menos un soldado en el territorio de origen.

La partida acaba cuando alguien se queda sin territorios o tras 10 rondas. Gana quien tenga más territorios y, si empatan, más soldados.

### Ejemplo de turno

El jugador 1 ve sus soldados, pero no cuántos tiene el rival (`J2`):

```text
CONQUISTAR D5 E5 10
+Ok. Territorio E5 conquistado.

ESTADO
+Ok.
   1    2    3    4    5
A [  ] [  ] [  ] [  ] [  ]
B [  ] [  ] [  ] [  ] [  ]
C [  ] [  ] [J2] [  ] [  ]
D [  ] [  ] [  ] [  ] [20]
E [  ] [  ] [  ] [  ] [10]
```

## Probarlo

Necesitas Linux y `gcc`. Compila el servidor y el cliente:

```bash
cd P2/Redes
```

```bash
gcc servidor.c juego.c -o servidor
```

```bash
gcc cliente.c -o cliente
```

Arranca el servidor en una terminal:

```bash
./servidor
```

Abre otras dos terminales en la misma carpeta, una por jugador, y ejecuta en cada una:

```bash
./cliente
```

El cliente se conecta al puerto 2000 del propio equipo. Para jugar desde otro, cambia la dirección `127.0.0.1` en `cliente.c`.

## Mensajes del protocolo

El cliente envía órdenes de texto. El servidor contesta con `+Ok.` o `-Err.` y una explicación.

| Mensaje | Uso |
| :-- | :-- |
| `REGISTRO usuario contraseña` | Crear una cuenta |
| `USUARIO nombre` | Primer paso para entrar |
| `PASSWORD contraseña` | Segundo paso para entrar |
| `INICIAR-PARTIDA` | Buscar rival o esperar a que llegue uno |
| `ESTADO` | Ver el tablero |
| `CONQUISTAR origen destino soldados` | Ocupar un territorio vacío |
| `ATACAR origen destino soldados` | Atacar un territorio rival |
| `REFORZAR origen destino soldados` | Mover soldados propios |
| `PASAR` | Ceder el turno |
| `SALIR` | Desconectarse |

Cada conexión avanza por estos estados, y el servidor rechaza lo que no corresponde al actual:

```mermaid
stateDiagram-v2
    [*] --> Conectado
    Conectado --> Usuario: USUARIO
    Usuario --> Identificado: PASSWORD
    Identificado --> Esperando: INICIAR-PARTIDA
    Esperando --> Jugando: llega un rival
    Identificado --> Jugando: ya había alguien esperando
    Jugando --> Identificado: fin de la partida
```

## Organización

| Ruta | Contenido |
| :-- | :-- |
| `P2/Redes/servidor.c` | Conexiones y tratamiento de cada mensaje |
| `P2/Redes/juego.c` y `juego.h` | Usuarios, tablero, turnos y final de la partida |
| `P2/Redes/cliente.c` | Cliente de terminal |
| `P2/Redes/usuarios.txt` | Cuentas registradas |
| `P1/Redes` | Primera versión, incompleta: no compila |
| `Ejemplo Chat TCP-20220929` | Chat de ejemplo que sirvió de punto de partida |

## Limitaciones

Es una práctica pensada para una red de pruebas: las contraseñas se guardan y viajan sin cifrar.

## Autor

[Enrique Báez Galeras](https://github.com/EnriqueB938)
