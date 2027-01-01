// The name is ours.
#ifndef DATA_QSORT_H
#define DATA_QSORT_H

#include <stddef.h>

void ageQsort(void *a, size_t n, size_t es, int (*cmp)(const void *, const void *));

#endif
