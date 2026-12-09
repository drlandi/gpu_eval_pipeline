#ifndef QUEUE_H
# define QUEUE_H

# include <stddef.h>

/*
** A first in, first out queue of ints, stored as a ring buffer that
** grows as needed (no fixed maximum size).
** The caller owns the queue and must release it with queue_free.
**
** The elements live in data as a ring buffer: element number i (0 is
** the oldest) is at data[(head + i) % capacity]. size is the number of
** stored elements. When the queue is full and a value is pushed, the
** buffer must grow, and the elements must keep their order even if they
** were wrapped around the end of the buffer. The initial capacity is up
** to the implementation. The judge only uses the public functions below
** (it may read q->size, the number of stored elements).
**
** queue_new  returns a new empty queue, or NULL if allocation fails
**            (in that case nothing is leaked).
** queue_push puts value at the back. Returns 0 on success, -1 on failure
**            (NULL queue or allocation failure). On failure the queue is
**            left exactly as it was, keeps its old contents and can
**            still be used (a later push or pop works normally).
** queue_pop  removes the oldest value and stores it in *out. Returns 0
**            on success, -1 if the queue is empty or q or out is NULL.
**            On failure the queue and *out are left unchanged.
** queue_free frees the queue and everything it owns. NULL is allowed.
**
** Values come out in the order they went in. Any int may be stored,
** including negative values, INT_MIN and INT_MAX.
*/

typedef struct s_queue
{
	int		*data;
	size_t	head;
	size_t	size;
	size_t	capacity;
}	t_queue;

t_queue	*queue_new(void);
int		queue_push(t_queue *q, int value);
int		queue_pop(t_queue *q, int *out);
void	queue_free(t_queue *q);

#endif
