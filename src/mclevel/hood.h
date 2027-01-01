// The file name is hood.cpp. All other names are ours.
#ifndef MCLEVEL_HOOD_H
#define MCLEVEL_HOOD_H

class mcCityModel;
class mcInstCityModel;

// A part of the city.
class mcHood {
public:
	mcHood();                                            // 0x00599B80, merged by LINK with phLinkedBody's
	~mcHood();                                           // 0x005248E0

	void Init(const char *name);                         // 0x005246B0
	void Load(const char *path);                         // 0x00524900
	void Destroy();                                      // 0x005246D0
	void LoadCpvs(const char *path, int *unknown);       // 0x00524750
	void FreeCpvs();                                     // 0x005247B0

	const char *Name;                                    // +0x00
	int NumUnique;                                       // +0x04, models that are there once
	mcCityModel **Unique;                                // +0x08
	int NumInstances;                                    // +0x0C, and those that share their type with others
	mcInstCityModel **Instances;                         // +0x10

private:
	void SetNumUnique(int count);                        // 0x00524800
	void SetNumInstances(int count);                     // 0x00524870
};

#endif
