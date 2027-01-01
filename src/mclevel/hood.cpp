#include "mclevel/hood.h"
#include <stdlib.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "gfx/image.h"
#include "gfx/model.h"
#include "mclevel/citymodel.h"
#include "mclevel/instcitymodel.h"
#include "mclevel/level.h"


// 0x005246B0
void mcHood::Init(const char *name)
{
#line 51
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x005246D0
void mcHood::Destroy()
{
	int i;
	for (i = 0; i < NumInstances; i++)
		delete Instances[i];
	delete[] Instances;
	Instances = 0;
	for (i = 0; i < NumUnique; i++)
		delete Unique[i];
	delete[] Unique;
	Unique = 0;
}

// 0x00524750
void mcHood::LoadCpvs(const char *path, int *unknown)
{
	int i;
	for (i = 0; i < NumUnique; i++)
		Unique[i]->LoadCpvs(path, unknown);
	for (i = 0; i < NumInstances; i++)
		Instances[i]->LoadCpvs(path, unknown);
}

// 0x005247B0
void mcHood::FreeCpvs()
{
	int i;
	for (i = 0; i < NumUnique; i++)
		Unique[i]->FreeCpvs();
	for (i = 0; i < NumInstances; i++)
		Instances[i]->FreeCpvs();
}

// 0x00524800
void mcHood::SetNumUnique(int count)
{
#line 290
	Unique = NEW mcCityModel *[count];
	NumUnique = count;
	for (int i = 0; i < count; i++) {
#line 296
		Unique[i] = NEW mcCityModel;
	}
}

// 0x00524870
void mcHood::SetNumInstances(int count)
{
#line 306
	Instances = NEW mcInstCityModel *[count];
	NumInstances = count;
	for (int i = 0; i < count; i++) {
#line 312
		Instances[i] = NEW mcInstCityModel;
	}
}

// 0x005248E0
mcHood::~mcHood()
{
	FreeCpvs();
	Destroy();
	delete[] Name;
}

// 0x00524900
void mcHood::Load(const char *path)
{
	Stream *file = ASSETP->Open(path, Name, "hood", false, true);
	if (!file)
		Quitf("missing hood: %s/%s", path, Name);
	datTokenizer tokenizer(Name, file);
	char token[256];
	while (tokenizer.GetToken(token, sizeof(token))) {
		if (strcmp("name:", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp(Name, token) != 0)
				Quitf("error: expecting to load hood %s, but it is called %s", Name, token);
		} else if (strcmp("num_unique_components:", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			NumUnique = atoi(token);
			if (NumUnique >= 0)
				SetNumUnique(NumUnique);
		} else if (strcmp("num_instance_components:", token) == 0) {
			tokenizer.GetToken(token, sizeof(token));
			NumInstances = atoi(token);
			if (NumInstances >= 0)
				SetNumInstances(NumInstances);
		} else if (strcmp("unique_component", token) == 0) {
			int modelHeap = gfxModelHeap;
			int imageHeap = gfxImageHeap;
			gfxModelHeap = 11;
			gfxImageHeap = 10;
			tokenizer.GetToken(token, sizeof(token));
			int index = atoi(token);
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp("{", token) != 0)
				Quitf("error parsing %s", Name);
			tokenizer.MatchToken("name:");
			tokenizer.GetToken(token, sizeof(token));
			mcCityModel *model = Unique[index];
			model->Init(LEVEL->PropFolder, token);
			Vector3 min, max;
			tokenizer.MatchToken("emin");
			tokenizer.GetVector(min);
			tokenizer.MatchToken("emax");
			tokenizer.GetVector(max);
			model->SetBounds(min, max);
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp("}", token) != 0)
				Quitf("error parsing %s", Name);
			gfxModelHeap = modelHeap;
			gfxImageHeap = imageHeap;
		} else if (strcmp("instance_component", token) == 0) {
			int modelHeap = gfxModelHeap;
			int imageHeap = gfxImageHeap;
			gfxModelHeap = 9;
			gfxImageHeap = 8;
			tokenizer.GetToken(token, sizeof(token));
			int index = atoi(token);
			tokenizer.MatchToken("{");
			char type[256];
			tokenizer.MatchToken("type:");
			tokenizer.GetToken(type, sizeof(type));
			char owner[256];
			tokenizer.MatchToken("owner:");
			tokenizer.GetToken(owner, sizeof(owner));
			char extension[256];
			tokenizer.MatchToken("extension:");
			tokenizer.GetToken(extension, sizeof(extension));
			mcInstCityModel *model = Instances[index];
			model->Init(LEVEL->PropFolder, type, owner, extension);
			Matrix34 matrix;
			tokenizer.GetVector(matrix.a);
			tokenizer.GetVector(matrix.b);
			tokenizer.GetVector(matrix.c);
			tokenizer.GetVector(matrix.d);
			model->SetMatrix(matrix);
			Vector3 min, max;
			tokenizer.MatchToken("emin");
			tokenizer.GetVector(min);
			tokenizer.MatchToken("emax");
			tokenizer.GetVector(max);
			model->SetBounds(min, max);
			tokenizer.GetToken(token, sizeof(token));
			if (strcmp("}", token) != 0)
				Quitf("error parsing %s", Name);
			gfxModelHeap = modelHeap;
			gfxImageHeap = imageHeap;
		}
	}
	file->Close();
}

// LINK merged what follows with functions of other files.
// 0x00599B80
mcHood::mcHood()
{
	Name = 0;
	NumUnique = 0;
	Unique = 0;
	NumInstances = 0;
	Instances = 0;
}
