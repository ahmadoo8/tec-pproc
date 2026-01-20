#define _GNU_SOURCE
#include "shell.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

#define SESSION_FILE ".tex-pproc.env"

static void strip_carriage_return(char *str) {
    char *src = str;
    char *dst = str;
    while (*src) {
        if (*src != '\r') {
            *dst++ = *src;
        }
        src++;
    }
    *dst = '\0';
}

void shell_init(void) {
    remove(SESSION_FILE);
}

void shell_close(void) {
    remove(SESSION_FILE);
}

void shell_exec(const char *command, FILE *out_fp, int strip_newline) {
    int pipe_from_bash[2];	//pipe erstellen

    if (pipe(pipe_from_bash) == -1) {
        perror("Pipe Error");
        exit(1);
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("Fork Error");
        exit(1);
    }

    if (pid == 0) {
        // === KIND (Bash) ===
        
        dup2(pipe_from_bash[1], STDOUT_FILENO);
        
        close(pipe_from_bash[0]);	//lese-ende schließen
        close(pipe_from_bash[1]);	//schreibe-ende schließen

        char *clean_cmd = strdup(command);
        strip_carriage_return(clean_cmd);

        char *wrapped_cmd;
        // Fehler bei source unterdrücken (2>/dev/null), falls Datei leer/korrupt
        if (asprintf(&wrapped_cmd, 
            "if [ -f \"%s\" ]; then source \"%s\" >/dev/null 2>&1; fi\n"
            "%s\n" // <-- Semikolon durch \n ersetzt!
            "declare -p > \"%s\"", 
            SESSION_FILE, SESSION_FILE, clean_cmd, SESSION_FILE) == -1) {
            perror("Memory Error");
            exit(1);
        }

        // -u hinzugefügt für fehlern ausgabe
        execlp("bash", "bash", "-u", "-c", wrapped_cmd, NULL);
        
        perror("Exec Error");
        exit(1);

    } else {
        // === ELTERN (C-Programm) ===
        
        close(pipe_from_bash[1]);	//schreibe ende schließen

        FILE *stream = fdopen(pipe_from_bash[0], "r");	
        if (!stream) { perror("Fdopen Error"); exit(1); }

        char *line = NULL;
        size_t len = 0;
        ssize_t read_len;

        while ((read_len = getline(&line, &len, stream)) != -1) {
            if (strip_newline && line[read_len - 1] == '\n') {
                line[read_len - 1] = '\0';
            }
            fputs(line, out_fp);
        }

        free(line);
        fclose(stream); 
        waitpid(pid, NULL, 0);
    }
}
