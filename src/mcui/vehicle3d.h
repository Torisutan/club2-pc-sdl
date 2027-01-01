// The file name (vehicle3d.c), the class names, PrepareForUsage, RenderIcon and the names of the members in the tuning file are in the exe.
// The other names are ours.
#ifndef MCUI_VEHICLE3D_H
#define MCUI_VEHICLE3D_H

#include "mcui/iconbase.h"
#include "vector/vector3.h"

class gfxCubeMap;
class gfxTexture;
class gfxViewport;
class sndBank;
class sndControl;

// Shows the model of a car.
class mcUiVehicle3d : public mcUiIconBase {
public:
	enum { MaxDisplayTypes = 2, MaxVehicles = 40, LightCount = 3 };

	// How to show a car, from the tuning file.
	class DisplayType : public mcUiIconBase::DisplayType {
	public:
		struct Light {
			Vector3 Direction;
			Vector4 DiffuseColor;
		};

		DisplayType();

		virtual void FileIO(datParser &parser, const char *prefix, const char *name, bool colors);

		int Width;                       // +0x44, in pixels
		float FovY;                      // +0x48
		float NearClip;                  // +0x4C
		float FarClip;                   // +0x50
		float AngleY;                    // +0x54
		Vector4 AmbientLight;            // +0x58
		Light Lights[LightCount];        // +0x68
		float OffsetX;                   // +0xBC
		float OffsetY;                   // +0xC0
		float mEnvironmentMapIntensity;  // +0xC4
		Vector4 SmokeColor;              // +0xC8
	};

	// A car, and from where to look at it.
	class VehicleId : public IconId {
	public:
		VehicleId();
		~VehicleId();

		virtual void FileIO(datParser &parser, const char *prefix);

		int DisplayTypeIdx;              // +0x0C
		const char *Name;                // +0x10
		float ViewerHeight;              // +0x14
		float LookAtHeight;              // +0x18
		float ViewerDistance;            // +0x1C
	};

	mcUiVehicle3d(const char *name, int priority);
	~mcUiVehicle3d();

	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiVehicle3d"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiVehicle3d", name)) return true; return mcUiIconBase::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual void PrepareForUsage();
	virtual void Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start);
	virtual bool IsLoaded(int icon, bool current);
	virtual void RenderIcon(int icon, float alpha, bool current);
	virtual void PlayIconSound();
	virtual bool Unknown43();
	virtual float TurnBy(float angle);   // a derived class can add what the player does

	bool IsCurrentLoaded();
	int GetColorCount();                 // of the current car
	int SetColor(int color);
	void SetAmbientLight(const Vector4 &color, int displayType);
	void SetLightColor(int light, const Vector4 &color, int displayType);
	void SetSmokeColor(const Vector4 &color, int displayType);
	int AddDisplayType(const char *name);
	// The set of pictures and the number of the car are those of the option.
	void AddVehicle(int pictures, const char *name, int displayType, int vehicle);

	DisplayType DisplayTypes[MaxDisplayTypes];             // +0x07C
	int DisplayTypeCount;                // +0x22C
	VehicleId Vehicles[MaxVehicles];     // +0x230
	int VehicleCount;                    // +0x730
	gfxViewport *Viewport;               // +0x734
	gfxTexture *ReflectionMap;           // +0x738
	float Angle;                         // +0x73C
	float LastAngle;                     // +0x740, of the car that fades out
	int Color;                           // +0x744
	int LastColor;                       // +0x748
	float DefaultSpin;                   // +0x74C
	const char *SmokeName;               // +0x750, of the widget with the smoke behind the car
	sndControl *Voice;                   // +0x754, says the name of the car
	sndBank *VoiceBank;                  // +0x758

private:
	static gfxTexture *DepthTarget;
	static gfxCubeMap *CubeMap;
	static bool Unknown00695850;
	static gfxTexture *ColorTarget;
	static int InstanceCount;
};

#endif
