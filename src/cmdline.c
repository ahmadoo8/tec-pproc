#include "cmdline.h"
#include <argp.h>      // fuer argp_option, error_t etc.
#include <stdlib.h>
#include <string.h>

const char *argp_program_version = "tex-pproc 1.0";
const char *argp_program_bug_address = "<ahmadoo88889@gmail.com>";

// Doku für --help
static char doc[] = "Tex-präprozessor -- Schreibe professionelle Berichte und ich kümmere mich ums code)";
// Beschreibung fuer die Argumente (hier: die Eingabedatei)
static char args_doc[] = "INPUT_FILE";

// Definition der Optionen
static struct argp_option options[] = {
    { "verbose", 'v', 0,      0, "Ausführliche Ausgabe aktivieren" },
    { "output",  'o', "FILE", 0, "Ausgabe in FILE schreiben (Standard: stdout)" },
    { 0 }
};

// Def globale Variablen 
char *output_file = NULL;
char *input_file = NULL;
int verbose = 0;


static error_t parse_options(int key, char *arg, struct argp_state *state) {
    switch (key) {
    case 'v':
        verbose = 1;
        break;
    case 'o':
        output_file = arg;
        break;

    // Verarbeitet das INPUT_FILE
    case ARGP_KEY_ARG:
        if (input_file != NULL) {
            // Bereits eine Eingabedatei vorhanden -> Fehler
            argp_usage(state);
        }
        input_file = arg;
        break;

    case ARGP_KEY_END:
        // Prüfen, ob eine Eingabedatei angegeben wurde
        if (input_file == NULL) {
            argp_usage(state);
        }
        break;

    default:
        return ARGP_ERR_UNKNOWN;
    }
    return 0;
}

// Die argp-Struktur
static struct argp parser = { options, parse_options, args_doc, doc };

// Def. Parser-funktion
int parse_cmdline(int argc, char **argv) {
    int ret = argp_parse(&parser, argc, argv, 0, 0, 0);
    return ret;
}
