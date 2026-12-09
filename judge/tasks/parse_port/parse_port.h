#ifndef PARSE_PORT_H
# define PARSE_PORT_H

# include <stddef.h>

/*
** parse_port reads a TCP port number from the string s and stores it in
** *port. The string is accepted only if ALL of these are true:
** - it is not empty and every character is a decimal digit '0' to '9'
**   (no spaces, no sign, nothing else),
** - its value is from 1 to 65535. Leading zeros are allowed: "0080" is 80.
**   The value is what counts, not the number of digits.
** It returns 0 when the string is accepted. Otherwise it returns -1 and
** leaves *port exactly as it was.
**
** - s is NULL, or port is NULL: returns -1.
** Very long digit strings must be handled without overflow.
*/

int	parse_port(const char *s, int *port);

#endif
