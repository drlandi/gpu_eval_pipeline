#ifndef SLIST_H
# define SLIST_H

# include <stddef.h>

/*
** A sorted singly linked list of ints. The list is always in ascending
** order (smallest value first); equal values are allowed. An empty list
** is a NULL head pointer. The caller owns the list and must release it
** with slist_free. The judge may walk the list through ->value and
** ->next to check its order and length.
**
** slist_insert  allocates one node with malloc and links it in the
**               right place: at the head, in the middle, at the end,
**               or into an empty list (*head == NULL). Returns 0 on
**               success, -1 if head is NULL or the allocation fails.
**               On failure the list is left exactly as it was.
** slist_pop_min removes and frees the first node (the smallest value)
**               and stores its value in *out. Returns 0 on success, -1
**               if head is NULL, *head is NULL (empty list) or out is
**               NULL. On failure the list and *out are left unchanged.
** slist_free    frees every node of the list. NULL is allowed.
**
** Any int may be stored, including negative values, INT_MIN and INT_MAX.
*/

typedef struct s_slist
{
	int				value;
	struct s_slist	*next;
}	t_slist;

int		slist_insert(t_slist **head, int value);
int		slist_pop_min(t_slist **head, int *out);
void	slist_free(t_slist *head);

#endif
