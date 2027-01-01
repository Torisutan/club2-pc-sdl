#include "mchud/popupmgr.h"

#include "core/new.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "mcgame/mcdata.h"
#include "mchud/hud.h"
#include "mchud/popup.h"


mcPopupMgr *POPUPMGR;

// 0x00498560
void mcPopupMgr::Destroy()
{
	delete POPUPMGR;
	POPUPMGR = 0;
}

// 0x00498580
void mcPopupMgr::DeleteList(mcPopup *list)
{
	while (list) {
		mcPopup *next = list->Next;
		delete list;
		list = next;
	}
}

// 0x004985B0
void mcPopupMgr::DrawBackground()
{
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	gfxRenderState::SetColorWrite(true, false);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxPipeline::SetViewport(gfxPipeline::VP);
	gfxRenderState::SetTexture(0);
	gfxDrawRect(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0, 0, 0, 0,
		PackColor(BackgroundColor.x, BackgroundColor.y, BackgroundColor.z, BackgroundColor.w), 0, 0, 0);
	gfxPipeline::SetViewport(viewport);
}

// 0x00498680
bool mcPopupMgr::IsInList(mcPopup *popup, mcPopup **list)
{
	if (*list == popup)
		return true;
	for (mcPopup *p = *list; p; p = p->Next)
		if (popup == p)
			return true;
	return false;
}

// 0x004986B0
void mcPopupMgr::Remove(mcPopup *popup, mcPopup **list)
{
	if (IsInList(popup, list)) {
		if (*list == popup)
			*list = popup->Previous ? popup->Previous : popup->Next;
		if (popup->Next)
			popup->Next->Previous = popup->Previous;
		if (popup->Previous)
			popup->Previous->Next = popup->Next;
		popup->Previous = 0;
		popup->Next = 0;
	}
}

// 0x00498720
void mcPopupMgr::Add(mcPopup *popup, mcPopup **list, bool front)
{
	if (!IsInList(popup, list)) {
		if (*list) {
			if (front)
				(*list)->Previous = popup;
			else
				(*list)->Next = popup;
		}
		if (front) {
			popup->Next = *list;
			popup->Previous = 0;
			*list = popup;
		} else {
			popup->Previous = *list;
			popup->Next = 0;
			*list = popup;
		}
	}
}

// 0x00498790
void mcPopupMgr::Update()
{
	if (OpenList)
		OpenList->Update();
}

// 0x004987A0
void mcPopupMgr::FileIO(datParser &parser)
{
	parFileIO::FileIO(parser);
	parser.AddValue("BackgroundColor", &BackgroundColor);
	parser.AddValue("RegularTextColor", &RegularTextColor);
	parser.AddValue("SelectedTextColor", &SelectedTextColor);
	parser.AddValue("SelectedTextFadedOutColor", &SelectedTextFadedOutColor);
	parser.AddValue("HeadingColor", &HeadingColor);
	parser.AddValue("Scale", &Scale);
	mcPopup::FileIO(parser);
}

// 0x00498840
mcPopupMgr::~mcPopupMgr()
{
	DeleteList(FreeList);
	DeleteList(ClosedList);
	DeleteList(OpenList);
}

// 0x00498870
const char *mcPopupMgr::GetClassName()
{
	return "mcPopupMgr";
}

// LINK merged this with the same function of the classes of the HUD.
// 0x004A24E0
const char *mcPopupMgr::GetDirName()
{
	return hudHud::GetTuneDirName();
}

// 0x00498880
mcPopup *mcPopupMgr::Allocate(char player)
{
	mcPopup *popup = FreeList;
	Remove(popup, &FreeList);
	Add(popup, &ClosedList, true);
	UsedCount++;
	popup->SelectFirst();
	popup->Player = player;
	popup->Used = true;
	popup->SetFont("popup", false);
	return popup;
}

// 0x004988E0
void mcPopupMgr::Open(mcPopup *popup, bool deactivate)
{
	if (!popup->Active)
		popup->SelectFirst();
	Remove(popup, &ClosedList);
	if (OpenList)
		OpenList->Active = !deactivate;
	Add(popup, &OpenList, false);
	popup->Active = true;
}

// 0x00498940
void mcPopupMgr::Close(mcPopup *popup)
{
	Remove(popup, &OpenList);
	if (OpenList)
		OpenList->Active = true;
	Add(popup, &ClosedList, true);
	popup->Active = false;
}

// 0x00498980
void mcPopupMgr::Free(mcPopup *popup, mcPopup **list)
{
	if (popup->Used) {
		if (list)
			Remove(popup, list);
		else if (popup->Active)
			Remove(popup, &OpenList);
		else
			Remove(popup, &ClosedList);
		if (OpenList)
			OpenList->Active = true;
		Add(popup, &FreeList, true);
		popup->Reset();
		UsedCount--;
	}
}

// 0x004989F0
void mcPopupMgr::Draw(bool unknown)
{
	mcPopup *popup = OpenList;
	if (popup && popup->Active) {
		if (!popup->Unknown04 && !CurrentRace.Unknown159)
			DrawBackground();
		popup->RegularTextColor = RegularTextColor;
		popup->SelectedTextColor = SelectedTextColor;
		popup->SelectedTextFadedOutColor = SelectedTextFadedOutColor;
		popup->HeadingColor = HeadingColor;
		popup->SetScale(Scale);
		popup->Draw(unknown);
	}
}

// 0x00498AC0
mcPopupMgr::mcPopupMgr(int count)
{
	UsedCount = 0;
	OpenList = 0;
	FreeList = 0;
	ClosedList = 0;
	BackgroundColor.Set(0.0f, 1.0f, 0.0f, 0.3f);
	RegularTextColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
	SelectedTextColor.Set(0.0f, 1.0f, 0.0f, 1.0f);
	SelectedTextFadedOutColor.Set(0.0f, 0.4f, 0.0f, 1.0f);
	HeadingColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
	Scale.Set(1.0f, 1.0f);
	Count = count;
#line 43
	mcPopup *last = NEW mcPopup;
	FreeList = last;
	for (int i = 1; i < count; i++) {
#line 49
		mcPopup *popup = NEW mcPopup;
		popup->Previous = last;
		last->Next = popup;
		last = popup;
	}
	mcPopup *popup = Allocate(0);
	Free(popup, &ClosedList);
	SetName("popupmgr");
	Load();
}

// 0x00498BF0
mcPopupMgr *mcPopupMgr::Create(int count)
{
#line 23
	POPUPMGR = NEW mcPopupMgr(count);
	return POPUPMGR;
}
