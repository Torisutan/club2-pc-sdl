// Names: gfxTextureMovie in the Midtown Madness 2 linker map, FreeIfClient in a message in the exe, sm_First and MovieHash from
// fireboyd78. The others are ours.
#ifndef GFX_TEXMOVIE_H
#define GFX_TEXMOVIE_H

class gfxTexture;

// Textures that follow each other in time. Those that use it are clients: the pointers it changes.
class gfxTextureMovie {
public:
	gfxTextureMovie(const char *name, int frameCount);
	gfxTextureMovie(const gfxTextureMovie &movie);
	~gfxTextureMovie();

	static void UpdateAll(float seconds);
	static void KillAll();
	// client was given to gfxGetTextureMovie. Frees the movie if there are no others.
	static void FreeIfClient(gfxTexture **client);

	void Load(const char *name);
	void AddClient(gfxTexture **client, bool randomStart);
	void Update(float seconds);

	enum { LoopBackwardRandom = 1, RandomOrder = 2, Forward = 4, Rock = 8 };

	struct Client {
		Client(gfxTexture **texture, Client *next, int offset)
		{
			Texture = texture;
			Next = next;
			Offset = offset;
		}
		~Client() {}

		gfxTexture **Texture;                            // +0x00
		Client *Next;                                    // +0x04
		int Offset;                                      // +0x08, how many frames it is ahead
	};

	char *Name;                                          // +0x00
	gfxTextureMovie *Next;                               // +0x04
	gfxTexture **Frames;                                 // +0x08
	Client *Clients;                                     // +0x0C
	unsigned char FrameCount;                            // +0x10
	unsigned char Frame;                                 // +0x11
	unsigned char First;                                 // +0x12, for LoopBackwardRandom: where it turns
	unsigned char Last;                                  // +0x13
	unsigned int Flags;                                  // +0x14
	float Time;                                          // +0x18
	float SecondsPerFrame;                               // +0x1C
	short ShownFrame;                                    // +0x20
	int Unknown24;                                       // +0x24
	int Unknown28;                                       // +0x28

	static gfxTextureMovie *sm_First;
};

// Loads a texture, or a movie if there is none with this name, into client. Returns the movie or 0. quiet: no warning if there is
// neither. copy: the movie does not run together with others of the same name.
gfxTextureMovie *gfxGetTextureMovie(gfxTexture **client, const char *name, bool mipmaps, bool quiet, bool copy);

void gfxPruneTextureMovies();
void gfxSetTextureMovieFolder(const char *folder);

#endif
