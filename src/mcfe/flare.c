// The file name is ours.
#include "mcfe/flare.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"


// 0x004455E0
mcFeFlare::~mcFeFlare()
{
	if (StarTexture)
		gfxReleaseTexture(StarTexture);
	if (GlowTexture)
		gfxReleaseTexture(GlowTexture);
}

// 0x004456C0
void mcFeFlare::Update()
{
	float time = datTimeManager::GetElapsedTime();
	uiVisual::Update();
	if (State == Showing || State == Hiding) {
		Visibility = Max(0.0f, Min(1.0f, (time - AnimStart) / AnimLength));
		if (State == Hiding)
			Visibility = 1.0f - Visibility;
		if (time >= AnimStart + AnimLength)
			State = Still;
	}
	if (time < TwinkleStart + TwinkleLength) {
		StarMultiplier = Lerp(EaseInOutAndBack(Max(0.0f, Min(1.0f, (time - TwinkleStart) / TwinkleLength))), 1.0f, TwinkleMultiplier);
	} else if (!IsMoving() && LocalRandom.frand() < TwinkleStartProbabilityPerFrame * 0.01f) {
		TwinkleStart = time;
		StarMultiplier = 1.0f;
		float t = LocalRandom.frand();
		TwinkleLength = (1.0f - t) * TwinkleAnimMinLength + t * TwinkleAnimMaxLength;
		t = LocalRandom.frand();
		TwinkleMultiplier = (1.0f - t) * TwinkleStarMultiplyerMin + t * TwinkleStarMultiplyerMax;
	}
}

// 0x00445910
void mcFeFlare::Draw()
{
	if (IsActive() && IsVisible() && GlowTexture && StarTexture) {
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 0x80);
		gfxRenderState::SetColorWrite(true, false);

		gfxRenderState::SetTexture(GlowTexture);
		float opacity = GlowOpacity * Visibility;
		gfxDrawRect(X, Y, X + GlowTexture->Width, Y + GlowTexture->Height, 0, GlowTexture->Height, GlowTexture->Width, 0,
			PackColor(opacity, opacity, opacity, 1.0f), 1, 0, 0.0f);

		gfxRenderState::SetTexture(StarTexture);
		opacity = Min(1.0f, StarOpacity * StarMultiplier * Visibility);
		gfxDrawRect(X, Y, X + StarTexture->Width, Y + StarTexture->Height, 0, StarTexture->Height, StarTexture->Width, 0,
			PackColor(opacity, opacity, opacity, 1.0f), 1, 0, 0.0f);

		gfxRenderState::SetBlendSet(blendSet, 0x80);
	}
}

// 0x00445A70
void mcFeFlare::Show(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Showing;
	AnimLength = ShowOrHideAnimLength;
	if (atOnce)
		AnimStart = time - AnimLength;
	else
		AnimStart = time - AnimLength * Visibility;
}

// 0x00445AB0
void mcFeFlare::Hide(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Hiding;
	AnimLength = ShowOrHideAnimLength;
	if (atOnce)
		AnimStart = time - AnimLength;
	else
		AnimStart = time - AnimLength * (1.0f - Visibility);
}

// 0x00445AF0
bool mcFeFlare::IsMoving()
{
	return State == Showing || State == Hiding;
}

// 0x00445B10
void mcFeFlare::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char key[160];
	formatf(key, sizeof(key), "%s.GlowOpacity", Name->Get());
	parser.AddValue(key, &GlowOpacity);
	formatf(key, sizeof(key), "%s.StarOpacity", Name->Get());
	parser.AddValue(key, &StarOpacity);
	formatf(key, sizeof(key), "%s.ShowOrHideAnimLength", Name->Get());
	parser.AddValue(key, &ShowOrHideAnimLength);
	formatf(key, sizeof(key), "%s.TwinkleStarMultiplyerMax", Name->Get());
	parser.AddValue(key, &TwinkleStarMultiplyerMax);
	formatf(key, sizeof(key), "%s.TwinkleStarMultiplyerMin", Name->Get());
	parser.AddValue(key, &TwinkleStarMultiplyerMin);
	formatf(key, sizeof(key), "%s.TwinkleAnimMaxLength", Name->Get());
	parser.AddValue(key, &TwinkleAnimMaxLength);
	formatf(key, sizeof(key), "%s.TwinkleAnimMinLength", Name->Get());
	parser.AddValue(key, &TwinkleAnimMinLength);
	formatf(key, sizeof(key), "%s.TwinkleStartProbabilityPerFrame", Name->Get());
	parser.AddValue(key, &TwinkleStartProbabilityPerFrame);
}

// 0x00445D00
mcFeFlare::mcFeFlare(const char *name, int priority) : uiVisual(name, 0, 0, 0)
{
	AnimStart = 0.0f;
	AnimLength = 1.0f;
	State = Still;
	Visibility = 1.0f;
	ShowOrHideAnimLength = 1.0f;
	StarTexture = 0;
	GlowTexture = 0;
	StarOpacity = 1.0f;
	GlowOpacity = 1.0f;
	TwinkleStarMultiplyerMax = 2.0f;
	TwinkleStarMultiplyerMin = 0.5f;
	TwinkleAnimMaxLength = 2.0f;
	TwinkleAnimMinLength = 0.5f;
	TwinkleStartProbabilityPerFrame = 0.01f;
	StarMultiplier = 1.0f;
	TwinkleStart = 0.0f;
	TwinkleLength = 1.0f;
	TwinkleMultiplier = 1.0f;
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
	StarTexture = gfxGetTexture("ui_lightflare", false, false);
	GlowTexture = gfxGetTexture("ui_lightglow", false, false);
}
