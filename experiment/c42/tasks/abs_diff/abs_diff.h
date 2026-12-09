#ifndef ABS_DIFF_H
# define ABS_DIFF_H

/*
** abs_diff returns the distance between a and b: the larger one minus the
** smaller one, as an unsigned int. It must be exact for every pair of
** int values, including INT_MIN and INT_MAX (no overflow).
*/

unsigned int	abs_diff(int a, int b);

#endif
