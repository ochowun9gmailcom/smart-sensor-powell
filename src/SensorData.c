/*
 * SensorData.c - Kod av sensordata-hantering
 *
 * Denna fil innehåller alla funktioner för att:
 * - Generera simulerad sensordata
 * - Konvertera data till JSON-format
 * - Hantera HTTP-svar med olika metoder
 * - Parsa kommandoradsargument
 *
 * Implementerar funktionerna som deklareras i SensorData.h och SensorNode.h
 */

#include "SensorData.h"
#include <stdio.h>
#include <stdlib.h>      /* För malloc(), free(), rand(), RAND_MAX */
#include <string.h>      /* För strftime() */
#include <time.h>        /* För time(), gmtime(), struct tm */

/*
 * SensorData_GenerateUuid - Genererar ett pseudo-UUID
 *
 * Skapar en UUID-liknande sträng med slumptal. Detta är en enkel
 * implementation som är tillräcklig för enkelt exempeling och testning.
 *
 * OBS: För produktionssystem bör ett riktigt UUID-bibliotek användas
 * (t.ex. libuuid) för att garantera unikhet enligt RFC 4122.
 *
 * Format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
 * Exempel: "a3f4b2c1-5e6d-4a3b-9c8d-1234567890ab"
 */
void SensorData_GenerateUuid(char* _Buffer)
{
    /*
     * Generera UUID med sprintf och slumptal
     *
     * Använder hexadecimala format-specifikare:
     * %08x = 8 hex-siffror (32 bitar)
     * %04x = 4 hex-siffror (16 bitar)
     * %012x = 12 hex-siffror (48 bitar)
     *
     * rand() & 0xFFFFFFFF maskerar till rätt antal bitar
     */
    sprintf(_Buffer, "%08x-%04x-%04x-%04x-%012x",
            rand() & 0xFFFFFFFF,  /* 8 hex-siffror */
            rand() & 0xFFFF,      /* 4 hex-siffror */
            rand() & 0xFFFF,      /* 4 hex-siffror */
            rand() & 0xFFFF,      /* 4 hex-siffror */
            rand() & 0xFFFFFFFF); /* 12 hex-siffror (använder bara 8 siffror av rand()) */
}

/*
 * SensorData_Generate - Genererar simulerad sensordata
 *
 * Skapar realistisk testdata för en inomhustemperatursensor:
 * - Genererar ett unikt device ID (UUID)
 * - Sätter nuvarande tidsstämpel
 * - Simulerar temperaturavläsning mellan 18-28°C
 *
 * Används för att testa systemet utan riktig hårdvara.
 */
int SensorData_Generate(SensorData* _Data)
{
    /* Validera parameter - kontrollera alltid pekare innan användning! */
    if (!_Data) {
        fprintf(stderr, "Error: NULL pointer passed to SensorData_Generate\n");
        return -1;
    }

    /* Generera ett unikt UUID för denna sensor/avläsning */
    SensorData_GenerateUuid(_Data->deviceId);

    /* Hämta nuvarande tid som UNIX timestamp (sekunder sedan 1970-01-01) */
    _Data->timestamp = time(NULL);

    /*
     * Simulera temperaturavläsning i realistiskt intervall för inomhusmiljö
     *
     * Formel: 18.0 + (slumptal mellan 0-1) * 10.0
     * Resultat: Temperatur mellan 18.0°C och 28.0°C
     *
     * rand() / RAND_MAX ger ett flyttal mellan 0.0 och 1.0
     */
    _Data->temperature = 18.0 + ((double)rand() / RAND_MAX) * 10.0;

    return 0;  /* Framgång */
}

/*
 * SensorData_ToJson - Konverterar sensordata till JSON-format
 *
 * Skapar en JSON-sträng som kan skickas via HTTP POST till en server.
 * JSON (JavaScript Object Notation) är ett vanligt format för datautbyte.
 *
 * VIKTIGT: Funktionen allokerar minne dynamiskt som anroparen måste
 * frigöra med free() när JSON-strängen inte längre behövs!
 *
 * Exempel på JSON-output:
 * {
 *   "deviceId": "a3f4b2c1-5e6d-4a3b-9c8d-1234567890ab",
 *   "timestamp": "2025-10-30T12:34:56Z",
 *   "temperature": 22.45
 * }
 */
char* SensorData_ToJson(SensorData* _Data)
{
    char* jsonBuffer;        /* Pekare till dynamiskt allokerad JSON-sträng */
    char timeBuffer[32];     /* Buffer för formaterad tidsstämpel */
    struct tm* timeInfo;     /* Struktur för uppdelad tidsinfo */

    /* Validera parameter */
    if (!_Data) {
        fprintf(stderr, "Error: NULL pointer passed to SensorData_ToJson\n");
        return NULL;
    }

    /*
     * Allokera minne för JSON-strängen
     * 512 bytes är tillräckligt för vår enkla JSON-struktur
     * VIKTIGT: Anroparen måste frigöra detta minne med free()!
     */
    jsonBuffer = (char*)malloc(512);
    if (!jsonBuffer) {
        fprintf(stderr, "Error: Failed to allocate memory for JSON buffer\n");
        return NULL;
    }

    /*
     * Formatera timestamp till ISO 8601-format
     * ISO 8601 är en internationell standard för datum/tid
     * Format: YYYY-MM-DDTHH:MM:SSZ (Z = UTC timezone)
     * Exempel: "2025-10-30T14:23:45Z"
     *
     * gmtime() konverterar UNIX timestamp till UTC-tid
     * strftime() formaterar enligt given formatmall
     */
    timeInfo = gmtime(&_Data->timestamp);
    strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%dT%H:%M:%SZ", timeInfo);

    /*
     * Konstruera JSON-strängen med snprintf
     *
     * JSON-syntax:
     * - Objektet omges av { }
     * - Nycklar är strängar i dubbla citattecken
     * - Nyckel och värde separeras med :
     * - Fält separeras med komma
     *
     * Format-specifikare:
     * %s = sträng
     * %.2f = flyttal med 2 decimaler
     */
    snprintf(jsonBuffer, 512,
             "{\n"
             "  \"deviceId\": \"%s\",\n"       /* Device UUID */
             "  \"timestamp\": \"%s\",\n"      /* ISO 8601 timestamp */
             "  \"temperature\": %.2f\n"       /* Temperatur med 2 decimaler */
             "}",
             _Data->deviceId,
             timeBuffer,
             _Data->temperature);

    return jsonBuffer;  /* Returnera pekare till allokerad JSON-sträng */
}

/*
 * ResponseHandler_Print - Skriver ut HTTP-svar till konsolen
 *
 * Detta är en callback-funktion (handler) som tar emot HTTP-svaret
 * från servern och skriver ut det till stdout på ett formaterat sätt.
 *
 * Används som en ResponseHandler via funktionspekare, vilket demonstrerar
 * hur samma data kan hanteras på olika sätt beroende på vilken handler
 * som används.
 */
void ResponseHandler_Print(const char* _Data, int _Length)
{
    /* Skriv ut header för svaret */
    printf("\n--- Server Response ---\n");

    /*
     * Skriv ut svarsdata
     * %.*s är en speciell format-specifikare som tar längden som parameter
     * Detta gör att vi kan skriva ut exakt _Length tecken även om strängen
     * inte är null-terminerad (viktigt för rå nätverksdata)
     */
    printf("%.*s\n", _Length, _Data);

    /* Skriv ut footer */
    printf("--- End Response ---\n");
}

/*
 * ResponseHandler_Log - Sparar HTTP-svar till loggfil
 *
 * Detta är en alternativ handler som sparar HTTP-svaret till en loggfil
 * istället för att skriva ut det. Detta är användbart för att:
 * - Spara historik av serverinteraktioner
 * - Debugga problem i efterhand
 * - Analysera svarsmönster över tid
 *
 * Loggfilen öppnas i "append"-läge så att gamla loggar bevaras.
 */
void ResponseHandler_Log(const char* _Data, int _Length)
{
    FILE* logFile;  /* File pointer för loggfilen */
    time_t now;     /* Nuvarande tidsstämpel */

    /*
     * Öppna loggfilen i append-läge ("a")
     * Append-läge betyder att ny data läggs till i slutet av filen
     * utan att radera befintligt innehåll
     */
    logFile = fopen("sensor_node.log", "a");
    if (!logFile) {
        fprintf(stderr, "Error: Failed to open log file\n");
        return;
    }

    /*
     * Skriv loggpost med tidsstämpel
     *
     * ctime() konverterar time_t till en läsbar sträng
     * Format: "Wed Oct 30 14:23:45 2025\n"
     */
    now = time(NULL);
    fprintf(logFile, "\n[%s] Server response (%d bytes):\n", ctime(&now), _Length);

    /* Skriv själva svaret till loggfilen */
    fprintf(logFile, "%.*s\n", _Length, _Data);

    /* Stäng filen - viktigt för att säkerställa att data skrivs till disk */
    fclose(logFile);
}

/*
 * Arguments_Parse - Parsar kommandoradsargument
 *
 * Denna funktion demonstrerar användning av pekare-till-pekare (char**).
 * Den skapar en kopia av argument-arrayen, men kopierar bara pekarna,
 * inte själva strängarna, så kallad "shallow copy" (ytlig kopiering).
 * 
 *
 * OBS: I detta fall kopierar vi bara pekarna från _Argv, inte strängarna.
 * Detta betyder att de ursprungliga strängarna ägs fortfarande av systemet
 * och vi behöver inte frigöra dem individuellt.
 */
char** Arguments_Parse(int _Argc, char* _Argv[], int* _Count)
{
    char** args;  /* Pekare-till-pekare för nya argument-arrayen */
    int i;        /* Loopvariabel */

    /* Validera parametrar */
    if (!_Argv || !_Count) {
        fprintf(stderr, "Error: Invalid arguments to Arguments_Parse\n");
        return NULL;
    }

    /*
     * Allokera minne för en array av pekare
     *
     * Detta demonstrerar pekare-till-pekare koncept:
     * - args är en pekare till en array av pekare
     * - Varje element i arrayen är en pekare till en sträng (char*)
     * - Totalt allokerar vi plats för _Argc pekare (inte strängarna själva)
     *
     * Vi allokerar bara plats för pekarna, inte för strängarna själva.
     */
    args = (char**)malloc(_Argc * sizeof(char*));
    if (!args) {
        fprintf(stderr, "Error: Failed to allocate memory for arguments\n");
        return NULL;
    }

    /*
     * Kopiera pekarna från _Argv till vår nya array
     *
     * VIKTIGT: Vi kopierar bara pekarna, inte strängarna!
     * Detta kallas "shallow copy" (ytlig kopiering).
     * Båda arrayerna pekar på samma strängar i minnet.
     */
    for (i = 0; i < _Argc; i++) {
        args[i] = _Argv[i];  /* Kopiera pekaren, inte strängen */
    }

    /* Spara antalet argument via output-parameter */
    *_Count = _Argc;

    return args;  /* Returnera den nya arrayen */
}

/*
 * Arguments_Free - Frigör minne allokerat av Arguments_Parse
 *
 * Frigör arrayen av pekare som skapades av Arguments_Parse.
 * Observera att vi INTE frigör själva strängarna eftersom de
 * ägs av systemet (från main's argv).
 *
 * Detta demonstrerar korrekt minneshantering för pekare-till-pekare:
 * - Frigör bara det minne vi själva allokerade
 * - Frigör inte minne som ägs av någon annan
 */
void Arguments_Free(char** _Args, int _Count)
{
    /* Markera _Count som oanvänd för att undvika compiler-varning */
    (void)_Count;

    /*
     * Frigör arrayen av pekare om den existerar
     *
     * Vi behöver INTE frigöra de individuella strängarna eftersom
     * de pekar på minne som ägs av systemet (argv från main).
     *
     * Om vi hade gjort en "deep copy" (djup kopiering) och allokerat
     * minne för varje sträng, hade vi behövt en loop här för att
     * frigöra varje sträng innan vi frigör arrayen.
     */
    if (_Args) {
        free(_Args);
    }
}
