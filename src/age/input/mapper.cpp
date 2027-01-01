// Names: see mapper.h.
#include "mapper.h"
#include "joystick.h"
#include "keyboard.h"
#include "mouse.h"
#include "pad.h"
#include "dinput8.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"


static const char *MapExtension = "pcmap";	// our name
static unsigned char Frame;			// our name

// 0x00605140
ioMapper::ioMapper()
{
	Port = 0;
	Count = 0;
}

// 0x00605150
void ioMapper::Map(int source, unsigned int parameter, ioValue *value)
{
	Sources[Count] = source;
	Parameters[Count] = parameter;
	Values[Count] = value;
	value->Clear();
	Count++;
}

// 0x00605190
void ioMapper::Map(int source, unsigned int parameter1, unsigned int parameter2, ioValue *value)
{
	Map(source, parameter1, value);
	Map(source, parameter2, value);
}

// 0x006051C0
void ioMapper::Update()
{
	Frame++;
	for (int i = 0; i < Count; i++) {
		ioValue *value = Values[i];
		if (value->Frame != Frame) {
			value->LastValue = value->Value;
			value->Value = 0;
			value->Frame = Frame;
		}
	}

	for (int i = 0; i < Count; i++) {
		int source = Sources[i];
		unsigned int parameter = Parameters[i];
		unsigned char value = 0;

		switch (source) {
		case KEY:
			value = ioKeyboard::KeyDown(parameter) ? 255 : 0;
			// Alt and tab leave the game
			if (value && parameter == DIK_TAB && (ioKeyboard::KeyPressed(DIK_LMENU) || ioKeyboard::KeyPressed(DIK_RMENU)))
				value = 0;
			break;
		case MOUSE_POSITION:
			if (parameter == 0)
				value = (unsigned char)(ioMouse::m_X * ioMouse::m_InvWidth * 255.0f);
			else if (parameter == 1)
				value = (unsigned char)(ioMouse::m_Y * ioMouse::m_InvHeight * 255.0f);
			break;
		case MOUSE_MOVE:
			if (parameter == 0)
				value = ioMouse::m_dX + 128;
			else if (parameter == 1)
				value = ioMouse::m_dY + 128;
			break;
		case MOUSE_ALL_BUTTONS:
			value = (ioMouse::m_Buttons & parameter) == parameter ? 255 : 0;
			break;
		case MOUSE_WHEEL:
			if (ioMouse::m_HasWheel) {
				if (parameter == 0)
					value = ioMouse::m_dZ > 0 ? 255 : 0;
				else if (parameter == 1)
					value = ioMouse::m_dZ < 0 ? 255 : 0;
			}
			break;
		case MOUSE_ANY_BUTTON:
			value = (ioMouse::m_Buttons & parameter) ? 255 : 0;
			break;
		case PAD_ALL_BUTTONS:
			value = (ioPad::PADS[Port].Buttons & parameter) == parameter ? 255 : 0;
			break;
		case PAD_ANY_BUTTON:
			value = (ioPad::PADS[Port].Buttons & parameter) ? 255 : 0;
			break;
		case NOTHING:
			value = 0;
			break;
		case PAD_AXIS:
			if (parameter == 0)
				value = ioPad::PADS[Port].LeftX;
			else if (parameter == 1)
				value = ioPad::PADS[Port].LeftY;
			else if (parameter == 2)
				value = ioPad::PADS[Port].RightX;
			else if (parameter == 3)
				value = ioPad::PADS[Port].RightY;
			break;
		case JOYSTICK_BUTTON:
			value = ioJoystick::STICKS[Port].ButtonStates[parameter];
			break;
		case JOYSTICK_AXIS:
			value = ioJoystick::STICKS[Port].Axes[parameter] >> 8;
			break;
		case JOYSTICK_POV: {
			int pov = ioJoystick::STICKS[Port].Povs[parameter >> 2];
			if (pov != -1) {
				switch (parameter & 3) {
				case 0:
					value = pov > 27000 || pov < 9000 ? 255 : 0;
					break;
				case 1:
					value = pov > 0 && pov < 18000 ? 255 : 0;
					break;
				case 2:
					value = pov > 9000 && pov < 27000 ? 255 : 0;
					break;
				case 3:
					value = pov > 18000 ? 255 : 0;
					break;
				}
			}
			break;
		}
		}

		if (Values[i]->Value < value)
			Values[i]->Value = value;
	}
}

// 0x00605510
bool ioMapper::Load(Stream *stream, int version)
{
	int magic, fileVersion, count;

	stream->Read(&magic, sizeof(magic));
	stream->Read(&fileVersion, sizeof(fileVersion));
	stream->Read(&count, sizeof(count));
	if (magic != MAGIC || fileVersion != version || count != Count) {
		Errorf("ioMapper::Load - bad version or different number of ioValues");
		return false;
	}

	for (int i = 0; i < count; i++) {
		stream->Read(&Sources[i], sizeof(Sources[i]));
		stream->Read(&Parameters[i], sizeof(Parameters[i]));
		stream->Read(Values[i], sizeof(*Values[i]));
	}
	Count = count;
	return true;
}

// 0x006055D0
bool ioMapper::Save(Stream *stream, int version)
{
	int magic = MAGIC;

	stream->Write(&magic, sizeof(magic));
	stream->Write(&version, sizeof(version));
	stream->Write(&Count, sizeof(Count));
	for (int i = 0; i < Count; i++) {
		stream->Write(&Sources[i], sizeof(Sources[i]));
		stream->Write(&Parameters[i], sizeof(Parameters[i]));
		stream->Write(Values[i], sizeof(*Values[i]));
	}
	return true;
}

// 0x00605660
bool ioMapper::Load(const char *name, int version)
{
	Stream *stream = ASSETP->Open(name, MapExtension, false, true);
	if (stream) {
		bool result = Load(stream, version);
		stream->Close();
		return result;
	}
	return false;
}

// 0x006056B0
bool ioMapper::Save(const char *name, int version)
{
	Stream *stream = ASSETP->Create(name, MapExtension, false);
	if (stream) {
		bool result = Save(stream, version);
		stream->Close();
		return result;
	}
	return false;
}
