#ifndef CALC_H
# define CALC_H

/*
** calc evaluates an integer arithmetic expression given as a string.
**
** Grammar:
**   expression = term { ('+' | '-') term }
**   term       = factor { ('*' | '/') factor }
**   factor     = number | '(' expression ')' | '-' factor
** A number is one or more decimal digits: no sign, no decimal point, no
** hex. Leading zeros are fine ("007" is 7).
** The space character ' ' (and only it) may appear between any two tokens,
** before the first token and after the last one, but never inside a number.
**
** - '+' '-' '*' '/' are left-associative: "1-2-3" is -4, "100/10/5" is 2.
** - '*' and '/' bind tighter than '+' and '-': "1+2*3" is 7.
** - Unary minus is part of the factor after it: "-5" is -5, "--5" is 5,
**   "2*-3" is -6, "-(2+3)" is -5, "-2*3" is -6.
** - There is no unary plus: "+5" is an error.
** - '/' truncates toward zero like C: "7/2" is 3, "-7/2" is -3.
**
**   "1+2*3"      gives 7        "(1+2)*3"    gives 9
**   " 10 / 3 "   gives 3        "2*(3+4)*5"  gives 70
**   "1-2-3"      gives -4       "100/10/5"   gives 2
**
** All arithmetic is exact, on long. If a number literal, or any
** intermediate result of '+', '-', '*', '/' or unary minus, does not fit
** in a long, that is an error. For example LONG_MIN / -1 and -LONG_MIN
** overflow. The literal 9223372036854775808 does not fit in a long, so
** LONG_MIN can only be reached as an intermediate result, for example
** "-9223372036854775807-1".
**
** calc returns 0 and stores the value in *result on success.
** calc returns -1 and leaves *result unchanged on any error:
** - an empty expression, or one with only spaces;
** - a syntax error: a missing operand ("1+", "*2", "1+*2"), "1 2", "()",
**   "(1", "1)", "1+2)", an unknown character ("1+a"), a space inside a
**   number, a unary plus;
** - a division by zero, also inside a sub-expression: "5/(3-3)";
** - an overflow, as described above;
** - expr or result is NULL.
** Parentheses nested up to 1000 levels deep must work. An expression of
** 10000 terms like "1+1+1+...+1" must work too. Deeper nesting is not
** specified.
*/

int	calc(const char *expr, long *result);

#endif
