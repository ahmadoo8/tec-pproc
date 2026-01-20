#ifndef CMDLINE_H
#define CMDLINE_H

// Die Perse-funktion
int parse_cmdline(int argc, char **argv);

extern char *output_file;
extern char *input_file;
extern int verbose;

#endif // CMDLINE_H
