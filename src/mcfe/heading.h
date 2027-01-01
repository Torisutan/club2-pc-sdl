// The class name is that of its base in the exe. The file name and the names are ours.
#ifndef MCFE_HEADING_H
#define MCFE_HEADING_H

#include "mcui/heading.h"

// The title of a page in the colors of the front end.
class mcFeHeading : public mcUiHeading {
public:
	mcFeHeading(const char *name, const char *text, int priority);
	~mcFeHeading();

	virtual void Update();

	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }

private:
	bool IgnoresMessageMode;             // +0xC0
};

#endif
