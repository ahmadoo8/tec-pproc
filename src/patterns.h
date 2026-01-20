#ifndef PATTERNS_H
#define PATTERNS_H

void patterns_init(void);
void patterns_cleanup(void);

int patterns_is_block_start(const char *line);
int patterns_is_block_end(const char *line);


// Der Smart-Parser: Findet \exec, $(...), $VAR und is_var
// match_start: Start-Index des Treffers relativ zum cursor
// match_len:   Länge des gesamten Treffers (für cursor += match_len)
// cmd_start:   Start-Index des Befehls-Inhalts
// cmd_len:     Länge des Befehls-Inhalts
// is_var:      1 wenn es $VAR ist, 0 wenn es ein Befehl ist
int patterns_find_inline(const char *cursor, int *match_start, int *match_len, int *cmd_start, int *cmd_len, int *is_var);

#endif
