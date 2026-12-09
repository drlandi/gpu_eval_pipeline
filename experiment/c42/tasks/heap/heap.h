#ifndef HEAP_H
# define HEAP_H

# include <stddef.h>

/*
** A min-heap of ints with a FIXED capacity chosen when it is created
** (it never grows). The caller owns the heap and must release it with
** heap_free.
**
** data[0] to data[size - 1] hold a binary min-heap: the children of
** index i are 2i + 1 and 2i + 2, and the smallest value is at index 0.
** The caller may read size; everything else is private.
**
** heap_new  returns a new empty heap that can hold capacity values, or
**           NULL if capacity is 0 or allocation fails. If it fails
**           part-way it must free what it already allocated.
** heap_push inserts value. Returns 0 on success, -1 if h is NULL or the
**           heap is full (size == capacity). On failure the heap is left
**           unchanged.
** heap_pop  removes the smallest value and stores it in *out. Returns 0
**           on success, -1 if h is NULL, out is NULL or the heap is
**           empty. On failure the heap and *out are left unchanged.
** heap_free frees the heap and everything it owns. NULL is allowed.
**
** Successive pops return the values in non-decreasing order. Equal
** values are allowed (each copy is stored and popped once). Any int may
** be stored, including negative values, INT_MIN and INT_MAX.
*/

typedef struct s_heap
{
	int		*data;
	size_t	size;
	size_t	capacity;
}	t_heap;

t_heap	*heap_new(size_t capacity);
int		heap_push(t_heap *h, int value);
int		heap_pop(t_heap *h, int *out);
void	heap_free(t_heap *h);

#endif
