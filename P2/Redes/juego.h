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
#define MAX_CLIENTS 10
#define MAX_PARTIDAS 4
#define MAX_TURNOS 10

#define LIBRE -1
#define CONECTADO 1
#define USUARIO_INTRODUCIDO 2
#define LOGUEADO 3

#define PARTIDA_LIBRE 0
#define PARTIDA_JUGADOR_ESPERANDO 1
#define PARTIDA_EN_JUEGO 2

// Definir struct necesarios
struct jugador
{
    int socket;
    int estado;
    char nombreUsuario[MSG_SIZE];
    int posPartida;
};

typedef struct jugador Jugador;

// Defino el struct para la partida
struct territorio
{
    int jugador;
    int soldados;
};

typedef struct territorio Territorio;

struct partida
{
    int estado; // LIBRE, SOLO HAY UN JUGADOR, HAY 2 JUGADORES JUGANDO
    int posJugador1;
    int posJugador2;
    int turno; // Posición del jugador que tiene el turno
    int soldados1;
    int soldados2;
    Territorio tablero[5][5];
    int contadorTurno;
};

typedef struct partida Partida;

// Prototipo de todas las funciones
void inicializarArrayJuego(Jugador *arrayJugadores, Partida *arrayPartidas);
bool comprobarNombreUsuario(char *nombreUsuario);
int buscarPosicionLibre(Jugador *arrayJugadores);
void inicializarPartida(Partida *arrayPartidas, int numPartida);
bool registrarUsuario(char *usuario, char *password);
int buscarJugador(Jugador *arrayJugadores, int socket);
bool comprobarPassword(char *nombreUsuario, char *password);
void iniciarTablero(Partida *arrayPartidas, int posPartida);
void obtenerEstadoTablero(Partida *partida, int numJugador, char *buffer);
int buscarPartidaLibre(Partida *arrayPartidas);
bool traducirCoordenadas(char *territorio, int *fila, int *columna);
bool sonAdyacentes(int f1, int c1, int f2, int c2);
void cambiarTurno(Partida *partida);
bool UsuarioConectado(Jugador *arrayJugadores, char *nombreUsuario);


#endif