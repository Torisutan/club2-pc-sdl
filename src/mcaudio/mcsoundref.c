#include "mcaudio/mcsoundref.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcsoundfxarea.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/new.h"
#include "data/string.h"
#include "data/tokenizer.h"

#include <stdio.h>
#include <string.h>


// 0x005311C0
mcSoundRef::mcSoundRef()
{
	Name = 0;
	FileName = 0;
	Sound = 0;
}

// 0x005311E0
mcSoundRef::~mcSoundRef()
{
	delete[] Name;
	delete[] FileName;
	if (Sound) {
		for (int i = 0; i < Sound->NumSounds; i++) {
			const char *name = Sound->Sounds[i];
			if (!strncmp(name, "Sequence:", 9))
				AUDIOMGR->RemoveSequence(name);
		}
	}
	delete Sound;
}

// 0x00531340
void mcSoundRef::Load(datBaseTokenizer &tokenizer, const char *path)
{
	tokenizer.MatchToken("sound_ref");

	char name[256];
	if (tokenizer.GetToken(name, sizeof(name))) {
#line 91
		Name = StringDuplicate(name, __FILE__, __LINE__);
		FileName = NEW char[strlen(name) + strlen(path) + 2];
		sprintf(FileName, "%s\\%s", path, name);

		tokenizer.MatchToken("{");
		int numBounds = 1;
		if (tokenizer.CheckToken("numBounds:"))
			numBounds = tokenizer.GetInt();
		Bounds.SetCount(numBounds);
		for (int i = 0; i < numBounds; i++) {
			tokenizer.MatchToken("bounds:");
			tokenizer.GetVector(Bounds[i]);
		}
		tokenizer.MatchToken("}");

#line 109
		Sound = NEW mcSoundFxArea;
		Sound->Control.SetCount(Bounds.GetCount());
		for (int j = 0; j < Bounds.GetCount(); j++) {
			const Vector4 &bound = Bounds[j];
			Vector3 center;
			center.x = bound.x;
			center.y = bound.y;
			center.z = bound.z;
			Sound->Control.SetArea(j, center, 10.0f, 11.0f);
		}
		Sound->Init(0, FileName);
		Sound->SetGroup(AUDIOMGR->AmbientGroup);
		if (!Sound->MaxSounds) {
			delete Sound;
			Sound = 0;
			return;
		}
		if (Sound) {
			for (int k = 0; k < Sound->NumSounds; k++) {
				const char *sound = Sound->Sounds[k];
				if (!strncmp(sound, "Sequence:", 9))
					AUDIOMGR->AddSequence(sound, 0);
			}
		}
	}
}

// 0x00531020
void mcSoundRef::Stop()
{
	if (Sound)
		Sound->Stop();
}

// 0x00531030
void mcSoundRef::Update()
{
	if (Sound)
		Sound->Update();
}

// 0x00531270
mcSoundRefs::mcSoundRefs()
{
}

// 0x00531290
mcSoundRefs::~mcSoundRefs()
{
}

// 0x005316D0
void mcSoundRefs::Load(datBaseTokenizer &tokenizer, const char *path, int count)
{
	if (!AUDIOMGR)
		return;
	Refs.SetCount(count);
	for (int i = 0; i < count; i++)
		Refs[i].Load(tokenizer, path);
}

// 0x005310C0
void mcSoundRefs::Stop()
{
	for (int i = 0; i < Refs.GetCount(); i++)
		Refs[i].Stop();
}

// 0x005310F0
void mcSoundRefs::Update()
{
	for (int i = 0; i < Refs.GetCount(); i++)
		Refs[i].Update();
}
