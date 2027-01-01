// mcPVS, UpdateCameraPosition and the file name pvs.h are in the messages of the exe. The member names are ours.
#ifndef MCLEVEL_PVS_H
#define MCLEVEL_PVS_H

class Vector3;
class mcCityModel;
class mcInstCityModel;

// Which parts of the city are drawn from where the camera is.
class mcPVS {
public:
	enum { MAX_ACTIVE_CITY_MODELS = 200, MAX_ACTIVE_INST_MODELS = 3000, MAX_REFLECTION_CITY_MODELS = 50, MAX_ACTIVE_REFLECTION_INST_MODELS = 700 };

	mcPVS();                                             // 0x00523870
	~mcPVS();                                            // 0x00523940

	bool Load();                                         // 0x00523F00
	void Reset();                                        // 0x00523320
	void SetFrameRate(int rate);                         // 0x00523830
	void UpdateCameraPosition(int view, const Vector3 &position);	// 0x00524060

	// The parts of the city in a cell.
	struct Cell {
		short NumCityModels;                         // +0x00
		short NumInstModels;                         // +0x02
		mcCityModel **CityModels;                    // +0x04
		mcInstCityModel **InstModels;                // +0x08
	};

	unsigned char **CellData;                            // +0x0000, what is seen from each cell, from a .pvc file
	bool Loaded;                                         // +0x0004
	bool Unknown0005;
	bool HasHeights;                                     // +0x0006, the data of a cell begins with one, a guess
	bool Unknown0007[1];                                 // +0x0007, for each view: there is no data for where the camera is, a guess
	float Unknown0008;                                   // +0x0008, 5
	bool Unknown000C;                                    // +0x000C, true from the start of the race on
	float DrawDistances[1];                              // +0x0010, for each view
	float MinDrawDistance;                               // +0x0014
	float MaxDrawDistance;                               // +0x0018
	int SlowFrames[1];                                   // +0x001C, for each view, a guess
	float Unknown0020;                                   // +0x0020, milliseconds of a frame
	float Unknown0024;
	float Unknown0028;                                   // +0x0028, 40
	float Unknown002C;                                   // +0x002C, 10
	Cell *Cells;                                         // +0x0030, for each cell of the level
	int CameraX[1];                                      // +0x0034, the cell of the camera of each view
	int CameraZ[1];                                      // +0x0038
	// What each view sees. The enum has the numbers that the messages have.
	int NumCityModels[1];                                // +0x003C
	mcCityModel *VisibleCityModels[1][MAX_ACTIVE_CITY_MODELS];	// +0x0040
	int NumReflectionCityModels[1];                      // +0x0360
	mcCityModel *ReflectionCityModels[1][MAX_ACTIVE_REFLECTION_INST_MODELS];	// +0x0364, only 50 are used
	int NumInstModels[1];                                // +0x0E54
	mcInstCityModel *VisibleInstModels[1][MAX_ACTIVE_INST_MODELS];	// +0x0E58
	int NumReflectionInstModels[1];                      // +0x3D38
	mcInstCityModel *ReflectionInstModels[1][MAX_ACTIVE_REFLECTION_INST_MODELS];	// +0x3D3C
	mcCityModel **CityModels;                            // +0x482C, all of the city
	mcInstCityModel **InstModels;                        // +0x4830
	int NumRows[1];                                      // +0x4834, of Rows
	char *Rows[1];                                       // +0x4838, the cells around a view: for each row half its width and its place
	float RowsDistance[1];                               // +0x483C, the distance that Rows is for
	float SpeedFactors[1];                               // +0x4840, for each view: 0 to 1, a fast camera sees less far

private:
	void MakeRows(int view, float distance);             // 0x00523390
	void FreeCells();                                    // 0x00523480
	int GetCell(int x, int z) const;                     // 0x00523510, -1 for outside
	void ClearView(int view);                            // 0x00523550
	void AddCell(int view, int x, int z);                // 0x00523660, what is seen of it
	float GetCellData(int x, int z, const unsigned short *&data) const;	// 0x005237B0
	void AddCells(int view, int x, int z);               // 0x00523980, those around the camera
	void InitCells();                                    // 0x00523A70
};

#endif
