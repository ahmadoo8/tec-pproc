#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>

// Löscht alte Session-Dateien beim Programmstart
void shell_init(void);

// Löscht die Session-Datei am Ende
void shell_close(void);

// Führt einen Befehl in einem NEUEN Prozess aus,
// lädt aber vorher den alten Zustand und speichert ihn danach.
void shell_exec(const char *command, FILE *out_fp, int strip_newline);
// Führt Kommando aus: Lädt Env -> Führt aus -> Speichert Env -> Beendet sich (EOF)

#endif
