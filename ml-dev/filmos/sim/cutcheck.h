/* The simulator only (its Makefile gives this file to every source): a text written into fewer
 * bytes than it needs is listed in the text trace (FOS_TEXT_TRACE, fitcheck.py's "bytes"). A
 * translation is longer than its English, in bytes more than in letters: Thai takes three a letter. */
#ifndef SIM_CUTCHECK_H
#define SIM_CUTCHECK_H
#include <stdio.h>
#include <stddef.h>
int sim_snprintf(const char *file, int line, char *b, size_t n, const char *fmt, ...) __attribute__((format(printf, 5, 6)));
#undef snprintf
#define snprintf(b, n, ...) sim_snprintf(__FILE__, __LINE__, b, n, __VA_ARGS__)
#endif
