// The file name is ours.
#include "mcfe/logoscroll.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "ui/base.h"
#include "ui/string.h"
#include "vector/mathutil.h"


// 0x0043B5C0
void mcFeLogoScroll::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	for (int i = 0; i < LayerCount; i++) {
		char prefix[64];
		formatf(prefix, sizeof(prefix), "logoScroll.layer[%i]", i);
		Layers[i].FileIO(parser, prefix);
	}
}

// 0x0043B620
mcFeLogoScroll::Logo::Logo()
{
	Texture = 0;
	State = StateFree;
}

// 0x0043B630
mcFeLogoScroll::Layer::Layer() : LastBirth(0.0f)
{
	NewLogo = -1;
	Count = 0;
	MaxCount = 20;
	RespawnTime = 1.0f;
	Opacity = 0.5f;
	OpacityVar = 0.0f;
	Color = mcFeColors::CentralMenuRestOfText;
	ColorVar = 0.0f;
	SpeedX = 30.0f;
	SpeedY = 10.0f;
	SpeedXVar = 10.0f;
	SpeedYVar = 2.0f;
	SpeedSizeRelationship = false;
	Scale = 1.0f;
	ScaleVar = 0.0f;
	Life = 0.0f;
	LifeVar = 2.0f;
	FadeInDelay = 1.0f;
	FadeInSpeed = 0.5f;
	FadeOutSpeed = 1.0f;
	ParticleBorder = 10;
	BirthBox.Visible = false;
	BirthBox.X = 0;
	BirthBox.Y = 0;
	BirthBox.W = 510;
	BirthBox.H = 220;
	LifeBox.Visible = false;
	LifeBox.X = 0;
	LifeBox.Y = 0;
	LifeBox.W = 510;
	LifeBox.H = 220;
}

// 0x0043B750
void mcFeLogoScroll::Layer::FileIO(datParser &parser, const char *prefix)
{
	char key[128];
	formatf(key, sizeof(key), "%s.mMaxCount", prefix);
	parser.AddValue(key, &MaxCount);
	formatf(key, sizeof(key), "%s.mRespawnTime", prefix);
	parser.AddValue(key, &RespawnTime);
	formatf(key, sizeof(key), "%s.mOpacity", prefix);
	parser.AddValue(key, &Opacity);
	formatf(key, sizeof(key), "%s.mOpacityVar", prefix);
	parser.AddValue(key, &OpacityVar);
	formatf(key, sizeof(key), "%s.mColor", prefix);
	parser.AddValue(key, &Color);
	formatf(key, sizeof(key), "%s.mColorVar", prefix);
	parser.AddValue(key, &ColorVar);
	formatf(key, sizeof(key), "%s.mSpeedX", prefix);
	parser.AddValue(key, &SpeedX);
	formatf(key, sizeof(key), "%s.mSpeedY", prefix);
	parser.AddValue(key, &SpeedY);
	formatf(key, sizeof(key), "%s.mSpeedXVar", prefix);
	parser.AddValue(key, &SpeedXVar);
	formatf(key, sizeof(key), "%s.mSpeedYVar", prefix);
	parser.AddValue(key, &SpeedYVar);
	formatf(key, sizeof(key), "%s.mSpeedSizeRelationship", prefix);
	parser.AddValue(key, &SpeedSizeRelationship);
	formatf(key, sizeof(key), "%s.mScale", prefix);
	parser.AddValue(key, &Scale);
	formatf(key, sizeof(key), "%s.mScaleVar", prefix);
	parser.AddValue(key, &ScaleVar);
	formatf(key, sizeof(key), "%s.mLife", prefix);
	parser.AddValue(key, &Life);
	formatf(key, sizeof(key), "%s.mLifeVar", prefix);
	parser.AddValue(key, &LifeVar);
	formatf(key, sizeof(key), "%s.mFadeInDelay", prefix);
	parser.AddValue(key, &FadeInDelay);
	formatf(key, sizeof(key), "%s.mFadeInSpeed", prefix);
	parser.AddValue(key, &FadeInSpeed);
	formatf(key, sizeof(key), "%s.mFadeOutSpeed", prefix);
	parser.AddValue(key, &FadeOutSpeed);
	formatf(key, sizeof(key), "%s.mParticleBorder", prefix);
	parser.AddValue(key, &ParticleBorder);
	formatf(key, sizeof(key), "%s.mLifeBoxX", prefix);
	parser.AddValue(key, &LifeBox.X);
	formatf(key, sizeof(key), "%s.mLifeBoxY", prefix);
	parser.AddValue(key, &LifeBox.Y);
	formatf(key, sizeof(key), "%s.mLifeBoxW", prefix);
	parser.AddValue(key, &LifeBox.W);
	formatf(key, sizeof(key), "%s.mLifeBoxH", prefix);
	parser.AddValue(key, &LifeBox.H);
	formatf(key, sizeof(key), "%s.mBirthBoxX", prefix);
	parser.AddValue(key, &BirthBox.X);
	formatf(key, sizeof(key), "%s.mBirthBoxY", prefix);
	parser.AddValue(key, &BirthBox.Y);
	formatf(key, sizeof(key), "%s.mBirthBoxW", prefix);
	parser.AddValue(key, &BirthBox.W);
	formatf(key, sizeof(key), "%s.mBirthBoxH", prefix);
	parser.AddValue(key, &BirthBox.H);
}

// 0x0043BCA0
mcFeLogoScroll::~mcFeLogoScroll()
{
}

// 0x0043BD70
void mcFeLogoScroll::Draw()
{
	if (Opacity != 0.0f) {
		for (int i = 0; i < LayerCount; i++) {
			Layer &layer = Layers[i];
			if (layer.LifeBox.Visible) {
				gfxRenderState::SetTexture(0);
				gfxDrawRect(layer.LifeBox.X, layer.LifeBox.Y, layer.LifeBox.X + layer.LifeBox.W, layer.LifeBox.Y + layer.LifeBox.H, 0, 0, 1, 1,
					PackColor(0.0f, 1.0f, 1.0f, 0.1f), 0, 0, 0.0f);
			}
			if (layer.BirthBox.Visible) {
				gfxRenderState::SetTexture(0);
				gfxDrawRect(layer.BirthBox.X, layer.BirthBox.Y, layer.BirthBox.X + layer.BirthBox.W, layer.BirthBox.Y + layer.BirthBox.H, 0, 0, 1, 1,
					PackColor(0.0f, 1.0f, 1.0f, 0.1f), 0, 0, 0.0f);
			}
			for (int j = 0; j < MaxLogos; j++) {
				Logo &logo = layer.Logos[j];
				if (logo.State != StateFree && logo.Visibility > 0.0f) {
					Vector4 color = Colors->GetColor(layer.Color, false);
					color.x += logo.ColorVar.x;
					color.y += logo.ColorVar.y;
					color.z += logo.ColorVar.z;
					float opacity = Opacity < logo.Visibility ? Opacity : logo.Visibility;
					color.w = color.w * (opacity * (logo.ColorVar.w + layer.Opacity));
					gfxRenderState::SetTexture(logo.Texture);
					gfxDrawRect((int)logo.Position.x, (int)logo.Position.y, (int)(logo.GetRight()), (int)(logo.GetBottom()),
						0, logo.Texture->Height, logo.Texture->Width, 0, PackColor(color), 0, 0, 0.0f);
				}
			}
		}
	}
}

// 0x0043BFC0
mcFeLogoScroll::mcFeLogoScroll(const char *name, int priority) : uiVisual(name, 0, 0, 0), Random(1)
{
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
	Colors = static_cast<mcFeColors *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Colors, "mcFeColors"));
	Opacity = 0.0f;
}

// 0x0043C0C0
void mcFeLogoScroll::Update()
{
	uiWidget::Update();
	CarStats = static_cast<mcFeCarStats *>((uiWidget *)uiBase::Get()->Find(mcFeNames::CentralCarStats, "mcFeCarStats"));
	Opacity = CarStats->GetOpacity();
	Texture = CarStats->GetLogo();
	float time = datTimeManager::GetElapsedTime();
	for (int i = 0; i < LayerCount; i++) {
		Layer &layer = Layers[i];
		if (layer.NewLogo != -1) {
			Logo &logo = layer.Logos[layer.NewLogo];
			if (layer.NewLogoFits) {
				logo.State = StateStart;
				layer.Count++;
			} else {
				logo.State = StateFree;
				layer.LastBirth = time - layer.RespawnTime + 0.01f;
			}
			layer.NewLogo = -1;
		}
		if (time - layer.LastBirth > layer.RespawnTime && layer.FreeLogo != -1 && layer.Count < layer.MaxCount && Texture && layer.NewLogo == -1) {
			Logo &logo = layer.Logos[layer.FreeLogo];
			logo.Birth = time;
			logo.ColorVar.x = Random.frand(layer.ColorVar);
			logo.ColorVar.y = Random.frand(layer.ColorVar);
			logo.ColorVar.z = Random.frand(layer.ColorVar);
			logo.ColorVar.w = Random.frand(layer.OpacityVar);
			logo.Death = layer.Life == 0.0f ? 0.0f : layer.Life + Random.frand(layer.LifeVar) + time;
			logo.SpeedVar.Set(Random.frand(layer.SpeedXVar), Random.frand(layer.SpeedYVar));
			if (layer.SpeedSizeRelationship) {
				Vector2 speed(layer.SpeedXVar, layer.SpeedYVar);
				logo.ScaleVar = (Mag(logo.SpeedVar.x, logo.SpeedVar.y) / Mag(speed.y, speed.x) * 2.0f - 1.0f) * layer.ScaleVar;
			} else {
				logo.ScaleVar = Random.frand(layer.ScaleVar);
			}
			logo.Texture = Texture;
			float scale = layer.Scale + logo.ScaleVar;
			logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
			float x = Random.frand((float)layer.BirthBox.X, layer.BirthBox.X + layer.BirthBox.W - logo.Size.x);
			float y = Random.frand((float)layer.BirthBox.Y, layer.BirthBox.Y + layer.BirthBox.H - logo.Size.y);
			logo.Start.Set(x, y);
			logo.Position = logo.Start;
			logo.State = StateNew;
			layer.NewLogo = layer.FreeLogo;
			logo.Visibility = 0.0f;
			layer.FreeLogo = -1;
			layer.NewLogoFits = true;
			layer.LastBirth = time;
		}
		for (int j = 0; j < MaxLogos; j++) {
			Logo &logo = layer.Logos[j];
			bool dying = false;
			bool changed = false;
			if (logo.Death != 0.0f && logo.Death - layer.FadeOutSpeed < time)
				dying = true;
			if (logo.State != StateFree && (layer.LifeBox.X > logo.Position.x || layer.LifeBox.Y > logo.Position.y ||
				logo.GetRight() > layer.LifeBox.X + layer.LifeBox.W || logo.GetBottom() > layer.LifeBox.Y + layer.LifeBox.H))
				dying = true;
			if (Texture != logo.Texture)
				changed = true;
			if (layer.NewLogo != -1 && logo.State != StateFree && logo.State != StateNew) {
				// Both fit side by side in the rectangle around them if they do not touch.
				const Logo &other = layer.Logos[layer.NewLogo];
				float left = logo.Position.x < other.Position.x ? logo.Position.x : other.Position.x;
				float right = logo.GetRight() > other.GetRight() ? logo.GetRight() : other.GetRight();
				float top = logo.Position.y < other.Position.y ? logo.Position.y : other.Position.y;
				float bottom = logo.GetBottom() > other.GetBottom() ? logo.GetBottom() : other.GetBottom();
				if (right - left < (layer.ParticleBorder + logo.Size.x) + other.Size.x &&
					bottom - top < (layer.ParticleBorder + other.Size.y) + logo.Size.y)
					layer.NewLogoFits = false;
			}
			switch (logo.State) {
				case StateFree:
					layer.FreeLogo = j;
					break;
				case StateWaiting:
					if (dying) {
						logo.State = StateFree;
						layer.Count--;
					} else if (time - logo.StateStart > logo.StateLength) {
						logo.State = StateFadeIn;
					}
					break;
				case StateFadingIn: {
					float progress = (time - logo.StateStart) / logo.StateLength;
					if (dying) {
						logo.StateStart = time - (1.0f - progress) * layer.FadeOutSpeed;
						logo.StateLength = layer.FadeOutSpeed;
						logo.State = StateDying;
					} else if (changed) {
						logo.StateStart = time - (1.0f - progress) * layer.FadeOutSpeed;
						logo.StateLength = layer.FadeOutSpeed;
						logo.State = StateFadingOut;
					} else if (progress > 1.0f) {
						logo.Visibility = 1.0f;
						logo.State = StateShown;
					} else {
						logo.Visibility = EaseInOut(Max(progress, 0.0f));
					}
					break;
				}
				case StateShown:
					if (dying)
						logo.State = StateDie;
					else if (changed)
						logo.State = StateFadeOut;
					else
						logo.Visibility = 1.0f;
					break;
				case StateFadingOut: {
					float left = 1.0f - (time - logo.StateStart) / logo.StateLength;
					if (left < 0.0f) {
						logo.Visibility = 0.0f;
						if (dying) {
							logo.State = StateFree;
							layer.Count--;
						} else {
							logo.State = StateFadedOut;
						}
					} else {
						logo.Visibility = EaseInOut(Min(left, 1.0f));
					}
					break;
				}
				case StateDying: {
					float left = 1.0f - (time - logo.StateStart) / logo.StateLength;
					if (left < 0.0f) {
						logo.Visibility = 0.0f;
						logo.State = StateFree;
						layer.Count--;
					} else {
						logo.Visibility = EaseInOut(Min(left, 1.0f));
					}
					break;
				}
				case StateDie:
					logo.State = StateDying;
					logo.StateStart = time;
					logo.StateLength = layer.FadeOutSpeed;
					break;
				case StateFadeOut:
					logo.State = StateFadingOut;
					logo.StateStart = time;
					logo.StateLength = layer.FadeOutSpeed;
					break;
				case StateFadeIn:
					if (Texture) {
						logo.State = StateFadingIn;
						logo.StateStart = time;
						logo.Visibility = 0.0f;
						logo.StateLength = layer.FadeInSpeed;
						logo.Texture = Texture;
						float scale = layer.Scale + logo.ScaleVar;
						logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
					}
					break;
				case StateStart:
					if (Texture) {
						logo.State = StateWaiting;
						logo.StateStart = time;
						logo.Visibility = 0.0f;
						logo.StateLength = layer.FadeInDelay;
						logo.Texture = Texture;
						float scale = layer.Scale + logo.ScaleVar;
						logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
					}
					break;
				case StateFadedOut:
					logo.State = StateStart;
					break;
			}
			if (logo.State != StateFree) {
				Vector2 speed(layer.SpeedX, layer.SpeedY);
				speed.Add(logo.SpeedVar);
				Vector2 way(speed.x * (time - logo.Birth), speed.y * (time - logo.Birth));
				logo.Position.Add(way, logo.Start);
			}
		}
	}
}

