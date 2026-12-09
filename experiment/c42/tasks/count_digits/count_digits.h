#ifndef COUNT_DIGITS_H
# define COUNT_DIGITS_H

/*
** count_digits returns how many decimal digits the number n has when
** written without a sign: 0 has 1 digit, -45 has 2, 100 has 3.
** It must work for every long value, including LONG_MIN.
*/

int	count_digits(long n);

#endif
