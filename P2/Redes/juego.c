#include "juego.h"

bool comprobarNombreUsuario(char *nombreUsuario)
{
    FILE *fich = fopen("usuarios.txt", "r");
    if (fich == NULL)
    {
        printf("Error al abrir la base de datos.\n");
        return false;
    }

    char usuario[MSG_SIZE], pass[MSG_SIZE];
    while (fscanf(fich, "%s %s", usuario, pass) == 2)
    {
        if (strcmp(usuario, nombreUsuario) == 0)
        {
            fclose(fich);
            return true;
        }
    }

    fclose(fich);
    return false;
}

bool comprobarPassword(char *nombreUsuario, char *password)
{
    FILE *fich = fopen("usuarios.txt", "r");
    if (fich == NULL)
    {
        printf("Error al abrir la base de datos.\n");
        return false;
    }

    char usuario[MSG_SIZE], pass[MSG_SIZE];
    while (fscanf(fich, "%s %s", usuario, pass) == 2)
    {
        if (strcmp(usuario, nombreUsuario) == 0 && strcmp(pass, password) == 0)
        {
            fclose(fich);
            return true;
        }
    }

    fclose(fich);
    return false;
}

void inicializarArrayJuego(Jugador *arrayJugadores, Partida *arrayPartidas)
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        arrayJugadores[i].estado = LIBRE;
    }

    for (int i = 0; i < MAX_PARTIDAS; i++)
    {
        inicializarPartida(arrayPartidas, i);
    }
}

void inicializarPartida(Partida *arrayPartidas, int numPartida)
{
    arrayPartidas[numPartida].estado = PARTIDA_LIBRE;
    arrayPartidas[numPartida].posJugador1 = -1;
    arrayPartidas[numPartida].posJugador2 = -1;
    arrayPartidas[numPartida].soldados1 = 30;
    arrayPartidas[numPartida].soldados2 = 30;
    arrayPartidas[numPartida].turno = -1;
    arrayPartidas[numPartida].contadorTurno = 0;

    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            arrayPartidas[numPartida].tablero[i][j].jugador = -1;
            arrayPartidas[numPartida].tablero[i][j].soldados = -1;
        }
    }
}

int buscarPosicionLibre(Jugador *arrayJugadores)
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (arrayJugadores[i].estado == LIBRE)
        {
            return i;
        }
    }
    return -1;
}

bool registrarUsuario(char *usuario, char *password)
{
    if (comprobarNombreUsuario(usuario) == true)
    {
        return false;
    }

    FILE *fich = fopen("usuarios.txt", "a");
    if (fich == NULL)
    {
        return false;
    }

    fprintf(fich, "%s %s\n", usuario, password);
    fclose(fich);
    return true;
}

int buscarPartida(Jugador *arrayJugadores, Partida *arrayPartidas, int posJugadorBuscaPartida)
{
    int posPartida = -1;
    for (int i = 0; i < MAX_PARTIDAS; i++)
    {
        if (arrayPartidas[i].estado == PARTIDA_JUGADOR_ESPERANDO)
        {
            posPartida = i;
            break;
        }
    }

    if (posPartida == -1)
    {
        for (int i = 0; i < MAX_PARTIDAS; i++)
        {
            if (arrayPartidas[i].estado == PARTIDA_LIBRE)
            {
                posPartida = i;
                break;
            }
        }
    }

    if (posPartida == -1)
    {
        return -1;
    }

    if (arrayPartidas[posPartida].estado == PARTIDA_LIBRE)
    {
        arrayPartidas[posPartida].posJugador1 = posJugadorBuscaPartida;
        arrayPartidas[posPartida].turno = posJugadorBuscaPartida;
        arrayPartidas[posPartida].estado = PARTIDA_JUGADOR_ESPERANDO;
    }
    else
    {
        arrayPartidas[posPartida].posJugador2 = posJugadorBuscaPartida;
        arrayPartidas[posPartida].estado = PARTIDA_EN_JUEGO;
    }

    return posPartida;
}

int buscarJugador(Jugador *arrayJugadores, int socket)
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (arrayJugadores[i].estado != LIBRE && arrayJugadores[i].socket == socket)
        {
            return i;
        }
    }
    return -1;
}

void iniciarTablero(Partida *arrayPartidas, int posPartida) 
{
    int f1, c1, f2, c2;
    int distancia;
    f1 = rand() % 5; 
    c1 = rand() % 5;
    
    do 
    {
        f2 = rand() % 5; 
        c2 = rand() % 5;
        distancia = abs(f1 - f2) + abs(c1 - c2);
    } while (distancia <= 2); 

    arrayPartidas[posPartida].tablero[f1][c1].jugador = 1;
    arrayPartidas[posPartida].tablero[f1][c1].soldados = 30;

    arrayPartidas[posPartida].tablero[f2][c2].jugador = 2;
    arrayPartidas[posPartida].tablero[f2][c2].soldados = 30;
    
    arrayPartidas[posPartida].turno = 1;
}


void obtenerEstadoTablero(Partida *partida, int numJugador, char *buffer) 
{
    strcpy(buffer, "+Ok.\n   1    2    3    4    5\n");
    char temp[50];
    
    for (int i = 0; i < 5; i++) {
        sprintf(temp, "%c ", 'A' + i);
        strcat(buffer, temp);
        for (int j = 0; j < 5; j++) {
            int prop = partida->tablero[i][j].jugador;
            int sold = partida->tablero[i][j].soldados;

            if (prop == -1) 
            {
                strcat(buffer, "[  ] "); 
            } 
            else if (prop == numJugador) 
            {
                sprintf(temp, "[%02d] ", sold); 
                strcat(buffer, temp);
            } 
            else 
            {
                sprintf(temp, "[J%d] ", prop); 
                strcat(buffer, temp);
            }
        }
        strcat(buffer, "\n");
    }
}

int buscarPartidaLibre(Partida *arrayPartidas)
{
    for (int i = 0; i < MAX_PARTIDAS; i++)
    {
        if (arrayPartidas[i].estado == PARTIDA_JUGADOR_ESPERANDO)
        {
            return i;
        }
    }
    
    for (int i = 0; i < MAX_PARTIDAS; i++)
    {
        if (arrayPartidas[i].estado == PARTIDA_LIBRE)
        {
            return i;
        }
    }
    
    return -1; 
}

bool traducirCoordenadas(char *territorio, int *fila, int *columna) 
{
    if (strlen(territorio) < 2) return false;
    
    *fila = territorio[0] - 'A';
    *columna = territorio[1] - '1';
    
    if (*fila >= 0 && *fila < 5 && *columna >= 0 && *columna < 5) 
    {
        return true;
    }
    return false;
}

bool sonAdyacentes(int f1, int c1, int f2, int c2) 
{
    int difFilas = abs(f1 - f2);
    int difCols = abs(c1 - c2);
    return (difFilas == 1 && difCols == 0) || (difFilas == 0 && difCols == 1);
}

void cambiarTurno(Partida *partida) 
{
    if (partida->turno == 1) 
    {
        partida->turno = 2;
    } 
    else 
    {
        partida->turno = 1;
        partida->contadorTurno++;
    }
}

bool UsuarioConectado(Jugador *arrayJugadores, char *nombreUsuario) 
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (arrayJugadores[i].estado == LOGUEADO || arrayJugadores[i].estado == USUARIO_INTRODUCIDO) 
        {
            if (strcmp(arrayJugadores[i].nombreUsuario, nombreUsuario) == 0) 
            {
                return true;
            }
        }
    }
    return false;
}

void evaluarFinPartida(Partida *partida, Jugador *arrayJugadores) 
{
    int terr1 = 0, terr2 = 0, sold1 = 0, sold2 = 0;
    for (int i = 0; i < 5; i++) 
    {
        for (int j = 0; j < 5; j++) 
        {
            if (partida->tablero[i][j].jugador == 1) 
            {
                terr1++;
                sold1 += partida->tablero[i][j].soldados;
            } 
            else if (partida->tablero[i][j].jugador == 2) 
            {
                terr2++;
                sold2 += partida->tablero[i][j].soldados;
            }
        }
    }
    if (terr1 == 0 || terr2 == 0 || partida->contadorTurno >= MAX_TURNOS) 
    {
        char msj[MSG_SIZE];
        bzero(msj, sizeof(msj));

        if (terr1 > terr2 || (terr1 == terr2 && sold1 > sold2)) 
        {
            sprintf(msj, "+Ok. FIN DE PARTIDA. Ha ganado el Jugador 1 (%d vs %d territorios).\n", terr1, terr2);
        } 
        else if (terr2 > terr1 || (terr1 == terr2 && sold2 > sold1)) 
        {
            sprintf(msj, "+Ok. FIN DE PARTIDA. Ha ganado el Jugador 2 (%d vs %d territorios).\n", terr2, terr1);
        } 
        else 
        {
            sprintf(msj, "+Ok. FIN DE PARTIDA. Empate total.\n");
        }
        
        int sock1 = arrayJugadores[partida->posJugador1].socket;
        int sock2 = arrayJugadores[partida->posJugador2].socket;

        send(sock1, msj, sizeof(msj), 0);
        send(sock2, msj, sizeof(msj), 0);
        arrayJugadores[partida->posJugador1].posPartida = -1;
        arrayJugadores[partida->posJugador2].posPartida = -1;
        partida->estado = PARTIDA_LIBRE;
    }
}