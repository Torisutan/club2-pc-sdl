#ifndef DATA_UNICODE_H
#define DATA_UNICODE_H

#include <stdlib.h>
#include <string.h>

// A wide character has 16 bits on every system (-fshort-wchar where the compiler would take 32), as in the files and packets of the game.
// The C library of other systems than Windows cannot read such strings, so these take the place of its functions. Name of the first:
// age/string/unicode.h in mc2hook (MIT); the others are ours.
static_assert(sizeof(wchar_t) == 2, "compile with -fshort-wchar");
wchar_t *WStringDuplicate(const wchar_t *string);
int WStringLength(const wchar_t *string);
void WStringCopy(wchar_t *dest, const wchar_t *src);
void WStringCopy(wchar_t *dest, const wchar_t *src, int size);           // as strncpy: fills with 0, and a string too long has no end
void WStringAppend(wchar_t *dest, const wchar_t *src);
int WStringCompare(const wchar_t *a, const wchar_t *b);
const wchar_t *WStringFind(const wchar_t *string, wchar_t character);    // 0 if it is not there
void WStringFormat(wchar_t *dest, const wchar_t *format, ...);           // knows %s, a wide string, %d and %%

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
		int size = string ? (int)WStringLength(string) + 1 : 0;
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
