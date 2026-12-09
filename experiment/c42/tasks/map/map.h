#ifndef MAP_H
# define MAP_H

# include <stddef.h>

/*
** A hash map from strings to ints, with separate chaining and a FIXED
** number of buckets chosen at creation (the map never resizes). Each
** bucket holds a linked list of entries. The caller owns the map and
** must release it with map_free.
**
** map_new   returns an empty map with n_buckets buckets (count is 0),
**           or NULL if n_buckets is 0 or an allocation fails. When it
**           fails nothing is leaked.
** map_set   stores value under key. The map keeps its own copy of the
**           key: the caller may change or free its string afterwards.
**           If the key already exists its value is replaced, count does
**           not change and no allocation is needed. Otherwise a new
**           entry is added and count grows by one.
**           Returns 0 on success, -1 if m or key is NULL or an
**           allocation fails. On failure the map is left exactly as it
**           was (count unchanged, nothing leaked, all old keys still
**           there with their values) and can still be used.
** map_get   looks key up. If it exists, returns 0 and stores its value
**           in *out. out may be NULL: then it only reports whether the
**           key exists. Returns -1 if the key is not present or if m or
**           key is NULL; on -1, *out is left unchanged.
** map_free  frees every entry, every key copy, the bucket array and the
**           map itself. NULL is allowed.
**
** count is the number of distinct keys stored. Keys are compared by
** content (the whole string), case-sensitively. The empty string "" is
** a valid key. Any int may be stored as a value. Which bucket a key goes
** to is up to the implementation; with n_buckets == 1 every key lands in
** the same bucket and the map must still work.
*/

typedef struct s_entry
{
	char			*key;
	int				value;
	struct s_entry	*next;
}	t_entry;

typedef struct s_map
{
	t_entry	**buckets;
	size_t	n_buckets;
	size_t	count;
}	t_map;

t_map	*map_new(size_t n_buckets);
int		map_set(t_map *m, const char *key, int value);
int		map_get(const t_map *m, const char *key, int *out);
void	map_free(t_map *m);

#endif
