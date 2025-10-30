# Smart Sensor Node

En IoT-prototyp för temperaturövervakning som skickar sensordata via TCP/HTTP till en central server.

## Bygg och kör

```bash
make
./bin/sensor_node
```

Du kan också ange annan server:

```bash
./bin/sensor_node httpbin.org 80
```

## Funktioner

- Temperaturmätning (simulerad 18-28°C)
- TCP socket-kommunikation
- HTTP POST med JSON-format
- UUID-generering för enhetsidentifiering
- Loggning av serverresponser

## Projektstruktur

```
smart_sensor_node/
├── src/           # Källkod
├── docs/          # Dokumentation
├── Makefile       # Build-konfiguration
└── README.md
```

## Teknisk stack

- C11
- POSIX sockets
- JSON (manuellt formaterad)
- Makefile build system
