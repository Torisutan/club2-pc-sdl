#ifndef DATA_UNICODE_H
#define DATA_UNICODE_H

#include <stdlib.h>
#include <string.h>
#include <wchar.h>

// Name: age/string/unicode.h in mc2hook (MIT).
wchar_t *WStringDuplicate(const wchar_t *string);

// Widens size characters. Our name. The exe has a copy that is not inlined at 0x004056F0.
inline wchar_t *AsciiToUnicode(wchar_t *dest, const char *src, int size)
{
	for (int i = 0; i < size; i++)
		dest[i] = src[i] & 0xff;
	return dest;
}

// The other direction. Our name; not inlined at 0x00405730.
inline char *UnicodeToAscii(char *dest, const wchar_t *src, int size)
{
	for (int i = 0; i < size; i++)
		dest[i] = (char)src[i];
	return dest;
}

// Temporary copies of strings in the other width, which live as long as the function or block that says USES_UNICODE. Our names.
// The exe puts them on the stack with _alloca, like A2W of ATL. That fails where one is made among the arguments of a call that also
// passes an object by value: the compiler may have begun to build the arguments there.
class datStringCopies {
public:
	datStringCopies() { Last = 0; }
	~datStringCopies()
	{
		while (Last) {
			Copy *previous = Last->Previous;
			free(Last);
			Last = previous;
		}
	}

	wchar_t *Widen(const char *string)
	{
		int size = string ? (int)strlen(string) + 1 : 0;
		return string ? AsciiToUnicode((wchar_t *)Add(size * sizeof(wchar_t)), string, size) : 0;
	}
	char *Narrow(const wchar_t *string)
	{
		int size = string ? (int)wcslen(string) + 1 : 0;
		return string ? UnicodeToAscii((char *)Add(size), string, size) : 0;
	}

private:
	struct Copy {
		Copy *Previous;
	};

	void *Add(size_t size)
	{
		Copy *copy = (Copy *)malloc(sizeof(Copy) + size);
		copy->Previous = Last;
		Last = copy;
		return copy + 1;
	}

	datStringCopies(const datStringCopies &);
	void operator=(const datStringCopies &);

	Copy *Last;
};

#define USES_UNICODE datStringCopies stringCopies
#define UNICODE_COPY(string) stringCopies.Widen(string)
#define ASCII_COPY(string) stringCopies.Narrow(string)

#endif
