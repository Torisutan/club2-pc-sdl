// The file name is in the exe. See pvs.h for the names.
#include "mclevel/pvs.h"

#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/viewport.h"
#include "mcgame/mcdata.h"
#include "mclevel/citymodel.h"
#include "mclevel/instcitymodel.h"
#include "mclevel/level.h"
#include "vector/mathutil.h"


// 0x00523320
void mcPVS::Reset()
{
	if (Rows[0])
		delete Rows[0];
	Rows[0] = 0;
	NumRows[0] = 0;
	RowsDistance[0] = 10.0f;
	Unknown0007[0] = false;
	SpeedFactors[0] = 0.0f;
	Unknown000C = false;
	if (CurrentRace.NumPlayers > 1 && !CurrentRace.Unknown159) {
		MinDrawDistance = 500.0f;
		MaxDrawDistance = 900.0f;
	} else {
		MinDrawDistance = 650.0f;
		MaxDrawDistance = 1100.0f;
	}
}

// 0x00523390
void mcPVS::MakeRows(int view, float distance)
{
	float cellSize = CellSize;
	float distance2 = distance * distance;
	if (RowsDistance[view] != distance) {
		RowsDistance[view] = distance;
		int count = (int)((distance + distance) / CellSize) - 1;
		delete Rows[view];
#line 160
		Rows[view] = NEW char[count * 2];
		char *rows = Rows[view];
		for (int i = 0; i < count; i++) {
			int row = i - (count - 1) / 2;
			float z = row * cellSize;
			*rows++ = (char)(sqrtf(distance2 - z * z) * (1.0f / cellSize));
			*rows++ = (char)row;
		}
		NumRows[view] = count;
	}
}

// 0x00523480
void mcPVS::FreeCells()
{
	if (Cells) {
		for (int i = 0; i < LEVEL->NumCells; i++) {
			if (Cells[i].CityModels)
				delete Cells[i].CityModels;
			if (Cells[i].InstModels)
				delete Cells[i].InstModels;
		}
		delete Cells;
		delete CityModels;
		delete InstModels;
	}
}

// 0x00523510
int mcPVS::GetCell(int x, int z) const
{
	if (x >= 0 && x <= LEVEL->CellsX && z >= 0 && z <= LEVEL->CellsZ)
		return LEVEL->CellsX * z + x;
	return -1;
}

// 0x00523550
void mcPVS::ClearView(int view)
{
	int i;
	for (i = 0; i < NumCityModels[view]; i++)
		VisibleCityModels[view][i]->InViews.Clear(view);
	NumCityModels[view] = 0;
	for (i = 0; i < NumReflectionCityModels[view]; i++)
		ReflectionCityModels[view][i]->InViews.Clear(view);
	NumReflectionCityModels[view] = 0;
	for (i = 0; i < NumInstModels[view]; i++)
		VisibleInstModels[view][i]->InViews.Clear(view);
	NumInstModels[view] = 0;
	for (i = 0; i < NumReflectionInstModels[view]; i++)
		ReflectionInstModels[view][i]->InViews.Clear(view);
	NumReflectionInstModels[view] = 0;
}

// 0x00523660
void mcPVS::AddCell(int view, int x, int z)
{
	int index = LEVEL->CellsX * z + x;
	if (index >= 0 && index < LEVEL->NumCells) {
		mcCityModel **cityModels = Cells[index].CityModels;
		int count = Cells[index].NumCityModels;
		int i;
		for (i = 0; i < count; i++) {
			mcCityModel *model = cityModels[i];
			if (!model->InViews.IsSet(view)) {
				if (model->IsInView() & 1) {
					VisibleCityModels[view][NumCityModels[view]] = model;
					NumCityModels[view]++;
					model->InViews.Set(view);
				}
			}
		}
		mcInstCityModel **instModels = Cells[index].InstModels;
		int instCount = Cells[index].NumInstModels;
		for (i = 0; i < instCount; i++) {
			mcInstCityModel *model = instModels[i];
			if (!model->InViews.IsSet(view)) {
				int visible = model->IsInView();
				if (visible && (visible & 1)) {
					VisibleInstModels[view][NumInstModels[view]] = model;
					NumInstModels[view]++;
					model->InViews.Set(view);
				}
			}
		}
	}
}


// 0x005237B0
float mcPVS::GetCellData(int x, int z, const unsigned short *&data) const
{
	data = 0;
	int cell = GetCell(x, z);
	if (cell >= LEVEL->NumCells)
		return -9999.0f;
	const unsigned char *p = CellData[cell];
	if (!p)
		return -9999.0f;
	if (!HasHeights) {
		unsigned char count = *p++;
		while (count) {
			int length = *p;
			p += 3;
			count -= length & 0x7f;
		}
		if ((int)p & 1)
			p++;
		data = (const unsigned short *)p;
		return 9999.0f;
	}
	float height = *(const float *)p;
	p += sizeof(float);
	data = (const unsigned short *)p;
	return height;
}

// 0x00523830
void mcPVS::SetFrameRate(int rate)
{
	Unknown0020 = 17.0f;
	Unknown0024 = 20.0f;
	if (rate > 0) {
		float scale = 60.0f / rate;
		Unknown0020 = 17.0f * scale;
		Unknown0024 = 20.0f * scale;
	}
}

// 0x00523870
mcPVS::mcPVS()
{
	CellData = 0;
	Loaded = false;
	Unknown0005 = true;
	Cells = 0;
	InstModels = 0;
	CityModels = 0;
	Unknown0008 = 5.0f;
	MinDrawDistance = 650.0f;
	MaxDrawDistance = 1100.0f;
	SetFrameRate(30);
	Unknown002C = 10.0f;
	Unknown0028 = 40.0f;
	int view, i;
	for (view = 0; view < 1; view++) {
		NumCityModels[view] = 0;
		for (i = 0; i < MAX_ACTIVE_CITY_MODELS; i++)
			VisibleCityModels[view][i] = 0;
		NumInstModels[view] = 0;
		for (i = 0; i < MAX_ACTIVE_INST_MODELS; i++)
			VisibleInstModels[view][i] = 0;
		NumReflectionCityModels[view] = 0;
		for (i = 0; i < MAX_REFLECTION_CITY_MODELS; i++)
			ReflectionCityModels[view][i] = 0;
		NumReflectionInstModels[view] = 0;
		for (i = 0; i < MAX_ACTIVE_REFLECTION_INST_MODELS; i++)
			ReflectionInstModels[view][i] = 0;
	}
	Unknown000C = true;
	for (view = 0; view < 1; view++) {
		Rows[view] = 0;
		DrawDistances[view] = 800.0f;
		SlowFrames[view] = 0;
		RowsDistance[view] = 10.0f;
		SpeedFactors[view] = 0.0f;
		MakeRows(view, 800.0f);
	}
}

// 0x00523940
mcPVS::~mcPVS()
{
	FreeCells();
	if (!CurrentRace.UseResources) {
		if (CellData)
			delete CellData;
	}
	delete Rows[0];
}

// 0x00523980
void mcPVS::AddCells(int view, int x, int z)
{
	char *rows = Rows[view];
	float radius = CellSize * 0.70711f;
	for (int i = 0; i < NumRows[view]; i++) {
		int width = *rows++;
		int cellZ = *rows++ + z;
		for (int cellX = -width; cellX <= width; cellX++) {
			Vector3 center;
			LEVEL->GetCellCenter(x + cellX, cellZ, center);
			Vector4 sphere;
			sphere.Set(center, radius);
			if (!gfxPipeline::m_Viewport->IsSphereOutside(sphere))
				AddCell(view, x + cellX, cellZ);
		}
	}
}

// What is in a cell, while the lists are made.
struct pvsNode {
	pvsNode *Next;
	mcCityModel *Model;
};

// 0x00523A70
void mcPVS::InitCells()
{
	enum { MAX_NODES = 28000 };
	int numCityModels = 0;
	int numInstModels = 0;
	int i, j, x, z;
	for (i = 0; i < LEVEL->NumHoods; i++) {
		numCityModels += LEVEL->Hoods[i].NumUnique;
		numInstModels += LEVEL->Hoods[i].NumInstances;
	}
	if (numCityModels)
#line 630
		CityModels = NEW mcCityModel *[numCityModels];
	if (numInstModels)
#line 632
		InstModels = NEW mcInstCityModel *[numInstModels];
#line 635
	Cells = NEW Cell[LEVEL->NumCells];
#line 637
	pvsNode *nodes = NEW pvsNode[MAX_NODES];
	int numCells = LEVEL->NumCells;
#line 639
	pvsNode **lists = NEW pvsNode *[numCells];
	for (i = 0; i < LEVEL->NumCells; i++)
		lists[i] = 0;

	int numNodes = 0;
	int index = 0;
	for (i = 0; i < LEVEL->NumHoods; i++) {
		for (j = 0; j < LEVEL->Hoods[i].NumUnique; j++) {
			mcCityModel *model = LEVEL->Hoods[i].Unique[j];
			for (x = model->MinX; x <= model->MaxX; x++) {
				for (z = model->MinZ; z <= model->MaxZ; z++) {
					int cell = GetCell(x, z);
					pvsNode *next = lists[cell];
					lists[cell] = &nodes[numNodes++];
					lists[cell]->Next = next;
					lists[cell]->Model = model;
				}
			}
			CityModels[index++] = model;
		}
	}
	index = 0;
	for (i = 0; i < LEVEL->NumCells; i++) {
		short count = 0;
		pvsNode *node;
		for (node = lists[i]; node; node = node->Next)
			count++;
		Cell &cell = Cells[i];
		cell.NumCityModels = count;
#line 690
		cell.CityModels = NEW mcCityModel *[count];
		j = 0;
		for (node = lists[i]; node; node = node->Next)
			cell.CityModels[j++] = node->Model;
	}

	for (i = 0; i < LEVEL->NumCells; i++)
		lists[i] = 0;
	numNodes = 0;
	for (i = 0; i < LEVEL->NumHoods; i++) {
		for (j = 0; j < LEVEL->Hoods[i].NumInstances; j++) {
			mcInstCityModel *model = LEVEL->Hoods[i].Instances[j];
			for (x = model->MinX; x <= model->MaxX; x++) {
				for (z = model->MinZ; z <= model->MaxZ; z++) {
					int cell = GetCell(x, z);
					pvsNode *next = lists[cell];
					lists[cell] = &nodes[numNodes++];
					lists[cell]->Next = next;
					lists[cell]->Model = model;
				}
			}
			InstModels[index++] = model;
		}
	}
	for (i = 0; i < LEVEL->NumCells; i++) {
		short count = 0;
		pvsNode *node;
		for (node = lists[i]; node; node = node->Next)
			count++;
		Cell &cell = Cells[i];
		cell.NumInstModels = count;
#line 752
		cell.InstModels = NEW mcInstCityModel *[count];
		j = 0;
		for (node = lists[i]; node; node = node->Next)
			cell.InstModels[j++] = (mcInstCityModel *)node->Model;
	}
	delete lists;
	delete nodes;
}

// 0x00523F00
bool mcPVS::Load()
{
	char folder[256];
	formatf(folder, sizeof(folder), "city/%s", LEVEL->GetName());
	if (CurrentRace.UseResources) {
		CellData = (unsigned char **)FUN_00614ef0(folder, MAKE_MAGIC('P', 'V', 'S', '0'));
		if (!CellData)
			return false;
		HasHeights = *(char *)CellData == '9';
		CellData += 2;
	} else {
		Stream *file = ASSETP->Open(folder, LEVEL->GetName(), "pvc", false, true);
		if (!file) {
			Warningf("could not load pvs %s.pvc\n", LEVEL->GetName());
			return false;
		}
		int size = file->Size() - 8;
#line 223
		CellData = (unsigned char **)NEW char[size];
		char version;
		file->Read(&version, 1);
		HasHeights = version == '9';
		file->Read(CellData, 3);
		file->Read(CellData, 4);
		file->Read(CellData, size);
		file->Close();
		unsigned char **cell = CellData;
		for (int i = 0; i < LEVEL->NumCells; i++) {
			if (*cell)
				*cell = (unsigned char *)CellData + (int)*cell;
			cell++;
		}
	}
	Loaded = true;
	InitCells();
	return true;
}

// 0x00524060
void mcPVS::UpdateCameraPosition(int view, const Vector3 &position)
{
	bool isEmpty = !Unknown0005;
	if (!Loaded)
		return;
	if (!LEVEL->IsInside(position))
		return;
	int x, z;
	LEVEL->GetCell(position, x, z);
	CameraX[view] = x;
	CameraZ[view] = z;
	const unsigned short *data;
	float height = GetCellData(x, z, data);
	if ((height + Unknown0008 < position.y && Unknown000C) || !Unknown0005)
		data = 0;
	const unsigned short *models = data;
	ClearView(view);
	if (!models) {
		isEmpty = true;
	} else {
		int numCityModels = *models++;
		int numInstModels = *models++;
		const unsigned short *extra = 0;
		const unsigned short *extraModels;
		int numExtraCityModels = 0;
		int numExtraInstModels = 0;
		if (numCityModels & 0x8000) {
			numCityModels &= 0x7fff;
			GetCellData(x - 1, z, extra);
			if (extra) {
				extraModels = extra;
				numExtraCityModels = *extraModels++;
				numExtraInstModels = *extraModels++;
			}
		}
		if (!numCityModels && !numInstModels && !numExtraCityModels && !numExtraInstModels) {
			isEmpty = true;
		} else {
			// The upper half of the array holds the numbers of the models for now.
			unsigned short *indices = (unsigned short *)&VisibleInstModels[view][MAX_ACTIVE_INST_MODELS / 2];
			int count = 0;
			for (; numCityModels; numCityModels--) {
				unsigned short index = *models++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					indices[count++] = index++;
				} while (run--);
			}
			int i = 0;
			int sorted = count;
			for (; numExtraCityModels; numExtraCityModels--) {
				unsigned short index = *extraModels++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					while (i < sorted && indices[i] < index)
						i++;
					if (i >= sorted || indices[i] != index)
						indices[count++] = index;
					else
						indices[i++] = 0xffff;
					index++;
				} while (run--);
			}
			if (count > MAX_ACTIVE_CITY_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_CITY_MODELS from %d to at least %d\n", MAX_ACTIVE_CITY_MODELS, count);
			for (i = 0; i < count; i++) {
				unsigned short index = indices[i];
				if (index != 0xffff) {
					mcCityModel *model = CityModels[index];
					int visibility = model->GetVisibility(100.0f);
					if (visibility) {
						if (visibility & mcCullable::VISIBLE) {
							VisibleCityModels[view][NumCityModels[view]] = model;
							NumCityModels[view]++;
						}
						if (visibility & mcCullable::NEAR_CAMERA) {
							if (NumReflectionCityModels[view] < MAX_REFLECTION_CITY_MODELS) {
								ReflectionCityModels[view][NumReflectionCityModels[view]] = model;
								NumReflectionCityModels[view]++;
							}
						}
					}
				}
			}

			count = 0;
			for (; numInstModels; numInstModels--) {
				unsigned short index = *models++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					indices[count++] = index++;
				} while (run--);
			}
			i = 0;
			sorted = count;
			for (; numExtraInstModels; numExtraInstModels--) {
				unsigned short index = *extraModels++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					while (i < sorted && indices[i] < index)
						i++;
					if (i >= sorted || indices[i] != index)
						indices[count++] = index;
					else
						indices[i++] = 0xffff;
					index++;
				} while (run--);
			}
			if (count > MAX_ACTIVE_INST_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_INST_MODELS from %d to at least %d\n", MAX_ACTIVE_INST_MODELS, count);
			mcInstCityModel **visible = VisibleInstModels[view];
			mcInstCityModel **reflection = ReflectionInstModels[view];
			for (i = 0; i < count; i++) {
				unsigned short index = indices[i];
				if (index != 0xffff) {
					mcInstCityModel *model = InstModels[index];
					if (!model) {
						Errorf("mcPVS::UpdateCameraPosition - NULL model");
					} else {
						int visibility = model->GetVisibility(100.0f);
						if (visibility) {
							if (visibility & mcCullable::VISIBLE)
								*visible++ = model;
							if (visibility & mcCullable::NEAR_CAMERA) {
								if (NumReflectionInstModels[view] < MAX_ACTIVE_REFLECTION_INST_MODELS) {
									NumReflectionInstModels[view]++;
									*reflection++ = model;
								}
							}
						}
					}
				}
			}
			NumInstModels[view] = visible - VisibleInstModels[view];
			if (NumReflectionInstModels[view] > MAX_ACTIVE_REFLECTION_INST_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_REFLECTION_INST_MODELS from %d to atleast %d\n", MAX_ACTIVE_REFLECTION_INST_MODELS, NumReflectionInstModels[view]);
		}
	}

	if (isEmpty) {
		MakeRows(view, DrawDistances[view]);
		AddCells(view, x, z);
		float milliseconds = datTimeManager::GetSeconds() * 1000.0f;
		if (milliseconds > Unknown0024) {
			SlowFrames[view]++;
			if (SlowFrames[view] > 4) {
				DrawDistances[view] -= Unknown0028;
				if (DrawDistances[view] < MinDrawDistance)
					DrawDistances[view] = MinDrawDistance;
				MakeRows(view, DrawDistances[view]);
			}
		} else if (milliseconds < Unknown0020) {
			if (SlowFrames[view])
				SlowFrames[view]--;
			if (!SlowFrames[view]) {
				SlowFrames[view] = 10;
				DrawDistances[view] += Unknown002C;
				if (DrawDistances[view] > MaxDrawDistance)
					DrawDistances[view] = MaxDrawDistance;
				MakeRows(view, DrawDistances[view]);
			}
		}
	} else {
		SlowFrames[view] = 0;
		DrawDistances[view] = Lerp(SpeedFactors[view], MaxDrawDistance, MinDrawDistance);
	}
	Unknown0007[view] = isEmpty;
}

