/*
 * Huvudprogram för Smart Sensor Node
 *
 * Detta program simulerar en smart sensornod som:
 * - Genererar sensordata (temperatur, fuktighet, etc.)
 * - Konverterar data till JSON-format
 * - Skickar data via TCP-koppling till en server
 * - Tar emot och hanterar serversvaret
 *
 * Använder pekare, dynamisk minnesallokering och funktionspekare
 * för att demonstrera avancerade C-koncept.
 */

#include "SensorData.h"
#include "TCPConnection.h"
#include <stdio.h>
#include <stdlib.h>

/* Standardvärden för serverkoppling */
#define DEFAULT_HOST "httpbin.org"  /* Testserver som ekar tillbaka HTTP-förfrågningar */
#define DEFAULT_PORT 80              /* Standard HTTP-port */

/*
 * Huvudfunktion - programmets startpunkt
 *
 * Parametrar:
 *   _Argc - Antal kommandoradsargument
 *   _Argv - Array av kommandoradsargument som strängar
 *
 * Returnerar:
 *   EXIT_SUCCESS (0) vid framgång
 *   EXIT_FAILURE (1) vid fel
 */
int main(int _Argc, char* _Argv[])
{
    /* Variabeldeklarationer */
    TCPConnection conn;                     /* TCP-kopplingsobjekt */
    SensorData data;                        /* Struktur för sensordata */
    char responseBuffer[BUFFER_SIZE];       /* Buffer för serversvaret */
    char* jsonData = NULL;                  /* Pekare till JSON-sträng (dynamiskt allokerad) */
    char** parsedArgs = NULL;               /* Pekare-till-pekare för kommandoradsargument */
    int argCount = 0;                       /* Antal parsade argument */
    const char* hostname = DEFAULT_HOST;    /* Serveradress (kan ändras via argument) */
    int port = DEFAULT_PORT;                /* Serverport (kan ändras via argument) */
    ResponseHandler handler;                /* Funktionspekare för svarshantering */

    /* Skriv ut programtitel */
    printf("Smart Sensor Node\n\n");

    /*
     * Steg 1: Parsa kommandoradsargument
     *
     * Använder pekare-till-pekare (char**) för att hantera argumenten.
     * Funktionen Arguments_Parse allokerar minne dynamiskt för argumenten.
     * Om användaren anger hostname/port som argument används de, annars
     * används standardvärdena.
     */
    parsedArgs = Arguments_Parse(_Argc, _Argv, &argCount);
    if (argCount > 1) hostname = parsedArgs[1];  /* Använd custom hostname om angiven */
    if (argCount > 2) port = atoi(parsedArgs[2]); /* Använd custom port om angiven */

    /*
     * Steg 2: Generera simulerad sensordata
     *
     * Skapar slumpmässiga värden för temperatur, fuktighet, etc.
     * Funktionen tar en pekare till SensorData-strukturen som modifieras.
     * Returnerar -1 vid fel (t.ex. om slumptalsgeneratorn misslyckas).
     */
    if (SensorData_Generate(&data) < 0) {
        Arguments_Free(parsedArgs, argCount);  /* Städa upp innan vi avslutar */
        return EXIT_FAILURE;
    }

    /*
     * Steg 3: Konvertera sensordata till JSON-format
     *
     * Skapar en JSON-sträng som kan skickas till servern.
     * Minnet för JSON-strängen allokeras dynamiskt med malloc()
     * och måste frigöras senare med free().
     */
    jsonData = SensorData_ToJson(&data);
    if (!jsonData) {
        Arguments_Free(parsedArgs, argCount);
        return EXIT_FAILURE;
    }

    /* Visa den genererade JSON-datan för användaren */
    printf("JSON: %s\n\n", jsonData);

    /*
     * Steg 4: Upprätta TCP-koppling till servern
     *
     * Först initierar vi kopplingsobjektet med server och port,
     * sedan etablerar vi själva TCP-kopplingen.
     * Använder && för att båda stegen måste lyckas.
     */
    if (TCPConnection_Initiate(&conn, hostname, port) < 0 ||
        TCPConnection_Connect(&conn) < 0) {
        free(jsonData);  /* Frigör JSON-data */
        Arguments_Free(parsedArgs, argCount);
        return EXIT_FAILURE;
    }

    /*
     * Steg 5: Skicka HTTP POST-förfrågan med JSON-data
     *
     * Skapar en komplett HTTP POST-förfrågan med headers och body,
     * och skickar den över TCP-kopplingen till servern.
     */
    if (TCPConnection_SendHttpPost(&conn, jsonData) < 0) {
        TCPConnection_Dispose(&conn);  /* Stäng kopplingen */
        free(jsonData);
        Arguments_Free(parsedArgs, argCount);
        return EXIT_FAILURE;
    }

    /*
     * Steg 6: Ta emot serversvaret
     *
     * Läser HTTP-svaret från servern och lagrar det i bufferten.
     * Returnerar antalet mottagna bytes, eller -1 vid fel.
     */
    int bytes = TCPConnection_ReceiveResponse(&conn, responseBuffer, BUFFER_SIZE);
    if (bytes < 0) {
        TCPConnection_Dispose(&conn);
        free(jsonData);
        Arguments_Free(parsedArgs, argCount);
        return EXIT_FAILURE;
    }

    /*
     * Steg 7: Bearbeta serversvaret med olika handlers
     *
     * Demonstrerar användning av funktionspekare genom att använda
     * olika hanterarfunktioner för samma data:
     * 1. ResponseHandler_Print - Skriver ut svaret till konsolen
     * 2. ResponseHandler_Log - Sparar svaret till en loggfil
     *
     * Detta visar hur funktionspekare kan användas för flexibel
     * kod där beteendet kan ändras vid körning.
     */
    handler = ResponseHandler_Print;
    TCPConnection_ProcessResponse(responseBuffer, bytes, handler);

    handler = ResponseHandler_Log;
    TCPConnection_ProcessResponse(responseBuffer, bytes, handler);

    /*
     * Steg 8: Städa upp och frigör alla resurser
     *
     * Det är viktigt att frigöra allt dynamiskt allokerat minne
     * och stänga alla öppna kopplingar för att undvika minnesläckor.
     */
    TCPConnection_Dispose(&conn);          /* Stäng TCP-kopplingen */
    free(jsonData);                        /* Frigör JSON-strängen */
    Arguments_Free(parsedArgs, argCount);  /* Frigör argument-arrayen */

    printf("\nCompleted successfully\n");

    return EXIT_SUCCESS;  /* Indikerar att programmet avslutades utan fel */
}
