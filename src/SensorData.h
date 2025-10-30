/*
 * SensorData.h - Header för Smart Sensor Node projektet
 *
 * Detta header innehåller:
 * - Globala konstanter och datatyper
 * - SensorData struktur för sensoravläsningar
 * - ResponseHandler funktionspekare-typ
 * - Funktioner för sensordata-hantering
 * - Funktioner för HTTP-svarshantering
 * - Funktioner för argument-parsing
 */

#ifndef __SensorData_h_
#define __SensorData_h_

#include <time.h>  /* För time_t typ som används för timestamps */

// GLOBALA KONSTANTER

#define BUFFER_SIZE 4096   /* Storlek på buffertar för nätverkskommunikation (4KB) */
#define UUID_LENGTH 37     /* Längd på UUID-sträng inklusive null-terminator */
                          /* Format: "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx\0" = 36 + 1 */

/*
 * SensorData - Struktur för sensoravläsningar
 *
 * Denna struktur innehåller all data från en sensoravläsning:
 * - deviceId: Unikt ID för sensornoden (UUID-format)
 * - timestamp: Tidpunkt för avläsningen (UNIX timestamp)
 * - temperature: Uppmätt temperatur i grader Celsius
 *
 * Strukturen kan enkelt utökas med fler sensorvärden som
 * fuktighet, lufttryck, ljusstyrka, etc.
 */
typedef struct
{
    char deviceId[UUID_LENGTH];  /* Unikt ID för denna sensor (UUID) */
    time_t timestamp;            /* Tidpunkt för avläsning (UNIX timestamp) */
    double temperature;          /* Temperatur i Celsius */
} SensorData;

/*
 * ResponseHandler - Funktionspekare-typ för svarshantering
 *
 * Detta är en typedef för en funktionspekare som tar emot:
 * - const char* _Data: Pekare till svarsdata
 * - int _Length: Längd på data i bytes
 *
 * Används för callback-mönstret där olika handlers kan
 * bearbeta HTTP-svar på olika sätt (skriva ut, logga, parsa, etc.)
 *
 * Exempel på användning:
 *   ResponseHandler handler = ResponseHandler_Print;
 *   handler(data, length);  // Anropar ResponseHandler_Print
 */
typedef void (*ResponseHandler)(const char* _Data, int _Length);

// FUNKTIONER FÖR SENSORDATA-HANTERING

/*
 * SensorData_Generate - Genererar simulerad sensordata
 *
 * Skapar slumpmässiga sensorvärden och tilldelar dem till strukturen.
 * Genererar också ett unikt UUID för enheten och en timestamp.
 *
 * Parametrar:
 *   _Data - Pekare till SensorData-struktur att fylla med data
 *
 * Returnerar:
 *   0 vid framgång, -1 vid fel
 */
int SensorData_Generate(SensorData* _Data);

/*
 * SensorData_ToJson - Konverterar sensordata till JSON-sträng
 *
 * Skapar en JSON-representation av sensordatan som kan skickas
 * över HTTP. Allokerar minne dynamiskt för JSON-strängen.
 * Användaren måste frigöra minnet med free() när det inte längre behövs.
 *
 * Parametrar:
 *   _Data - Pekare till SensorData att konvertera
 *
 * Returnerar:
 *   Pekare till dynamiskt allokerad JSON-sträng, eller NULL vid fel
 */
char* SensorData_ToJson(SensorData* _Data);

/*
 * SensorData_GenerateUuid - Genererar ett UUID (Universally Unique Identifier)
 *
 * Skapar en unik identifierare för sensorenheten i UUID-format.
 * Exempel: "550e8400-e29b-41d4-a716-446655440000"
 *
 * Parametrar:
 *   _Buffer - Buffer att skriva UUID till (måste vara minst UUID_LENGTH bytes)
 */
void SensorData_GenerateUuid(char* _Buffer);

// FUNKTIONER FÖR HTTP-SVARSHANTERING

/*
 * ResponseHandler_Print - Skriver ut HTTP-svar till konsolen
 *
 * Callback-funktion som skriver ut serversvaret till stdout.
 * Används som en ResponseHandler med funktionspekare.
 *
 * Parametrar:
 *   _Data - Pekare till svarsdata
 *   _Length - Längd på svarsdata i bytes
 */
void ResponseHandler_Print(const char* _Data, int _Length);

/*
 * ResponseHandler_Log - Sparar HTTP-svar till loggfil
 *
 * Callback-funktion som sparar serversvaret till en loggfil.
 * Används som en ResponseHandler med funktionspekare.
 *
 * Parametrar:
 *   _Data - Pekare till svarsdata
 *   _Length - Längd på svarsdata i bytes
 */
void ResponseHandler_Log(const char* _Data, int _Length);

// FUNKTIONER FÖR ARGUMENT-PARSING

/*
 * Arguments_Parse - Parsar kommandoradsargument
 *
 * Tar emot kommandoradsargument från main() och returnerar dem
 * i ett dynamiskt allokerat pekare-till-pekare array.
 * Detta demonstrerar användning av char** (pekare-till-pekare).
 *
 * Parametrar:
 *   _Argc - Antal argument från main()
 *   _Argv - Argument-array från main()
 *   _Count - Pekare där antalet parsade argument ska sparas
 *
 * Returnerar:
 *   Dynamiskt allokerad array av strängar, eller NULL vid fel
 */
char** Arguments_Parse(int _Argc, char* _Argv[], int* _Count);

/*
 * Arguments_Free - Frigör minne allokerat av Arguments_Parse
 *
 * Frigör både strängarna i arrayen och själva arrayen.
 * Detta demonstrerar korrekt hantering av dynamiskt allokerat
 * pekare-till-pekare minne.
 *
 * Parametrar:
 *   _Args - Array av strängar att frigöra
 *   _Count - Antal strängar i arrayen
 */
void Arguments_Free(char** _Args, int _Count);

#endif  /* __SensorData_h_ */
