/*
 * TCPConnection.h - Header för TCP-kopplingshantering
 *
 * Detta header definierar strukturer och funktioner för att hantera
 * TCP-kopplingar till servrar. Används för att skicka sensordata
 * via HTTP POST-förfrågningar.
 */

#ifndef __TCPConnection_h_
#define __TCPConnection_h_

#include "SensorData.h"  /* För BUFFER_SIZE och ResponseHandler typen */

/*
 * TCPConnection - Struktur som representerar en TCP-koppling
 *
 * Innehåller all information som behövs för att hantera en TCP-socket:
 * - socketFd: File descriptor för socketen (UNIX-koncept)
 * - hostname: Servernamn eller IP-adress att ansluta till
 * - port: TCP-portnummer (t.ex. 80 för HTTP)
 * - connected: Status-flagga som anger om kopplingen är aktiv
 */
typedef struct
{
    int socketFd;          /* Socket file descriptor (-1 om inte öppen) */
    char hostname[256];    /* Servernamn eller IP-adress */
    int port;              /* TCP-portnummer */
    int connected;         /* 1 om ansluten, 0 annars */
} TCPConnection;

/*
 * TCPConnection_Initiate - Initierar ett kopplingsobjekt
 *
 * Parametrar:
 *   _Conn - Pekare till TCPConnection-struktur som ska initieras
 *   _Host - Servernamn eller IP-adress
 *   _Port - TCP-portnummer
 *
 * Returnerar:
 *   0 vid framgång, -1 vid fel
 */
int TCPConnection_Initiate(TCPConnection* _Conn, const char* _Host, int _Port);

/*
 * TCPConnection_Connect - Etablerar TCP-koppling till servern
 *
 * Skapar en socket och ansluter till den server som angavs vid initiering.
 * Använder DNS-uppslag för att omvandla hostname till IP-adress.
 *
 * Parametrar:
 *   _Conn - Pekare till initierat TCPConnection-objekt
 *
 * Returnerar:
 *   0 vid framgång, -1 vid fel
 */
int TCPConnection_Connect(TCPConnection* _Conn);

/*
 * TCPConnection_SendHttpPost - Skickar HTTP POST-förfrågan
 *
 * Konstruerar och skickar en komplett HTTP POST-förfrågan med JSON-data
 * som body. Inkluderar alla nödvändiga headers (Content-Type, Content-Length, etc.)
 *
 * Parametrar:
 *   _Conn - Pekare till anslutet TCPConnection-objekt
 *   _JsonData - JSON-sträng som ska skickas i request body
 *
 * Returnerar:
 *   Antal skickade bytes vid framgång, -1 vid fel
 */
int TCPConnection_SendHttpPost(TCPConnection* _Conn, const char* _JsonData);

/*
 * TCPConnection_ReceiveResponse - Tar emot serversvaret
 *
 * Läser data från socketen tills servern stänger kopplingen
 * eller bufferten blir full. Null-terminerar den mottagna datan.
 *
 * Parametrar:
 *   _Conn - Pekare till anslutet TCPConnection-objekt
 *   _Buffer - Buffer att lagra svaret i
 *   _Size - Storlek på bufferten i bytes
 *
 * Returnerar:
 *   Antal mottagna bytes vid framgång, -1 vid fel
 */
int TCPConnection_ReceiveResponse(TCPConnection* _Conn, char* _Buffer, int _Size);

/*
 * TCPConnection_ProcessResponse - Bearbetar serversvaret
 *
 * Anropar en callback-funktion (ResponseHandler) för att bearbeta
 * serversvaret. Detta demonstrerar användning av funktionspekare.
 *
 * Parametrar:
 *   _Response - Pekare till svarsdata
 *   _Length - Längd på svarsdata i bytes
 *   _Handler - Funktionspekare till hanterarfunktion
 */
void TCPConnection_ProcessResponse(const char* _Response, int _Length, ResponseHandler _Handler);

/*
 * TCPConnection_Close - Stänger TCP-kopplingen
 *
 * Stänger socketen och återställer kopplingsstatus.
 * Ändrar inte hostname/port så objektet kan återanvändas.
 *
 * Parametrar:
 *   _Conn - Pekare till TCPConnection-objekt
 */
void TCPConnection_Close(TCPConnection* _Conn);

/*
 * TCPConnection_Dispose - Frigör kopplingsresurser
 *
 * Anropar TCPConnection_Close för att stänga kopplingen.
 * Används för att städa upp när objektet inte längre behövs.
 *
 * Parametrar:
 *   _Conn - Pekare till TCPConnection-objekt
 */
void TCPConnection_Dispose(TCPConnection* _Conn);

#endif
