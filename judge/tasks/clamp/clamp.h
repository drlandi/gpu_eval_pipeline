#ifndef CLAMP_H
# define CLAMP_H

/*
** clamp returns v limited to the range from lo to hi:
** lo if v is smaller than lo, hi if v is larger than hi, v otherwise.
** If lo is larger than hi, the two bounds are swapped first, as if the
** caller had given them in the other order.
*/

int	clamp(int v, int lo, int hi);

#endif
