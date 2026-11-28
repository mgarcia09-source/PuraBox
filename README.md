# PuraBox – Desinfección UV-C automatizada

Proyecto del Taller de Mantenimiento de Software – Escuela N° 2043 "San José" – Ciclo Lectivo 2026.
Alumnos: García Bossus, Mateo – Crosa, Máximo.

PuraBox es una caja de desinfección con lámpara UV-C de 15 W y ventilación, controlada desde una app Android por Bluetooth o WiFi.

| Archivo | Qué hace |
|---|---|
| `Arduino/PuraBox_Arduino.ino` | Controla la caja: prende y apaga la lámpara y los coolers según los tiempos elegidos, y apaga todo si se abre la tapa. |
| `ESP32/PuraBox_ESP32.ino` | Conecta la caja con el celular por Bluetooth o WiFi y le pasa las órdenes al Arduino. |
