#ifndef JUEGO_H
#define JUEGO_H

#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <stdbool.h>

// Definir constantes
#define MSG_SIZE 250
#define MAX_CLIENTS 50

#define LIBRE -1
#define CONECTADO 1
#define USUARIO_INTRODUCIDO 2
#define LOGUEADO 3

// Definir struct necesarios
struct jugador
{
    int socket;
    int estado;
    char nombreUsuario[MSG_SIZE];
    int socketOponente;
    bool turno;
};
typedef struct jugador Jugador;

// Prototipo de todas las funciones
void inicializarArrayJugadores(Jugador *arrayJugadores);
bool comprobarNombreUsuario(char *nombreUsuario);
int buscarPosicionLibre(Jugador *arrayJugadores);

#endif