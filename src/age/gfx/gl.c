#include "gfx/gl.h"
#include <SDL3/SDL_video.h>
#include <string.h>


#define DEFINE(type, name) type name;
GL_FUNCTIONS(DEFINE)

const char *gfxLoadGl()
{
#define LOAD(type, name) \
	name = (type)SDL_GL_GetProcAddress(#name); \
	if (!name) \
		return #name;
	GL_FUNCTIONS(LOAD)
	return 0;
}

void gfxStreamBuffer::Create(GLenum target)
{
	Target = target;
	Used = 0;
	glGenBuffers(1, &Buffer);
	glBindBuffer(Target, Buffer);
	glBufferData(Target, Size, 0, GL_STREAM_DRAW);
}

void gfxStreamBuffer::Release()
{
	glDeleteBuffers(1, &Buffer);
	Buffer = 0;
}

int gfxStreamBuffer::Write(const void *data, int size, int alignment)
{
	int start = (Used + alignment - 1) / alignment * alignment;
	glBindBuffer(Target, Buffer);
	if (start + size > Size) {
		glBufferData(Target, Size, 0, GL_STREAM_DRAW);	// a new one, the card may still read the old one
		start = 0;
	}
	void *dest = glMapBufferRange(Target, start, size, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT);
	if (dest) {
		memcpy(dest, data, size);
		glUnmapBuffer(Target);
	}
	Used = start + size;
	return start;
}
