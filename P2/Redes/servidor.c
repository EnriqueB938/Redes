#include "juego.h"
/*
 * El servidor ofrece el servicio de un chat
 */

void manejador(int signum);
void salirCliente(int socket, fd_set *readfds, int *numClientes, int arrayClientes[], Jugador *arrayJugadores, Partida *arrayPartidas);

int main()
{

    /*----------------------------------------------------
        Descriptor del socket y buffer de datos
    -----------------------------------------------------*/
    int sd, new_sd;
    srand(time(NULL));
    struct sockaddr_in sockname, from;
    char buffer[MSG_SIZE];
    socklen_t from_len;
    fd_set readfds, auxfds;
    int salida;
    int arrayClientes[MAX_CLIENTS];
    int numClientes = 0;
    // contadores
    int i, j, k;
    int recibidos;
    char identificador[MSG_SIZE];
    int on, ret;

    // Variables para el juego
    char nombreUsuario[MSG_SIZE];
    char passIntroducida[MSG_SIZE];
    Jugador arrayJugadores[MAX_CLIENTS];
    Partida arrayPartidas[MAX_PARTIDAS];
    inicializarArrayJuego(arrayJugadores, arrayPartidas);

    /* --------------------------------------------------
        Se abre el socket
    ---------------------------------------------------*/
    sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1)
    {
        perror("No se puede abrir el socket cliente\n");
        exit(1);
    }

    // Activaremos una propiedad del socket para permitir· que otros
    // sockets puedan reutilizar cualquier puerto al que nos enlacemos.
    // Esto permite· en protocolos como el TCP, poder ejecutar un
    // mismo programa varias veces seguidas y enlazarlo siempre al
    // mismo puerto. De lo contrario habrÌa que esperar a que el puerto
    // quedase disponible (TIME_WAIT en el caso de TCP)
    on = 1;
    ret = setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

    sockname.sin_family = AF_INET;
    sockname.sin_port = htons(2000);
    sockname.sin_addr.s_addr = INADDR_ANY;

    if (bind(sd, (struct sockaddr *)&sockname, sizeof(sockname)) == -1)
    {
        perror("Error en la operación bind");
        exit(1);
    }

    /*---------------------------------------------------------------------
        Del las peticiones que vamos a aceptar sólo necesitamos el
        tamaño de su estructura, el resto de información (familia, puerto,
        ip), nos la proporcionará el método que recibe las peticiones.
    ----------------------------------------------------------------------*/
    from_len = sizeof(from);

    if (listen(sd, 1) == -1)
    {
        perror("Error en la operación de listen");
        exit(1);
    }

    // Inicializar los conjuntos fd_set
    FD_ZERO(&readfds);
    FD_ZERO(&auxfds);
    FD_SET(sd, &readfds);
    FD_SET(0, &readfds);

    // Capturamos la señal SIGINT (Ctrl+c)
    signal(SIGINT, manejador);

    /*-----------------------------------------------------------------------
        El servidor acepta una petición
    ------------------------------------------------------------------------ */
    while (1)
    {

        // Esperamos recibir mensajes de los clientes (nuevas conexiones o mensajes de los clientes ya conectados)

        auxfds = readfds;

        salida = select(FD_SETSIZE, &auxfds, NULL, NULL, NULL);

        if (salida > 0)
        {

            for (i = 0; i < FD_SETSIZE; i++)
            {

                // Buscamos el socket por el que se ha establecido la comunicación
                if (FD_ISSET(i, &auxfds))
                {

                    if (i == sd)
                    {

                        if ((new_sd = accept(sd, (struct sockaddr *)&from, &from_len)) == -1)
                        {
                            perror("Error aceptando peticiones");
                        }
                        else
                        {
                            /***********************************************************/
                            /*                  SE CONECTA UN CLIENTE NUEVO            */
                            /***********************************************************/
                            if (numClientes < MAX_CLIENTS)
                            {
                                int posicionJugador = buscarPosicionLibre(arrayJugadores);
                                Jugador jugadorNuevo;
                                jugadorNuevo.estado = CONECTADO;
                                jugadorNuevo.socket = new_sd;
                                arrayJugadores[posicionJugador] = jugadorNuevo;

                                arrayClientes[numClientes] = new_sd;
                                numClientes++;
                                FD_SET(new_sd, &readfds);

                                // Mensaje de bienvenida al cliente nuevo
                                strcpy(buffer, "Bienvenido al chat\n");
                                send(new_sd, buffer, sizeof(buffer), 0);

                                /*for (j = 0; j < (numClientes - 1); j++)
                                {

                                    bzero(buffer, sizeof(buffer));
                                    sprintf(buffer, "Nuevo Cliente conectado: %d\n", new_sd);
                                    send(arrayClientes[j], buffer, sizeof(buffer), 0);
                                }*/
                            }
                            else
                            {
                                bzero(buffer, sizeof(buffer));
                                strcpy(buffer, "Demasiados clientes conectados\n");
                                send(new_sd, buffer, sizeof(buffer), 0);
                                close(new_sd);
                            }
                        }
                    }
                    else if (i == 0)
                    {
                        /***********************************************************/
                        /* SE INTRODUCE UN MENSAJE DESDE TECLADO EN LA TERMINAL DEL SERVIDOR            */
                        /***********************************************************/
                        bzero(buffer, sizeof(buffer));
                        fgets(buffer, sizeof(buffer), stdin);

                        // Controlar si se ha introducido "SALIR", cerrando todos los sockets y finalmente saliendo del servidor. (implementar)
                        if (strcmp(buffer, "SALIR\n") == 0)
                        {

                            for (j = 0; j < numClientes; j++)
                            {
                                bzero(buffer, sizeof(buffer));
                                strcpy(buffer, "Desconexión servidor\n");
                                send(arrayClientes[j], buffer, sizeof(buffer), 0);
                                close(arrayClientes[j]);
                                FD_CLR(arrayClientes[j], &readfds);
                            }
                            close(sd);
                            exit(-1);
                        }
                    }
                    else
                    {
                        /***********************************************************/
                        /*                  SE RECIBE UN MENSAJE DE UN CLIENTE     */
                        /***********************************************************/
                        bzero(buffer, sizeof(buffer));
                        // Se guarda en buffer el mensaje recibido del cliente i
                        recibidos = recv(i, buffer, sizeof(buffer), 0);

                        if (recibidos > 0)
                        {

                            if (strcmp(buffer, "SALIR\n") == 0)
                            {

                                salirCliente(i, &readfds, &numClientes, arrayClientes, arrayJugadores, arrayPartidas);
                            }
                            else if (strncmp(buffer, "USUARIO ", 8) == 0)
                            {
                                // PAQUETE: USUARIO nombreUsuario
                                if (sscanf(buffer, "USUARIO %s", nombreUsuario) == 1)
                                {
                                    int posJugador = buscarJugador(arrayJugadores, i);

                                    if (posJugador != -1 && (arrayJugadores[posJugador].estado == CONECTADO || arrayJugadores[posJugador].estado == USUARIO_INTRODUCIDO))
                                    {
                                        if (comprobarNombreUsuario(nombreUsuario) == true)
                                        {
                                            if (UsuarioConectado(arrayJugadores, nombreUsuario)) 
                                            {
                                                bzero(buffer, sizeof(buffer));
                                                strcpy(buffer, "-Err. Este usuario ya tiene ha iniciado sesión, prueba con otro.\n");
                                                send(i, buffer, sizeof(buffer), 0);
                                            } 
                                            else 
                                            {
                                                bzero(buffer, sizeof(buffer));
                                                strcpy(buffer, "+Ok. Usuario válido, introduce la contraseña.");
                                                send(i, buffer, sizeof(buffer), 0);
                                                
                                                strcpy(arrayJugadores[posJugador].nombreUsuario, nombreUsuario);
                                                arrayJugadores[posJugador].estado = USUARIO_INTRODUCIDO;
                                            }
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. El usuario no existe.");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No puede enviar el paquete USUARIO en estos instantes.");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. El paquete USUARIO debe ir acompañado de un nombre de usuario.");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }
                            else if (strncmp(buffer, "PASSWORD ", 9) == 0)
                            {
                                // PAQUETE: PASSWORD contraseña
                                if (sscanf(buffer, "PASSWORD %s", passIntroducida) == 1)
                                {
                                    int posJugador = buscarJugador(arrayJugadores, i);
                                    if (arrayJugadores[posJugador].estado == USUARIO_INTRODUCIDO)
                                    {
                                        if (comprobarPassword(arrayJugadores[posJugador].nombreUsuario, passIntroducida) == true)
                                        {
                                            arrayJugadores[posJugador].estado = LOGUEADO;

                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "+Ok. Contraseña correcta.");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. Contraseña incorrecta.");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. El paquete PASSWORD debe de ir acompañado de una contraseña.");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }
                            else if (strncmp(buffer, "REGISTRO ", 9) == 0)
                            {
                                // PAQUETE: REGISTRO usuario contraseña
                                int posJugador = buscarJugador(arrayJugadores, i);

                                if (arrayJugadores[posJugador].estado == CONECTADO)
                                {
                                    char usuario[MSG_SIZE], password[MSG_SIZE];
                                    if (sscanf(buffer, "REGISTRO %s %s", usuario, password) == 2)
                                    {
                                        if (registrarUsuario(usuario, password) == true)
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "+Ok. Usuario registrado. \n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. El usuario no existe en la base de datos. \n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. El ahora mismo el paquete no pudo ser enviado. \n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                            }
                            
                            else if (strcmp(buffer, "INICIAR-PARTIDA\n") == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                            
                                if (posJugador != -1 && arrayJugadores[posJugador].estado == LOGUEADO)
                                {
                                    int posPartida = buscarPartidaLibre(arrayPartidas);
                                    if (posPartida != -1)
                                    {
                                        if (arrayPartidas[posPartida].estado == PARTIDA_LIBRE)
                                        {
                                            arrayPartidas[posPartida].estado = PARTIDA_JUGADOR_ESPERANDO;
                                            arrayPartidas[posPartida].posJugador1 = posJugador;
                                            arrayJugadores[posJugador].posPartida = posPartida; 
                                            
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "+Ok. Esperando otro jugador\n"); 
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                        else
                                        {
                                            arrayPartidas[posPartida].estado = PARTIDA_EN_JUEGO;
                                            arrayPartidas[posPartida].posJugador2 = posJugador;
                                            arrayJugadores[posJugador].posPartida = posPartida; 
                                            
                                            iniciarTablero(arrayPartidas, posPartida);
                                            
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "+Ok. Empieza la partida\n");
                                            
                                            int sockJ1 = arrayJugadores[arrayPartidas[posPartida].posJugador1].socket;
                                            int sockJ2 = arrayJugadores[arrayPartidas[posPartida].posJugador2].socket;
                                            
                                            send(sockJ1, buffer, sizeof(buffer), 0);
                                            send(sockJ2, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. Todas las partidas están ocupadas, prueba más tarde.\n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado para poder jugar.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }
                            else if(strcmp(buffer, "ESTADO\n") == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                                if(arrayJugadores[posJugador].estado = LOGUEADO)
                                {
                                    int posPartida = arrayJugadores[posJugador].posPartida;

                                    if(arrayPartidas[posPartida].estado == PARTIDA_EN_JUEGO)
                                    {
                                        int numJugador;
                                        if(arrayPartidas[posPartida].posJugador1 == posJugador)
                                        {
                                            numJugador = 1;
                                        }
                                        else
                                        {
                                            numJugador = 2;
                                        }

                                        bzero(buffer, sizeof(buffer));
                                        obtenerEstadoTablero(&arrayPartidas[posPartida], numJugador, buffer); 
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No estás en una partida en juego.\n"); 
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }

                            else if (strncmp(buffer, "PASAR", 5) == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                                if (posJugador != -1 && arrayJugadores[posJugador].estado == LOGUEADO)
                                {
                                    int posP = arrayJugadores[posJugador].posPartida;
                                    if (posP != -1 && arrayPartidas[posP].estado == PARTIDA_EN_JUEGO)
                                    {
                                        int numJugador;
                                        if(arrayPartidas[posP].posJugador1 == posJugador)
                                        {
                                            numJugador = 1;
                                        }
                                        else
                                        {
                                            numJugador = 2;
                                        }  

                                        if (arrayPartidas[posP].turno == numJugador)
                                        {
                                            cambiarTurno(&arrayPartidas[posP]);
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "+Ok. Has pasado tu turno.\n");
                                            send(i, buffer, sizeof(buffer), 0);
                                            evaluarFinPartida(&arrayPartidas[posP], arrayJugadores);
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. No es tu turno.\n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No estás en una partida activa.\n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }

                            else if (strncmp(buffer, "CONQUISTAR ", 11) == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                                if (posJugador != -1 && arrayJugadores[posJugador].estado == LOGUEADO)
                                {
                                    int posP = arrayJugadores[posJugador].posPartida;
                                    if (posP != -1 && arrayPartidas[posP].estado == PARTIDA_EN_JUEGO)
                                    {
                                        int numJugador;
                                        if(arrayPartidas[posP].posJugador1 == posJugador)
                                        {
                                            numJugador = 1;
                                        }
                                        else
                                        {
                                            numJugador = 2;
                                        } 

                                        if (arrayPartidas[posP].turno == numJugador)
                                        {
                                            char origen[10], destino[10];
                                            int unidades;
                                            int f1, c1, f2, c2;
                                            
                                            if (sscanf(buffer, "CONQUISTAR %s %s %d", origen, destino, &unidades) == 3)
                                            {
                                                if (unidades > 0) 
                                                {
                                                    if (traducirCoordenadas(origen, &f1, &c1) && traducirCoordenadas(destino, &f2, &c2))
                                                    {
                                                        if (arrayPartidas[posP].tablero[f1][c1].jugador == numJugador && arrayPartidas[posP].tablero[f2][c2].jugador == -1 && sonAdyacentes(f1, c1, f2, c2) && arrayPartidas[posP].tablero[f1][c1].soldados > unidades)    
                                                        {
                                                            arrayPartidas[posP].tablero[f1][c1].soldados -= unidades;
                                                            arrayPartidas[posP].tablero[f2][c2].jugador = numJugador;
                                                            arrayPartidas[posP].tablero[f2][c2].soldados = unidades;
                                                            
                                                            cambiarTurno(&arrayPartidas[posP]);
                                                            
                                                            bzero(buffer, sizeof(buffer));
                                                            sprintf(buffer, "+Ok. Territorio %s conquistado.\n", destino); 
                                                            send(i, buffer, sizeof(buffer), 0);
                                                            
                                                            evaluarFinPartida(&arrayPartidas[posP], arrayJugadores);
                                                        }
                                                        else
                                                        {
                                                            bzero(buffer, sizeof(buffer));
                                                            strcpy(buffer, "-Err. Condiciones de conquista no válidas.\n");
                                                            send(i, buffer, sizeof(buffer), 0);
                                                        }
                                                    }
                                                }
                                                else
                                                {
                                                    bzero(buffer, sizeof(buffer));
                                                    strcpy(buffer, "-Err. El número de unidades debe ser mayor que 0.\n");
                                                    send(i, buffer, sizeof(buffer), 0);
                                                }
                                            }
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. No es tu turno.\n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No estás en una partida activa.\n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }

                            else if (strncmp(buffer, "ATACAR ", 7) == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                                if (posJugador != -1 && arrayJugadores[posJugador].estado == LOGUEADO)
                                {
                                    int posP = arrayJugadores[posJugador].posPartida;
                                    if (posP != -1 && arrayPartidas[posP].estado == PARTIDA_EN_JUEGO)
                                    {
                                        int numJugador;
                                        int numEnemigo;
                                        if(arrayPartidas[posP].posJugador1 == posJugador)
                                        {
                                            numJugador = 1;
                                        }
                                        else
                                        {
                                            numJugador = 2;
                                        } 

                                        if(numJugador == 1)
                                        {
                                            numEnemigo = 2;
                                        }
                                        else
                                        {
                                            numEnemigo = 1;
                                        }

                                        if (arrayPartidas[posP].turno == numJugador)
                                        {
                                            char origen[10], destino[10];
                                            int unidades;
                                            int f1, c1, f2, c2;
                                            
                                            if (sscanf(buffer, "ATACAR %s %s %d", origen, destino, &unidades) == 3)
                                            {
                                                if (unidades > 0)
                                                {
                                                    if (traducirCoordenadas(origen, &f1, &c1) && traducirCoordenadas(destino, &f2, &c2))
                                                    {
                                                        if (arrayPartidas[posP].tablero[f1][c1].jugador == numJugador && arrayPartidas[posP].tablero[f2][c2].jugador == numEnemigo && sonAdyacentes(f1, c1, f2, c2) && arrayPartidas[posP].tablero[f1][c1].soldados > unidades)    
                                                        {
                                                            int defensores = arrayPartidas[posP].tablero[f2][c2].soldados;
                                                            arrayPartidas[posP].tablero[f1][c1].soldados -= unidades; 
                                                            
                                                            if (unidades > defensores)
                                                            {
                                                                arrayPartidas[posP].tablero[f2][c2].jugador = numJugador;
                                                                arrayPartidas[posP].tablero[f2][c2].soldados = unidades;
                                                                bzero(buffer, sizeof(buffer));
                                                                sprintf(buffer, "+Ok. Has conquistado el territorio %s.\n", destino); 
                                                            }
                                                            else if (unidades < defensores)
                                                            {
                                                                bzero(buffer, sizeof(buffer));
                                                                sprintf(buffer, "+Ok. Has perdido el ataque contra %s.\n", destino); 
                                                            }
                                                            else 
                                                            {
                                                                arrayPartidas[posP].tablero[f2][c2].jugador = -1;
                                                                arrayPartidas[posP].tablero[f2][c2].soldados = 0;
                                                                bzero(buffer, sizeof(buffer));
                                                                sprintf(buffer, "+Ok. Empate técnico. Se aniquilaron a ambas tropas y  %s queda NEUTRAL.\n", destino);
                                                            }
                                                            
                                                            send(i, buffer, sizeof(buffer), 0);
                                                            cambiarTurno(&arrayPartidas[posP]);
                                                            evaluarFinPartida(&arrayPartidas[posP], arrayJugadores);
                                                        }
                                                        else
                                                        {
                                                            bzero(buffer, sizeof(buffer));
                                                            strcpy(buffer, "-Err. Condiciones de ataque no válidas.\n");
                                                            send(i, buffer, sizeof(buffer), 0);
                                                        }
                                                    }
                                                }
                                                else
                                                {
                                                    bzero(buffer, sizeof(buffer));
                                                    strcpy(buffer, "-Err. El número de unidades debe ser mayor que 0.\n");
                                                    send(i, buffer, sizeof(buffer), 0);
                                                }
                                            }
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. No es tu turno.\n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No estás en una partida activa.\n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }

                            else if (strncmp(buffer, "REFORZAR ", 9) == 0)
                            {
                                int posJugador = buscarJugador(arrayJugadores, i);
                                if (posJugador != -1 && arrayJugadores[posJugador].estado == LOGUEADO)
                                {
                                    int posP = arrayJugadores[posJugador].posPartida;
                                    if (posP != -1 && arrayPartidas[posP].estado == PARTIDA_EN_JUEGO)
                                    {
                                        int numJugador;
                                        if(arrayPartidas[posP].posJugador1 == posJugador)
                                        {
                                            numJugador = 1;
                                        }
                                        else
                                        {
                                            numJugador = 2;
                                        }  

                                        if (arrayPartidas[posP].turno == numJugador)
                                        {
                                            char origen[10], destino[10];
                                            int unidades;
                                            int f1, c1, f2, c2;
                                            
                                            if (sscanf(buffer, "REFORZAR %s %s %d", origen, destino, &unidades) == 3)
                                            {
                                                if (unidades > 0)
                                                {
                                                    if (traducirCoordenadas(origen, &f1, &c1) && traducirCoordenadas(destino, &f2, &c2))
                                                    {
                                                        if (arrayPartidas[posP].tablero[f1][c1].jugador == numJugador && arrayPartidas[posP].tablero[f2][c2].jugador == numJugador && sonAdyacentes(f1, c1, f2, c2) && arrayPartidas[posP].tablero[f1][c1].soldados > unidades)    
                                                        {
                                                            arrayPartidas[posP].tablero[f1][c1].soldados -= unidades;
                                                            arrayPartidas[posP].tablero[f2][c2].soldados += unidades;
                                                            
                                                            cambiarTurno(&arrayPartidas[posP]);
                                                            
                                                            bzero(buffer, sizeof(buffer));
                                                            strcpy(buffer, "+Ok. Territorio reforzado.\n"); 
                                                            send(i, buffer, sizeof(buffer), 0);
                                                            
                                                            evaluarFinPartida(&arrayPartidas[posP], arrayJugadores);
                                                        }
                                                        else
                                                        {
                                                            bzero(buffer, sizeof(buffer));
                                                            strcpy(buffer, "-Err. Condiciones de refuerzo no válidas.\n");
                                                            send(i, buffer, sizeof(buffer), 0);
                                                        }
                                                    }
                                                }
                                                else
                                                {
                                                    bzero(buffer, sizeof(buffer));
                                                    strcpy(buffer, "-Err. El número de unidades debe ser mayor que 0.\n");
                                                    send(i, buffer, sizeof(buffer), 0);
                                                }
                                            }
                                        }
                                        else
                                        {
                                            bzero(buffer, sizeof(buffer));
                                            strcpy(buffer, "-Err. No es tu turno.\n");
                                            send(i, buffer, sizeof(buffer), 0);
                                        }
                                    }
                                    else
                                    {
                                        bzero(buffer, sizeof(buffer));
                                        strcpy(buffer, "-Err. No estás en una partida activa.\n");
                                        send(i, buffer, sizeof(buffer), 0);
                                    }
                                }
                                else
                                {
                                    bzero(buffer, sizeof(buffer));
                                    strcpy(buffer, "-Err. Debes estar logueado.\n");
                                    send(i, buffer, sizeof(buffer), 0);
                                }
                            }

                        if (recibidos == 0)
                        {
                            printf("El socket %d, ha introducido ctrl+c\n", i);
                            // Eliminar ese socket
                            salirCliente(i, &readfds, &numClientes, arrayClientes, arrayJugadores, arrayPartidas);
                        }
                    }
                }
            }
        }
        }

        close(sd);
        return 0;
    }   
}

void salirCliente(int socket, fd_set *readfds, int *numClientes, int arrayClientes[], Jugador *arrayJugadores, Partida *arrayPartidas)
{
    char buffer[250];
    int j;

    int posJugador = buscarJugador(arrayJugadores, socket);
    if (posJugador != -1) 
    {
        int posPartida = arrayJugadores[posJugador].posPartida;
        
        if (posPartida != -1) 
        {
            int rival = -1;
            if (arrayPartidas[posPartida].estado == PARTIDA_EN_JUEGO) 
            {
                if(arrayPartidas[posPartida].posJugador1 == posJugador) 
                {
                rival = arrayPartidas[posPartida].posJugador2;
                }
                else
                {
                rival = arrayPartidas[posPartida].posJugador1;
                }
            }

            if (rival != -1) 
            {
                bzero(buffer, sizeof(buffer));
                strcpy(buffer, "+Ok. Tu oponente ha terminado o se ha salido de la partida.\n");
                send(arrayJugadores[rival].socket, buffer, sizeof(buffer), 0);
                
                arrayJugadores[rival].posPartida = -1;
            }
            inicializarPartida(arrayPartidas, posPartida);
        }

        arrayJugadores[posJugador].estado = LIBRE;
        arrayJugadores[posJugador].socket = -1;
        arrayJugadores[posJugador].posPartida = -1;
    }

    close(socket);
    FD_CLR(socket, readfds);

    // Re-estructurar el array de clientes
    for (j = 0; j < (*numClientes) - 1; j++)
        if (arrayClientes[j] == socket) break;
    for (; j < (*numClientes) - 1; j++)
        arrayClientes[j] = arrayClientes[j + 1];

    (*numClientes)--;
}

void manejador(int signum)
{
    printf("\nSe ha recibido la señal sigint\n");
    signal(SIGINT, manejador);
}
