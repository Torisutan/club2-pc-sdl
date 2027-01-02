#ifndef DATA_STRING_H
#define DATA_STRING_H

char *StringDuplicate(const char *string, const char *file, int line);

void NormalizePath(char *dest, const char *src);
void StringCopy(char *dest, const char *src, int size);

#endif
