#ifndef PARSE_DURATION_H
# define PARSE_DURATION_H

# include <stddef.h>

/*
** parse_duration reads a duration written as hours, minutes and seconds
** from the string s and stores the number of seconds in *seconds.
** The text must have this form:
**     [<digits>h][<digits>m][<digits>s]
** that is up to three components, in this order (hours, then minutes,
** then seconds), each at most once, and at least one component. A
** component is one or more decimal digits followed by its unit letter,
** which must be lowercase: 'h', 'm' or 's'. Nothing else is allowed (no
** spaces, no sign, no other characters before, between or after).
** Leading zeros are allowed. The number of a component is NOT limited
** to 59. The value is hours * 3600 + minutes * 60 + seconds.
**   "0s" gives 0, "5m00s" gives 300, "1h02m05s" gives 3725,
**   "90s" gives 90, "75m" gives 4500, "2h" gives 7200,
**   "1h30s" gives 3630, "1h90m" gives 9000.
**
** It returns 0 when the text is accepted. Otherwise it returns -1 and
** leaves *seconds exactly as it was. Errors are:
** - s is NULL, or seconds is NULL, or s is empty,
** - a wrong format: units in the wrong order ("5s1m"), a unit twice
**   ("1m2m"), a number without unit ("15", "1h05"), a unit without
**   number ("h", "m5s"), an upper-case unit ("1H"), a space, a sign or
**   any other character ("1h 2m", "+5s", "5sx", "1.5s"),
** - the total (or any number, or any product, or any sum on the way) does
**   not fit in an unsigned long. There is no wraparound: the largest
**   value 18446744073709551615 (on a 64-bit machine) is accepted
**   ("18446744073709551615s"), one more is an error
**   ("18446744073709551616s"). Very long digit strings must be handled
**   without overflow.
*/

int	parse_duration(const char *s, unsigned long *seconds);

#endif
