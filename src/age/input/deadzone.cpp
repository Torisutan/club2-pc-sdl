// The file name is ours: the two functions lie between input.cpp and joystick.cpp.
#include "deadzone.h"


// 0x006048F0
float AddDeadZone(float value, float zone)
{
	if (value > zone)
		return (value - zone) / (1.0f - zone);
	if (value < -zone)
		return (value + zone) / (1.0f - zone);
	return 0.0f;
}

// 0x00604950
float AddDeadZone(float value)
{
	return AddDeadZone(value, 0.1f);
}
