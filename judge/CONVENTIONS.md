# C conventions for this project (42 Norm + compile hygiene)

Follow these rules in every .c file you write.

## Layout
- Indent with TABS, one tab per level. Never use spaces for indentation.
- A function is written as: return type, TAB, name. The opening brace goes
  on its own line. Example: `char\t*str_copy(const char *s)`.
- Maximum 80 columns per line, one instruction per line.
- Maximum 25 lines per function body, maximum 5 functions per file.

## Variables
- Declare ALL variables at the top of the function, before any statement.
- Never assign on the declaration line: declare first, assign later.
- One empty line after the declarations, and NO other empty lines inside a
  function body.
- Maximum 5 variables per function.

## Statements
- Always write `return (value);` with parentheses, and `return ;` for void.
- Forbidden: `for`, `do while`, `switch`, `goto`, the ternary operator `?:`.
  Use `while` loops.
- No assignment inside an `if` or `while` condition.

## Compile hygiene
- Include every header for the libc functions you use: `<stdlib.h>` for
  malloc and free, `<string.h>` for strlen, memcpy and strchr, `<stddef.h>`
  for NULL and size_t. Include the project header with quotes.
- Keep `const`: a pointer into a `const char *` string must itself be
  `const char *`. Never write to a const string.
- Check every malloc, calloc and realloc result before using it.
- Never write `p = realloc(p, n)`: if realloc fails it returns NULL and the
  old block is lost. Put the result in a temporary pointer, check it for
  NULL, and only then update the real pointer and the size or capacity. If it
  fails, leave the structure exactly as it was and return the error value.
- If a function allocates several things and a later allocation fails, free
  what it already allocated before returning the error.
- Do not form pointers before the start of an array (for example
  `s + strlen(s) - 1` when the string can be empty). Use indexes instead.

## Example of a function that follows all rules

```c
#include <stddef.h>

size_t	count_char(const char *s, char c)
{
	size_t	count;
	size_t	i;

	if (s == NULL)
		return (0);
	count = 0;
	i = 0;
	while (s[i] != '\0')
	{
		if (s[i] == c)
			count++;
		i++;
	}
	return (count);
}
```
