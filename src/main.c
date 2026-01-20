#define _GNU_SOURCE //um getline() zu verwenden

#include "cmdline.h"
#include "shell.h"      // Shell-Modul
#include "patterns.h"   // RegEx-Modul
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char ** argv) {
  // parsen und Daeteien vorbereiten
  if (parse_cmdline(argc, argv) != 0) {
    fprintf(stderr, "Fehler beim Parsen der Argumente.\n");
    exit(1);
  }

  // 1. RegEx-Module intialisieren
  patterns_init();

  if (verbose) {
    printf("Verbose-Modus ist aktiviert.\n");
    printf("Eingabedatei: %s\n", input_file);
    if (output_file) {
      printf("Ausgabedatei: %s\n", output_file);
    } else {
      printf("Ausgabedatei: stdout (Standard)\n");
    }
  }

  printf("\n---Willkommen zum  Tex-präprozessor---\n");

  // Dateien Zugriff
  FILE * in_fp = fopen(input_file, "r");
  if (in_fp == NULL) {
    perror("Fehler beim Oefnen der Eingabedatei");
    exit(1);
  }

  FILE * out_fp;
  if (output_file != NULL) {
    out_fp = fopen(output_file, "w");
    if (out_fp == NULL) {
      perror("Fehler beim Oeffnen der Ausgabedatei");
      fclose(in_fp);
      exit(1);
    }
  } else {
    out_fp = stdout;
  }

  if (verbose) printf("\nStarte Kopiervorgang...\n\n");

  // 2 Shell initialisieren (Session-Datei aufräumen)
  shell_init();

  char * line = NULL;
  size_t len = 0; 
  ssize_t nread; 

  int in_script_mode = 0; 
  
  char *script_buffer = calloc(1, 1);
  if (!script_buffer) {
      fprintf(stderr, "Puffer Init fehlgeschlagen\n");
      exit(1);
  }

  // 3. Hauptschleife fürs lesen
  while ((nread = getline( & line, & len, in_fp)) != -1) {  //Zeile für Zeile solange lesen bis eof

    if (in_script_mode == 0) { // Modus: kopieren / INLINE

      // A. Prüfen auf Block-Start (\begin{script})
      if (patterns_is_block_start(line)) {
        in_script_mode = 1; // Wechsel zu Skript-Modus
      } 
      else { 
        // B. Inline-Logik (\exec{...}, $VAR)
        char *cursor = line;
        int match_start, match_len, cmd_start, cmd_len, is_var;

        // Wir scannen die Zeile
        while (patterns_find_inline(cursor, &match_start, &match_len, &cmd_start, &cmd_len, &is_var)) {
            
            // 1. Text VOR dem Befehl drucken
            fwrite(cursor, 1, match_start, out_fp);

            // 2. Befehl bauen
            char *raw_content = strndup(cursor + cmd_start, cmd_len);
            char *final_cmd = NULL;

            if (is_var) {
                if (asprintf(&final_cmd, "echo \"$%s\"", raw_content) == -1) {
                    fprintf(stderr, "FATAL: Speicherfehler bei asprintf\n");
                    exit(1);
                }
            } else {
                final_cmd = strdup(raw_content);
            }

            if (verbose) printf("Inline (%s): %s -> %s\n", is_var ? "VAR" : "CMD", raw_content, final_cmd);

            // 3. Ausführen (Nutz shell_exec mit natürlichem EOF)
            shell_exec(final_cmd, out_fp, 1); // 1 = strip newline
            
            free(raw_content);
            free(final_cmd);

            // 4. Cursor HINTER den Treffer schieben
            cursor += (match_start + match_len);
        }
        
        // 5. Den Rest der Zeile drucken
        fputs(cursor, out_fp);
      }

    } else { // MODUS: SKRIPT SAMMELN

      // C. Prüfen auf Block-Ende (\end{script})
      if (patterns_is_block_end(line)) {
        in_script_mode = 0; 

        if (verbose) printf("--- Block Code ausführen ---\n");

        // Ganzen Puffer ausführen (0 = Zeilenumbrüche behalten)
        // shell_exec kümmert sich um fork/pipe/eof/persistence!
        shell_exec(script_buffer, out_fp, 0); 

        script_buffer[0] = '\0'; // Puffer leeren
      } else { 
        // D. Zeile sammeln (Puffer vergrößern)
        size_t needed = strlen(script_buffer) + strlen(line) + 1;
        char *temp = realloc(script_buffer, needed);
        if (!temp) {
             fprintf(stderr, "Speicher voll.\n");
             in_script_mode = 0; 
             free(script_buffer); 
             script_buffer = calloc(1,1); 
             continue; 
        }
        script_buffer = temp;
        strcat(script_buffer, line);
      }
    }
  } 

  // 4. AUFRÄUMEN
  shell_close(); // Löscht die Session-Datei
  patterns_cleanup();

  free(line);
  free(script_buffer);
  fclose(in_fp);
  if (out_fp != stdout) fclose(out_fp);

  if (verbose) printf("Verarbeitung abgeschlossen.\n");

  return 0;
}
