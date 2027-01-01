// The file name (controllerconfig.cpp) and the class name are in the exe. The other names are ours.
#ifndef MCFE_CONTROLLERCONFIG_H
#define MCFE_CONTROLLERCONFIG_H

#include "mcui/group.h"

class gfxTexture;
class mcFeControllerConfigWidgets;

// The list of all actions with their keys and buttons, which the player can change.
class mcFeControllerConfig : public mcUiGroup {
public:
	mcFeControllerConfig(const char *name, int priority);
	~mcFeControllerConfig();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeControllerConfig"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeControllerConfig", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();

	void SelectFromVariables();                          // empty, one of many at 0x005C3560

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { AxisCount = 8 };

	enum {
		StateFill,                       // the list is not up to date
		StateList,
		StateWaitForInput,               // the next key, button or axis is for the action at the cursor
		StateStartWaiting,
		StateConfirmReset,
		StateConfirmUnmapped
	};

	void SaveAxes();
	bool FindInput(int *source, int *parameter);
	void FillList();
	void Map(int source, int parameter);
	void UpdatePerimeter();

	datRef<mcFeControllerConfigWidgets> Items;           // +0x60
	int Unknown64;                       // +0x64
	gfxTexture *UnmappedTexture;         // +0x68
	gfxTexture *LeftTexture;             // +0x6C
	gfxTexture *RightTexture;            // +0x70
	int State;                           // +0x74
	float Axes[AxisCount];               // +0x78, where they were before the player was asked to move one
	float DelayEnd;                      // +0x98
	float Delay;                         // +0x9C, before the list takes input
	bool HasUnmapped;                    // +0xA0, an action that the game cannot do without has no key
};

#endif
