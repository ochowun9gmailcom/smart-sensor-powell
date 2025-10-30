/*
 * TCPConnection.c - Implementering av TCP-kopplingshantering
 *
 * Denna fil innehåller alla funktioner för att hantera TCP-kopplingar,
 * inklusive att skapa sockets, ansluta till servrar, skicka HTTP-förfrågningar
 * och ta emot svar.
 *
 * Använder POSIX socket API (socket, connect, send, recv).
 */

#include "TCPConnection.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>       /* För close() */
#include <sys/socket.h>   /* För socket(), connect(), send(), recv() */
#include <netinet/in.h>   /* För sockaddr_in strukturen */
#include <netdb.h>        /* För gethostbyname() - DNS-uppslag */

/*
 * TCPConnection_Initiate - Initierar kopplingsobjektet
 *
 * Sätter upp alla fält i TCPConnection-strukturen med initiala värden.
 * Kopierar hostname säkert med strncpy för att undvika buffer overflow.
 * Sätter socket till -1 för att indikera att den inte är öppen ännu.
 */
int TCPConnection_Initiate(TCPConnection* _Conn, const char* _Host, int _Port)
{
    /* Validera parametrar - viktigt att kontrollera pekare innan användning */
    if (!_Conn || !_Host) {
        fprintf(stderr, "Error: Invalid parameters to TCPConnection_Initiate\n");
        return -1;
    }

    /* Initiera alla fält till säkra startvärden */
    _Conn->socketFd = -1;  /* -1 indikerar "ingen socket öppen" */

    /* Säker kopiering av hostname - strncpy förhindrar buffer overflow */
    strncpy(_Conn->hostname, _Host, sizeof(_Conn->hostname) - 1);
    _Conn->hostname[sizeof(_Conn->hostname) - 1] = '\0';  /* Garantera null-terminering */

    _Conn->port = _Port;      /* Spara portnumret */
    _Conn->connected = 0;     /* Ännu inte ansluten */

    return 0;  /* Framgång */
}

/*
 * TCPConnection_Connect - Etablerar TCP-koppling
 *
 * Denna funktion utför flera viktiga steg:
 * 1. Skapar en TCP-socket
 * 2. Slår upp serverns IP-adress från hostname (DNS-uppslag)
 * 3. Konfigurerar serveradress-struktur
 * 4. Etablerar kopplingen till servern
 *
 * Använder Berkeley sockets API som är standard i UNIX/Linux.
 */
int TCPConnection_Connect(TCPConnection* _Conn)
{
    struct sockaddr_in serverAddr;  /* Struktur för serveradress (IP + port) */
    struct hostent* server;         /* Resultat från DNS-uppslag */

    /* Validera att vi har ett giltigt kopplingsobjekt */
    if (!_Conn) {
        fprintf(stderr, "Error: NULL connection in TCPConnection_Connect\n");
        return -1;
    }

    /*
     * Steg 1: Skapa en TCP-socket
     * AF_INET = IPv4, SOCK_STREAM = TCP (vs SOCK_DGRAM för UDP)
     */
    _Conn->socketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (_Conn->socketFd < 0) {
        perror("Error opening socket");  /* perror() visar systemfelmeddelande */
        return -1;
    }

    /*
     * Steg 2: Slå upp serverns IP-adress från hostname
     * gethostbyname() utför DNS-uppslag och returnerar IP-adress(er)
     * Detta är en äldre men enkel funktion (modernare alternativ: getaddrinfo)
     */
    server = gethostbyname(_Conn->hostname);
    if (!server) {
        fprintf(stderr, "Error: Host not found: %s\n", _Conn->hostname);
        close(_Conn->socketFd);  /* Stäng socketen innan vi returnerar */
        _Conn->socketFd = -1;
        return -1;
    }

    /*
     * Steg 3: Konfigurera serveradress-struktur
     * VIKTIGT: Använd h_addr_list[0] istället för h_addr direkt!
     * h_addr_list är en array av adresser (servern kan ha flera IP-adresser)
     */
    memset(&serverAddr, 0, sizeof(serverAddr));  /* Nollställ hela strukturen */
    serverAddr.sin_family = AF_INET;             /* IPv4 */

    /* Kopiera IP-adressen från DNS-resultatet */
    memcpy(&serverAddr.sin_addr.s_addr, server->h_addr_list[0], server->h_length);

    /* Konvertera portnummer till network byte order (big-endian) med htons() */
    serverAddr.sin_port = htons(_Conn->port);

    /*
     * Steg 4: Etablera TCP-kopplingen
     * connect() utför TCP three-way handshake (SYN, SYN-ACK, ACK)
     */
    if (connect(_Conn->socketFd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("Error connecting to server");
        close(_Conn->socketFd);
        _Conn->socketFd = -1;
        return -1;
    }

    /* Anslutningen är nu etablerad! */
    _Conn->connected = 1;
    printf("Connected to %s:%d\n", _Conn->hostname, _Conn->port);

    return 0;  /* Framgång */
}

/*
 * TCPConnection_SendHttpPost - Skickar HTTP POST-förfrågan
 *
 * Konstruerar en HTTP POST-förfrågan enligt HTTP/1.1-standarden
 * och skickar den över TCP-kopplingen. HTTP är ett text-baserat
 * protokoll som går ovanpå TCP.
 *
 * HTTP POST-förfrågan består av:
 * 1. Request line: "POST /path HTTP/1.1"
 * 2. Headers: Key: Value (varje header på egen rad)
 * 3. Tom rad (\r\n) som markerar slutet på headers
 * 4. Body: JSON-data i detta fall
 */
int TCPConnection_SendHttpPost(TCPConnection* _Conn, const char* _JsonData)
{
    char requestBuffer[BUFFER_SIZE];  /* Buffer för hela HTTP-förfrågan */
    int contentLength;                /* Längd på JSON-data i bytes */
    int bytesSent;                    /* Antal bytes som skickades */

    /* Validera parametrar */
    if (!_Conn || !_JsonData) {
        fprintf(stderr, "Error: Invalid parameters to TCPConnection_SendHttpPost\n");
        return -1;
    }

    /* Kontrollera att vi är anslutna innan vi försöker skicka */
    if (!_Conn->connected || _Conn->socketFd < 0) {
        fprintf(stderr, "Error: Not connected\n");
        return -1;
    }

    /* Beräkna längden på JSON-data för Content-Length header */
    contentLength = strlen(_JsonData);

    /*
     * Konstruera HTTP POST-förfrågan manuellt
     *
     * VIKTIGT: HTTP använder \r\n (CR+LF) som radslut, inte bara \n!
     * Detta är en del av HTTP-standarden.
     *
     * Headers som inkluderas:
     * - Host: Obligatorisk i HTTP/1.1
     * - Content-Type: Anger att body är JSON
     * - Content-Length: Längden på body i bytes
     * - Connection: close - Servern ska stänga efter svar
     *
     * Den tomma raden (\r\n) efter headers är obligatorisk!
     */
    snprintf(requestBuffer, sizeof(requestBuffer),
             "POST /post HTTP/1.1\r\n"              /* Request line */
             "Host: %s\r\n"                         /* Hostname */
             "Content-Type: application/json\r\n"   /* Body är JSON */
             "Content-Length: %d\r\n"               /* Längd på body */
             "Connection: close\r\n"                /* Stäng efter svar */
             "\r\n"                                 /* Tom rad = slut på headers */
             "%s",                                  /* Body (JSON-data) */
             _Conn->hostname,
             contentLength,
             _JsonData);

    /*
     * Skicka HTTP-förfrågan över TCP-socketen
     * send() returnerar antal bytes som skickades, eller -1 vid fel
     */
    bytesSent = send(_Conn->socketFd, requestBuffer, strlen(requestBuffer), 0);
    if (bytesSent < 0) {
        perror("Error sending data");
        return -1;
    }

    printf("Sent HTTP POST request (%d bytes)\n", bytesSent);

    return bytesSent;  /* Returnera antal skickade bytes */
}

/*
 * TCPConnection_ReceiveResponse - Tar emot HTTP-svar från servern
 *
 * Läser data från TCP-socketen i en loop tills antingen:
 * 1. Servern stänger kopplingen (recv returnerar 0)
 * 2. Bufferten blir full
 * 3. Ett fel uppstår
 *
 * recv() är en blockerande operation - programmet väntar här tills
 * data kommer eller kopplingen stängs.
 */
int TCPConnection_ReceiveResponse(TCPConnection* _Conn, char* _Buffer, int _Size)
{
    int totalBytes = 0;  /* Totalt antal mottagna bytes hittills */
    int bytesRead;       /* Antal bytes mottagna i senaste recv() */

    /* Validera parametrar */
    if (!_Conn || !_Buffer) {
        fprintf(stderr, "Error: Invalid parameters to TCPConnection_ReceiveResponse\n");
        return -1;
    }

    /* Kontrollera att vi är anslutna */
    if (!_Conn->connected || _Conn->socketFd < 0) {
        fprintf(stderr, "Error: Not connected\n");
        return -1;
    }

    /* Nollställ bufferten innan vi börjar ta emot data */
    memset(_Buffer, 0, _Size);

    /*
     * Ta emot data i en loop tills servern stänger eller bufferten är full
     *
     * recv() fungerar så här:
     * - Returnerar antal bytes som mottogs (> 0)
     * - Returnerar 0 när servern stänger kopplingen (graceful shutdown)
     * - Returnerar -1 vid fel
     *
     * Vi reserverar plats för null-terminator genom att använda _Size - 1
     */
    while (totalBytes < _Size - 1) {
        /* Läs data till bufferten, efter redan mottagen data */
        bytesRead = recv(_Conn->socketFd,
                        _Buffer + totalBytes,           /* Skriv efter tidigare data */
                        _Size - totalBytes - 1,         /* Återstående plats (-1 för \0) */
                        0);                             /* Inga speciella flaggor */

        /* Kontrollera om recv() misslyckades */
        if (bytesRead < 0) {
            perror("Error receiving data");
            return -1;
        }

        /*
         * recv() returnerar 0 när servern har stängt sin sida av kopplingen
         * Detta är normalt när servern är klar med att skicka HTTP-svaret
         */
        if (bytesRead == 0) {
            break;  /* Servern är klar, avsluta loopen */
        }

        /* Öka räknaren med antal bytes vi just mottog */
        totalBytes += bytesRead;
    }

    /* Null-terminera strängen så att den kan användas som C-sträng */
    _Buffer[totalBytes] = '\0';

    printf("Received response (%d bytes)\n", totalBytes);

    return totalBytes;  /* Returnera totalt antal mottagna bytes */
}

/*
 * TCPConnection_ProcessResponse - Bearbetar serversvaret med en handler
 *
 * Detta är en demonstration av callback-mönstret med funktionspekare.
 * Istället för att hårdkoda hur svaret ska hanteras, tar vi emot en
 * funktionspekare som parameter. Detta gör koden mer flexibel.
 *
 * Olika handlers kan göra olika saker med samma data:
 * - Skriva ut till konsolen
 * - Spara till en loggfil
 * - Parsa och analysera HTTP-svaret
 */
void TCPConnection_ProcessResponse(const char* _Response, int _Length, ResponseHandler _Handler)
{
    /* Validera parametrar */
    if (!_Response || !_Handler) {
        fprintf(stderr, "Error: Invalid parameters to TCPConnection_ProcessResponse\n");
        return;
    }

    /*
     * Anropa handler-funktionen via funktionspekaren
     * Detta demonstrerar callback-mönstret: Vi vet inte exakt vad
     * handler-funktionen gör, men vi vet att den tar emot data och längd
     */
    _Handler(_Response, _Length);
}

/*
 * TCPConnection_Close - Stänger TCP-kopplingen
 *
 * Stänger socketen och markerar kopplingen som inte aktiv.
 * Behåller hostname och port så att objektet kan återanvändas
 * för en ny koppling om så önskas.
 */
void TCPConnection_Close(TCPConnection* _Conn)
{
    /* Validera parameter */
    if (!_Conn) {
        return;
    }

    /* Stäng socketen om den är öppen */
    if (_Conn->socketFd >= 0) {
        close(_Conn->socketFd);  /* UNIX systemanrop för att stänga file descriptor */
        _Conn->socketFd = -1;    /* Markera som stängd */
    }

    /* Markera att vi inte längre är anslutna */
    _Conn->connected = 0;
}

/*
 * TCPConnection_Dispose - Frigör kopplingsresurser
 *
 * Denna funktion är en "destruktor"-liknande funktion som säkerställer
 * att alla resurser frigörs. I detta fall anropar den bara Close(),
 * men i en mer komplex implementation skulle den kunna frigöra mer
 * dynamiskt allokerat minne.
 */
void TCPConnection_Dispose(TCPConnection* _Conn)
{
    /* Stäng kopplingen och frigör alla resurser */
    TCPConnection_Close(_Conn);
}
