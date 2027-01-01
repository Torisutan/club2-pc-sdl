// The vertex colours of a city, all in one vertex buffer. gfxCPVChannel is from a message of the exe, the other names are ours.
#ifndef GFX_CPV_H
#define GFX_CPV_H

struct IDirect3DVertexBuffer9;
class gfxModel;

// The colours of one object.
class gfxCPVChannel {
public:
	gfxCPVChannel();									// at what is used of the buffer
	~gfxCPVChannel() {}

	static gfxCPVChannel *Load(const char *dir, const char *name, const gfxModel *model);	// does not look at the model
	void Release();										// 0x005F9A90

	int Offset;											// in bytes
};

void gfxCreateCpvBuffer(int size);
void gfxFreeCpvBuffer();

extern IDirect3DVertexBuffer9 *gfxCpvBuffer;			// 0x0085B1F0
extern int gfxCpvBufferUsed;

#endif
