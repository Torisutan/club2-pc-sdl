// The file name is ours, see the header.
#include "mcgame/controlledambient.h"

#include "data/tokenizer.h"


// 0x00497930
void mcControlledAmbient::Load(datBaseTokenizer &tokenizer)
{
	Load(tokenizer, "ControlledAmbient", "NumAmbientPathNode");
}

// 0x00497950
int mcControlledAmbient::LoadPathType(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckIToken("LoopPath"))
		return PATH_LOOP;
	if (tokenizer.CheckIToken("ToAndFroPath"))
		return PATH_TO_AND_FRO;
	tokenizer.CheckIToken("StartToEndPath");
	return PATH_START_TO_END;
}

// 0x00497A90
void mcControlledAmbient::LoadProperties(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("Properties");
	tokenizer.GetToken(Model, sizeof(Model));
	Unknown80 = tokenizer.GetInt() > 0;
	Unknown82 = tokenizer.GetInt() > 0;
	Unknown81 = tokenizer.GetInt() > 0;
	Speed = tokenizer.GetFloat();
	SameSpeed = tokenizer.GetInt() > 0;
	if (tokenizer.CheckIToken("MotionPathType"))
		PathType = LoadPathType(tokenizer);
}

// 0x00497B30
float mcControlledAmbient::GetSpeed(int node) const
{
	if (SameSpeed)
		return Speed;
	return Speeds[node];
}

// 0x00497B60
float mcControlledAmbient::GetHeightOffset(int node) const
{
	return HeightOffsets[node];
}

// 0x00497C10
mcControlledAmbient::mcControlledAmbient()
{
	Model[0] = 0;
	Unknown80 = true;
	Unknown81 = true;
	Unknown82 = true;
	SameSpeed = true;
	Positions.Clear();
	Directions.Clear();
	Speeds.Clear();
	HeightOffsets.Clear();
	PathType = PATH_START_TO_END;
}

// 0x00497D20
mcControlledAmbient::~mcControlledAmbient()
{
}

// 0x00497D60
void mcControlledAmbient::LoadPath(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	Positions.Resize(count);
	Directions.Resize(count);
	Speeds.Resize(count);
	if (tokenizer.CheckIToken("HasPathHeightOffset"))
		HeightOffsets.Resize(count);
	for (int i = 0; i < count; i++) {
		Positions.Append();
		Directions.Append();
		tokenizer.GetVector(Positions[i]);
		tokenizer.GetVector(Directions[i]);
		Speeds.Append(tokenizer.GetFloat());
		if (tokenizer.CheckIToken("HeightOffset"))
			HeightOffsets.Append(tokenizer.GetFloat());
	}
}

// 0x00497F00
void mcControlledAmbient::Load(datBaseTokenizer &tokenizer, const char *name, const char *nodesName)
{
	Positions.Clear();
	Directions.Clear();
	Speeds.Clear();
	HeightOffsets.Clear();
	tokenizer.MatchIToken(name);
	tokenizer.MatchToken("{");
	tokenizer.MatchIToken("PosDir");
	tokenizer.GetVector(Position);
	tokenizer.GetVector(Direction);
	LoadProperties(tokenizer);
	tokenizer.MatchIToken(nodesName);
	LoadPath(tokenizer);
	tokenizer.MatchToken("}");
}
