#ifndef FORMAT_DURATION_H
# define FORMAT_DURATION_H

# include <stddef.h>

/*
** format_duration returns a newly malloc'd string with the duration of
** `seconds` seconds written in hours, minutes and seconds. The caller
** frees it. There are three formats:
** - seconds >= 3600: "<H>h<MM>m<SS>s"
** - else seconds >= 60: "<M>m<SS>s"
** - else: "<S>s"
** H, M and S are written in decimal without leading zeros. MM and SS are
** always two digits (padded with a zero on the left). M and MM are the
** minutes left after the whole hours (0 to 59), SS and S are the seconds
** left after the whole minutes (0 to 59). Hours are not limited to 24
** and may have many digits. The whole range of unsigned long must work,
** also its largest value.
**   0 gives "0s", 5 gives "5s", 59 gives "59s",
**   60 gives "1m00s", 65 gives "1m05s", 600 gives "10m00s",
**   3599 gives "59m59s", 3600 gives "1h00m00s",
**   3725 gives "1h02m05s", 86400 gives "24h00m00s",
**   360000 gives "100h00m00s".
**
** - allocation failure: returns NULL.
*/

char	*format_duration(unsigned long seconds);

#endif
