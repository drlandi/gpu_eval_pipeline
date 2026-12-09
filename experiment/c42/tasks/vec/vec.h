#ifndef VEC_H
# define VEC_H

# include <stddef.h>

/*
** A growing array of ints (no fixed maximum size).
** The caller owns the vector and must release it with vec_free.
**
** data[0] to data[size - 1] hold the elements, in order. The caller may
** read these two fields; capacity is private to the implementation.
**
** vec_new   returns a new empty vector, or NULL if allocation fails.
**           If it fails part-way it must free what it already allocated.
** vec_insert puts value at position index: the elements from index on
**           move one place up (towards the end). index == size appends.
**           Returns 0 on success, -1 if v is NULL, index > size or
**           allocation fails. On failure the vector is left exactly as
**           it was, keeps its old contents and can still be used.
** vec_erase removes the element at position index: the later elements
**           move one place down. Returns 0 on success, -1 if v is NULL
**           or index >= size. On failure the vector is left unchanged.
** vec_free  frees the vector and everything it owns. NULL is allowed.
**
** Any int may be stored, including negative values and INT_MIN.
*/

typedef struct s_vec
{
	int		*data;
	size_t	size;
	size_t	capacity;
}	t_vec;

t_vec	*vec_new(void);
int		vec_insert(t_vec *v, size_t index, int value);
int		vec_erase(t_vec *v, size_t index);
void	vec_free(t_vec *v);

#endif
