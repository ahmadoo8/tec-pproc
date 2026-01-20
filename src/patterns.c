#include "patterns.h"
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// RegEx für die Block-Erkennung
static regex_t re_begin;
static regex_t re_end;

// RegEx Inline-Befehle 
static regex_t re_start_exec;   // Findet "\exec{"
static regex_t re_start_sub;    // Findet "$("
static regex_t re_start_var;    // Findet "$VAR" (aber nicht $(")

// Hilfsfunktion zum Kompilieren
static void compile(regex_t *r, const char *p, int flags) {
    if (regcomp(r, p, flags)) {
        fprintf(stderr, "RegEx Fehler: %s\n", p);
        exit(1);
    }
}

void patterns_init(void) {
    // Block Tags
    compile(&re_begin, "^[[:space:]]*\\\\begin\\{script\\}", REG_EXTENDED | REG_NEWLINE | REG_NOSUB);
    compile(&re_end,   "^[[:space:]]*\\\\end\\{script\\}",   REG_EXTENDED | REG_NEWLINE | REG_NOSUB);
    
    // Inline Start-Tags
    compile(&re_start_exec, "\\\\exec\\{", REG_EXTENDED); //  "\exec{"
    compile(&re_start_sub,  "\\$\\(",      REG_EXTENDED); //  "$("
    //  "$" gefolgt von Buchstaben/Underscore (Variablen), aber NICHT "("
    compile(&re_start_var,  "\\$[a-zA-Z_][a-zA-Z0-9_]*", REG_EXTENDED); //	$VAR
}

void patterns_cleanup(void) {
    regfree(&re_begin);
    regfree(&re_end);
    regfree(&re_start_exec);
    regfree(&re_start_sub);
    regfree(&re_start_var);
}

int patterns_is_block_start(const char *line) {
    return (regexec(&re_begin, line, 0, NULL, 0) == 0);
}

int patterns_is_block_end(const char *line) {
    return (regexec(&re_end, line, 0, NULL, 0) == 0);
}

// Findet die passende schließende Klammer durch Zählen
// start_pos: Index nach der ersten öffnenden Klammer
static int find_closing_bracket(const char *str, int start_pos, char open, char close) {
    int depth = 1;
    int i = start_pos;
    
    while (str[i] != '\0') {
        if (str[i] == open) {
            depth++;
        } else if (str[i] == close) {
            depth--;
            if (depth == 0) return i; // Position der schließenden Klammer gefunden
        }
        i++;
    }
    return -1; // Fehler: Nicht geschlossen
}

// Der intelligente Inline-Parser
int patterns_find_inline(const char *cursor, int *match_start, int *match_len, int *cmd_start, int *cmd_len, int *is_var) {
    regmatch_t pmatch[1];
    
    // Wir suchen nach dem FRÜHESTEN Treffer von allen 3 Varianten
    int best_so = -1;
    int type = 0; // 1=\exec, 2=$(...), 3=$VAR
    int match_eo = -1; // Ende des Matches (für Var wichtig)

    // 1. Check \exec{
    if (regexec(&re_start_exec, cursor, 1, pmatch, 0) == 0) {
        best_so = pmatch[0].rm_so;
        type = 1;
    }

    // 2. Check $(...)
    if (regexec(&re_start_sub, cursor, 1, pmatch, 0) == 0) {
        if (best_so == -1 || pmatch[0].rm_so < best_so) {
            best_so = pmatch[0].rm_so;
            type = 2;
        }
    }

    // 3. Check $VAR
    if (regexec(&re_start_var, cursor, 1, pmatch, 0) == 0) {
        if (best_so == -1 || pmatch[0].rm_so < best_so) {
            best_so = pmatch[0].rm_so;
            match_eo = pmatch[0].rm_eo;
            type = 3;
        }
    }

    if (best_so == -1) return 0; // Nichts gefunden
	*match_start = best_so;

    // Jetzt parsen wir basierend auf dem Typ
    if (type == 1) { // \exec{...}
        int content_start = best_so + 6; // Länge von "\exec{" ist 6
        int close_pos = find_closing_bracket(cursor, content_start, '{', '}');
        
        if (close_pos == -1) return 0; // Kaputtes LaTeX, ignorieren oder Fehler werfen

        //Länge berechnen (Ende - Start) ***
        *match_len = (close_pos + 1) - best_so; // Bis inkl. '}'
        *cmd_start = content_start;
        *cmd_len = close_pos - content_start;
        *is_var = 0; // Ist ein Befehl
        return 1;
    } 
    else if (type == 2) { // $(...)
        int content_start = best_so + 2; // Länge von "$(" ist 2
        int close_pos = find_closing_bracket(cursor, content_start, '(', ')');
        
        if (close_pos == -1) return 0;

        *match_len = (close_pos + 1) - best_so; // Bis inkl. ')'
        *cmd_start = content_start;
        *cmd_len = close_pos - content_start;
        *is_var = 0; // Ist ein Befehl
        return 1;
    }
    else if (type == 3) { // $VAR
        // RegEx hat das Ende der Variable schon gefunden (z.B. bei Leerzeichen oder Punkt)
        *match_len = match_eo - best_so;
        *cmd_start = best_so + 1; // Nach dem '$'
        *cmd_len = match_eo - (best_so + 1);
        *is_var = 1; // MARKIERUNG: Das ist eine Variable!
        return 1;
    }

    return 0;
}
