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

void inicializarArrayJugadores(Jugador *arrayJugadores)
{
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        arrayJugadores[i].estado = LIBRE;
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