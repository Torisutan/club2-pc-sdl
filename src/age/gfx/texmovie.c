// The file name is in the exe.
#include "gfx/texmovie.h"
#include "gfx/texture.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/callback.h"
#include "data/hash.h"
#include "data/random.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include <stdio.h>
#include <string.h>


extern datCallbackArray ResetCallbacks;

// #line gives an allocation its original line number, which the exe holds.

HashTable MovieHash(101);
gfxTextureMovie *gfxTextureMovie::sm_First;              // 0x0085ADD8
static const char *MovieFolder = "texture";              // our name

// 0x005F1960
void gfxTextureMovie::Load(const char *name)
{
	Stream *stream = ASSETP->Open(MovieFolder, name, "movie", false, true);
	if (stream) {
		datTokenizer tokenizer(name, stream);
		char token[64];
		while (tokenizer.GetToken(token, sizeof(token))) {
			if (!strcmp(token, "rate"))
				SecondsPerFrame = 1.0f / tokenizer.GetFloat();
			if (!strcmp(token, "loopbackwardrandom"))
				Flags |= LoopBackwardRandom;
			if (!strcmp(token, "random"))
				Flags |= RandomOrder;
			if (!strcmp(token, "rock"))
				Flags |= Rock;
		}
		stream->Close();
	}
}

// 0x005F1A60
void gfxSetTextureMovieFolder(const char *folder)
{
	MovieFolder = folder;
}

// 0x005F1A70
void gfxPruneTextureMovies()
{
	int count = MovieHash.FUN_00612770(0);
	count += MovieHash.FUN_00612770(0);
	if (count)
		Displayf("Pruned %d NULL entries in texture movie hashtable", count);
}

// 0x005F1AA0
void gfxTextureMovie::AddClient(gfxTexture **client, bool randomStart)
{
	if (randomStart)
#line 561
		Clients = NEW Client(client, Clients, LocalRandom.irand(0, FrameCount - 1));
	else
#line 563
		Clients = NEW Client(client, Clients, 0);
}

// 0x005F1B50
void gfxTextureMovie::Update(float seconds)
{
	Time += seconds;
	while (Time >= SecondsPerFrame) {
		if (Flags & RandomOrder)
			Frame = LocalRandom.irand(0, FrameCount - 1);
		else if (Flags & Rock) {
			int next = Frame;
			if (Flags & Forward) {
				next++;
				if (next == FrameCount) {
					Frame = FrameCount - 2;
					Flags &= ~Forward;
				} else
					Frame = next;
			} else {
				next--;
				if (next < 0) {
					Frame = 1;
					Flags |= Forward;
				} else
					Frame = next;
			}
		} else if (Flags & LoopBackwardRandom) {
			int next = Frame;
			if (Flags & Forward) {
				next++;
				if (next > Last) {
					Frame = Last;
					First = LocalRandom.irand(0, Last);
					Flags &= ~Forward;
				} else
					Frame = next;
			} else {
				next--;
				if (next < First) {
					Frame = First;
					Last = LocalRandom.irand(First, FrameCount - 1);
					Flags |= Forward;
				} else
					Frame = next;
			}
		} else if (++Frame == FrameCount)
			Frame = 0;
		Time -= SecondsPerFrame;
	}

	if (Frame != ShownFrame) {
		ShownFrame = Frame;
		for (Client *client = Clients; client; client = client->Next) {
			gfxTexture *texture = Frames[(client->Offset + Frame) % FrameCount];
			if (texture)
				texture->AddRef();
			if (*client->Texture)
				(*client->Texture)->Release();
			*client->Texture = texture;
		}
	}
}

// 0x005F1D20
gfxTextureMovie::~gfxTextureMovie()
{
	while (Clients) {
		Client *next = Clients->Next;
		delete Clients;
		Clients = next;
	}
	for (int i = 0; i < FrameCount; i++)
		Frames[i]->Release();
	if (Name)
		MovieHash.Delete(Name);
	delete[] Frames;
	delete[] Name;
}

// 0x005F1DB0
void gfxTextureMovie::UpdateAll(float seconds)
{
	for (gfxTextureMovie *movie = sm_First; movie; movie = movie->Next)
		movie->Update(seconds);
}

// 0x005F1DE0
void gfxTextureMovie::FreeIfClient(gfxTexture **texture)
{
	for (gfxTextureMovie **movie = &sm_First; *movie; movie = &(*movie)->Next)
		for (Client **client = &(*movie)->Clients; *client; client = &(*client)->Next)
			if ((*client)->Texture == texture) {
				Client *nextClient = (*client)->Next;
				delete *client;
				*client = nextClient;
				if (!(*movie)->Clients) {
					Warningf("gfxTextureMovie::FreeIfClient - last client gone, freeing textures for '%s'", (*movie)->Name);
					gfxTextureMovie *nextMovie = (*movie)->Next;
					delete *movie;
					*movie = nextMovie;
				}
				return;
			}
}

// 0x005F1E70
void gfxTextureMovie::KillAll()
{
	while (sm_First) {
		gfxTextureMovie *next = sm_First->Next;
		delete sm_First;
		sm_First = next;
	}
}

// 0x005F1EB0
gfxTextureMovie::gfxTextureMovie(const char *name, int frameCount)
{
#line 434
	Name = StringDuplicate(name, __FILE__, __LINE__);
	Next = sm_First;
#line 436
	Frames = NEW gfxTexture *[frameCount];
	Clients = 0;
	FrameCount = frameCount;
	Frame = 0;
	Time = 0.0f;
	Unknown24 = 0;
	Unknown28 = 0;
	Flags = Forward;
	First = 0;
	Last = frameCount - 1;
	if (!sm_First)
		ResetCallbacks.Add(datCallback(KillAll));
	sm_First = this;
	SecondsPerFrame = 1.0f / 30.0f;
}

// 0x005F1F60
gfxTextureMovie::gfxTextureMovie(const gfxTextureMovie &movie)
{
#line 495
	Name = StringDuplicate(movie.Name, __FILE__, __LINE__);
	Next = sm_First;
	Clients = 0;
	FrameCount = movie.FrameCount;
	Frame = movie.Frame;
	Time = movie.Time;
	Flags = movie.Flags;
	First = movie.First;
	Last = movie.Last;
	Unknown24 = movie.Unknown24;
	Unknown28 = movie.Unknown28;
#line 507
	Frames = NEW gfxTexture *[FrameCount];
	for (int i = 0; i < FrameCount; i++)
		Frames[i] = movie.Frames[i];
	if (!sm_First)
		ResetCallbacks.Add(datCallback(KillAll));
	sm_First = this;
	SecondsPerFrame = 1.0f / 30.0f;
}

// 0x005F2040
gfxTextureMovie *gfxGetTextureMovie(gfxTexture **client, const char *name, bool mipmaps, bool quiet, bool copy)
{
	char textureName[128];
	FUN_006149c0(textureName, name);
	*client = gfxGetTexture(textureName, mipmaps, true);
	if (*client)
		return 0;

	char movieName[132];
	strcpy(movieName, textureName);
	gfxTextureMovie *movie = 0;
	if (MovieHash.Access(movieName, (const void **)&movie)) {
		if (movie) {
			if (copy)
#line 133
				movie = NEW gfxTextureMovie(*movie);
			movie->AddClient(client, false);
		}
		return movie;
	}

	int count = 0;
	int step = 1;
	datArgParser::Get("texframeskip", 0, step);
	gfxTexture *frames[128];
	for (; count < 128; count++) {
		char frameName[128];
		sprintf(frameName, "%s-%04d", textureName, step * count + 1);
		frames[count] = gfxGetTexture(frameName, mipmaps, true);
		if (!frames[count])
			break;
	}
	if (!count) {
		MovieHash.Insert(textureName, 0);
		if (!quiet)
			Warningf("Texture '%s' not found.", textureName);
		return 0;
	}

#line 209
	movie = NEW gfxTextureMovie(textureName, count);
	for (int i = 0; i < count; i++)
		movie->Frames[i] = frames[i];
	movie->Load(textureName);
	MovieHash.Insert(movieName, movie);
	*client = frames[0];
	if (*client)
		(*client)->AddRef();
	movie->AddClient(client, false);
	return movie;
}
