#ifndef MAT_MUL_H
# define MAT_MUL_H

# include <stddef.h>

/*
** Matrix multiplication. A matrix is passed as a t_mat: a pointer to its
** ints, stored row by row (row-major), and its size. Element (r, c) is
** data[r * cols + c].
**
** mat_mul returns a newly allocated matrix of long long (malloc or
** calloc, the caller frees it), stored row by row, with a->rows rows and
** b->cols columns, equal to the matrix product a x b:
**     result(r, c) = sum over k of a(r, k) * b(k, c)
** It is computed exactly in long long: the product of two ints always
** fits in a long long (INT_MIN * INT_MIN is 2^62), and sums may be far
** larger than an int.
**
** mat_mul returns NULL if:
** - a or b is NULL;
** - a->cols != b->rows (the product is not defined);
** - a->rows is 0 or b->cols is 0 (the result would be empty);
** - the size a->rows * b->cols * sizeof(long long) does not fit in a
**   size_t. This is checked BEFORE allocating and before reading any
**   data: the dimensions may be huge while the data arrays are tiny;
** - the allocation fails.
**
** If a->cols and b->rows are both 0 (inner dimension zero) and the result
** is not empty, the result is a matrix of a->rows x b->cols zeros and the
** data pointers are never read (they may be NULL).
**
** The input matrices are never modified.
*/

typedef struct s_mat
{
	const int	*data;
	size_t		rows;
	size_t		cols;
}	t_mat;

long long	*mat_mul(const t_mat *a, const t_mat *b);

#endif
