#include <Lionhead/LHLib/ver5.0/LHSprite.h>

#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include <Lionhead/LH3DLib/development/LHRegion.h>
#include <Lionhead/LHLib/ver5.0/LHScreen.h>
#include <Lionhead/LHLib/ver5.0/LHSpriteBank.h>
#include <Lionhead/LHLib/ver5.0/LHSystem.h>

inline LH_RETURN Sprite24Col(long x, long y, LHSprite* sprite, unsigned long flags, uint32_t drawBuffer,
                             unsigned long pixelPitch)
{
	if (LHSystem::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return LHSystem::GetDraw().Sprite24To16(x, y, sprite, flags, (LHPixel16*)drawBuffer, pixelPitch);
	return LHSystem::GetDraw().Sprite24(x, y, sprite, flags, (LHColor*)drawBuffer, pixelPitch);
}

inline LH_RETURN LHDraw::ScaledSpriteCol(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                         LHSprite* sprite, unsigned long flags)
{
	if (LHSystem::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

inline LH_RETURN LHDraw::ScaledSprite24Col(long x, long y, unsigned long destWidth, unsigned long destHeight,
                                           LHSprite* sprite, unsigned long flags)
{
	if (LHSystem::GetScreen().depth == LH_SCREEN_DEPTH_16)
		return ScaledSprite24To16(x, y, destWidth, destHeight, sprite, flags);
	return ScaledSprite24(x, y, destWidth, destHeight, sprite, flags);
}

void LHSpritePart::DrawCol(long x, long y, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite(x, y, Sprite, Flags, LHSystem::GetScreen().backAddress,
		                           LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		unsigned long flags = Flags;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		unsigned long width = sprite->Width * percent / LH_SPRITE_SCALE_FULL;
		unsigned long height = sprite->Height * percent / LH_SPRITE_SCALE_FULL;
		LHSystem::GetDraw().ScaledSpriteCol(x, y, width, height, sprite, flags);
	}
}

void LHSpritePart::DrawCol(long x, long y, unsigned long flags, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	LHSystem::GetDraw().Sprite(x, y, Sprite, flags, LHSystem::GetScreen().backAddress,
	                           LHSystem::GetScreen().backPixelPitch);
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite(x, y, Sprite, flags, LHSystem::GetScreen().backAddress,
		                           LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		unsigned long width = sprite->Width * percent / LH_SPRITE_SCALE_FULL;
		unsigned long height = sprite->Height * percent / LH_SPRITE_SCALE_FULL;
		LHSystem::GetDraw().ScaledSpriteCol(x, y, width, height, sprite, flags);
	}
}

void LHSpritePart::Draw16(long x, long y, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite16(x, y, Sprite, Flags, 0, (LHPixel16*)LHSystem::GetScreen().backAddress,
		                             LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite16(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                   sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, Flags);
	}
}

void LHSpritePart::Draw16(long x, long y, unsigned long flags, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite16(x, y, Sprite, flags, 0, (LHPixel16*)LHSystem::GetScreen().backAddress,
		                             LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite16(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                   sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, flags);
	}
}

void LHSpritePart::Draw24(long x, long y, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite24(x, y, Sprite, Flags, (LHColor*)LHSystem::GetScreen().backAddress,
		                             LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite24(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                   sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, Flags);
	}
}

void LHSpritePart::Draw24(long x, long y, unsigned long flags, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite24(x, y, Sprite, flags, (LHColor*)LHSystem::GetScreen().backAddress,
		                             LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite24(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                   sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, flags);
	}
}

void LHSpritePart::Draw24To16(long x, long y, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite24To16(x, y, Sprite, Flags, (LHPixel16*)LHSystem::GetScreen().backAddress,
		                                 LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite24To16(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                       sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, Flags);
	}
}

void LHSpritePart::Draw24To16(long x, long y, unsigned long flags, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		LHSystem::GetDraw().Sprite24To16(x, y, Sprite, flags, (LHPixel16*)LHSystem::GetScreen().backAddress,
		                                 LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		LHSystem::GetDraw().ScaledSprite24To16(x, y, sprite->Width * percent / LH_SPRITE_SCALE_FULL,
		                                       sprite->Height * percent / LH_SPRITE_SCALE_FULL, sprite, flags);
	}
}

void LHSpritePart::Draw24Col(long x, long y, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		Sprite24Col(x, y, Sprite, Flags, LHSystem::GetScreen().backAddress, LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		unsigned long flags = Flags;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		unsigned long width = sprite->Width * percent / LH_SPRITE_SCALE_FULL;
		unsigned long height = sprite->Height * percent / LH_SPRITE_SCALE_FULL;
		LHSystem::GetDraw().ScaledSprite24Col(x, y, width, height, sprite, flags);
	}
}

void LHSpritePart::Draw24Col(long x, long y, unsigned long flags, unsigned short scale)
{
	x += XOffset;
	y += YOffset;
	if (scale == LH_SPRITE_SCALE_FULL)
		Sprite24Col(x, y, Sprite, flags, LHSystem::GetScreen().backAddress, LHSystem::GetScreen().backPixelPitch);
	else
	{
		x += (short)Sprite->Width * (LH_SPRITE_SCALE_FULL - (short)scale) / (LH_SPRITE_SCALE_FULL * 2);
		y += (short)Sprite->Height * (LH_SPRITE_SCALE_FULL - (short)scale) / LH_SPRITE_SCALE_FULL;
		LHSprite*     sprite = Sprite;
		unsigned long percent = scale;
		unsigned long width = sprite->Width * percent / LH_SPRITE_SCALE_FULL;
		unsigned long height = sprite->Height * percent / LH_SPRITE_SCALE_FULL;
		LHSystem::GetDraw().ScaledSprite24Col(x, y, width, height, sprite, flags);
	}
}

void LHSpritePart::GetBoundingRegion(LHRegion* region, long x, long y)
{
	x += XOffset;
	y += YOffset;
	long bottom = y + Sprite->Height - 1;
	long right = x + Sprite->Width - 1;
	region->start.Set(x, y);
	region->end.Set(right, bottom);
}

void LHSpriteFrame::DrawCol(long x, long y, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->DrawCol(x, y, scale);
}

void LHSpriteFrame::DrawCol(long x, long y, unsigned long flags, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->DrawCol(x, y, flags, scale);
}

void LHSpriteFrame::Draw16(long x, long y, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw16(x, y, scale);
}

void LHSpriteFrame::Draw16(long x, long y, unsigned long flags, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw16(x, y, flags, scale);
}

void LHSpriteFrame::Draw24(long x, long y, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24(x, y, scale);
}

void LHSpriteFrame::Draw24(long x, long y, unsigned long flags, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24(x, y, flags, scale);
}

void LHSpriteFrame::Draw24To16(long x, long y, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24To16(x, y, scale);
}

void LHSpriteFrame::Draw24To16(long x, long y, unsigned long flags, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24To16(x, y, flags, scale);
}

void LHSpriteFrame::Draw24Col(long x, long y, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24Col(x, y, scale);
}

void LHSpriteFrame::Draw24Col(long x, long y, unsigned long flags, unsigned short scale)
{
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
		part->Draw24Col(x, y, flags, scale);
}

void LHSpriteFrame::GetBoundingRegion(LHRegion* region, long x, long y)
{
	LHRegion      partRegion;
	LHSpritePart* part = Parts;
	for (long i = 0; i < NoParts; i++, part++)
	{
		part->GetBoundingRegion(&partRegion, x, y);
		if (i == 0)
			*region = partRegion;
		else
			region->BoundWithRegion(&partRegion);
	}
}

void LHSpriteFrame::GetPartBoundingRegion(LHRegion* region, long part, long x, long y)
{
	if (part < NoParts)
		Parts[part].GetBoundingRegion(region, x, y);
}

long LHSpriteFrame::GetPartCollision(long x, long y)
{
	LHRegion      region;
	LHSpritePart* part = &Parts[NoParts - 1];
	for (long i = 0; i < NoParts; i++, part--)
	{
		part->GetBoundingRegion(&region, 0, 0);
		if (x < region.end.X() - region.start.X() + 1 && y < region.end.Y() - region.start.Y() + 1)
			return NoParts - 1 - i;
	}
	return LH_SPRITE_NO_PART;
}

LHSprite* LHSpriteFrame::GetSpritePtr(long part)
{
	return Parts[part].Sprite;
}

void LHSpriteFrame::GetSpritePtrOffsets(long* x, long* y, long part)
{
	LHSpritePart* spritePart = &Parts[part];
	*x = spritePart->XOffset;
	*y = spritePart->YOffset;
}

void LHSpriteFrameBank::Setup(LHSequenceBank* sequence_bank, LHSpriteFrame* frames)
{
	Frames = frames;
	FrameRate = sequence_bank->FrameRate;
	NoFrames = sequence_bank->NoFrames;
	strcpy(Name, sequence_bank->Name);
}

void LHSpriteFrameBank::DrawCol(long frame, long x, long y, unsigned short scale)
{
	Frames[frame].DrawCol(x, y, scale);
}

void LHSpriteFrameBank::DrawCol(long frame, long x, long y, unsigned long flags, unsigned short scale)
{
	Frames[frame].DrawCol(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw16(long frame, long x, long y, unsigned short scale)
{
	Frames[frame].Draw16(x, y, scale);
}

void LHSpriteFrameBank::Draw16(long frame, long x, long y, unsigned long flags, unsigned short scale)
{
	Frames[frame].Draw16(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw24(long frame, long x, long y, unsigned short scale)
{
	Frames[frame].Draw24(x, y, scale);
}

void LHSpriteFrameBank::Draw24(long frame, long x, long y, unsigned long flags, unsigned short scale)
{
	Frames[frame].Draw24(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw24To16(long frame, long x, long y, unsigned short scale)
{
	Frames[frame].Draw24To16(x, y, scale);
}

void LHSpriteFrameBank::Draw24To16(long frame, long x, long y, unsigned long flags, unsigned short scale)
{
	Frames[frame].Draw24To16(x, y, flags, scale);
}

void LHSpriteFrameBank::Draw24Col(long frame, long x, long y, unsigned short scale)
{
	Frames[frame].Draw24Col(x, y, scale);
}

void LHSpriteFrameBank::Draw24Col(long frame, long x, long y, unsigned long flags, unsigned short scale)
{
	Frames[frame].Draw24Col(x, y, flags, scale);
}

void LHSpriteFrameBank::GetBoundingRegion(LHRegion* region, long frame, long x, long y)
{
	Frames[frame].GetBoundingRegion(region, x, y);
}

void LHSpriteFrameBank::GetFramePartBoundingRegion(LHRegion* region, long frame, long part, long x, long y)
{
	Frames[frame].GetPartBoundingRegion(region, part, x, y);
}

long LHSpriteFrameBank::GetPartCollision(long frame, long x, long y)
{
	LHSpriteFrame* spriteFrame = &Frames[frame];
	return spriteFrame->GetPartCollision(x, y);
}

LHSprite* LHSpriteFrameBank::GetSpritePtr(long frame, long part)
{
	LHSpriteFrame* spriteFrame = &Frames[frame];
	return spriteFrame->GetSpritePtr(part);
}

LHSpritePart* LHSpriteFrameBank::GetSpritePart(long frame, long part)
{
	return &Frames[frame].Parts[part];
}

void LHSpriteFrameBank::GetSpritePtrOffsets(long* x, long* y, long frame, long part)
{
	Frames[frame].GetSpritePtrOffsets(x, y, part);
}

void LHMultiSpriteBank::Setup()
{
	Banks = NULL;
	Frames = NULL;
	Parts = NULL;
}

void LHMultiSpriteBank::Set(LHSpriteFrameBank* banks, LHSpriteFrame* frames, LHSpritePart* parts)
{
	Banks = banks;
	Frames = frames;
	Parts = parts;
}

LH_RETURN LHMultiSpriteBank::CloseDown()
{
	LH_RETURN result = LH_OK;
	if (Banks != NULL)
		free(Banks);
	else
		result = LH_ERROR;
	if (Frames != NULL)
		free(Frames);
	else
		result = LH_ERROR;
	if (Parts != NULL)
		free(Parts);
	else
		result = LH_ERROR;
	return result;
}

void LHMultiSpriteBank::DrawCol(unsigned long bank, long frame, long x, long y, unsigned short scale)
{
	Banks[bank].DrawCol(frame, x, y, scale);
}

void LHMultiSpriteBank::DrawCol(unsigned long bank, long frame, long x, long y, unsigned long flags,
                                unsigned short scale)
{
	Banks[bank].DrawCol(frame, x, y, flags, scale);
}

void LHMultiSpriteBank::Draw16(unsigned long bank, long frame, long x, long y, unsigned short scale)
{
	Banks[bank].Draw16(frame, x, y, scale);
}

void LHMultiSpriteBank::Draw16(unsigned long bank, long frame, long x, long y, unsigned long flags,
                               unsigned short scale)
{
	Banks[bank].Draw16(frame, x, y, flags, scale);
}

void LHMultiSpriteBank::Draw24(unsigned long bank, long frame, long x, long y, unsigned short scale)
{
	Banks[bank].Draw24(frame, x, y, scale);
}

void LHMultiSpriteBank::Draw24(unsigned long bank, long frame, long x, long y, unsigned long flags,
                               unsigned short scale)
{
	Banks[bank].Draw24(frame, x, y, flags, scale);
}

void LHMultiSpriteBank::Draw24To16(unsigned long bank, long frame, long x, long y, unsigned short scale)
{
	Banks[bank].Draw24To16(frame, x, y, scale);
}

void LHMultiSpriteBank::Draw24To16(unsigned long bank, long frame, long x, long y, unsigned long flags,
                                   unsigned short scale)
{
	Banks[bank].Draw24To16(frame, x, y, flags, scale);
}

void LHMultiSpriteBank::Draw24Col(unsigned long bank, long frame, long x, long y, unsigned short scale)
{
	Banks[bank].Draw24Col(frame, x, y, scale);
}

void LHMultiSpriteBank::Draw24Col(unsigned long bank, long frame, long x, long y, unsigned long flags,
                                  unsigned short scale)
{
	Banks[bank].Draw24Col(frame, x, y, flags, scale);
}

void LHMultiSpriteBank::GetBoundingRegion(LHRegion* region, unsigned long bank, long frame, long x, long y)
{
	Banks[bank].GetBoundingRegion(region, frame, x, y);
}

void LHMultiSpriteBank::GetFramePartBoundingRegion(LHRegion* region, unsigned long bank, long frame, long part, long x,
                                                   long y)
{
	Banks[bank].GetFramePartBoundingRegion(region, frame, part, x, y);
}

long LHMultiSpriteBank::GetPartCollision(unsigned long bank, long frame, long x, long y)
{
	LHSpriteFrameBank* spriteBank = &Banks[bank];
	return spriteBank->GetPartCollision(frame, x, y);
}

long LHMultiSpriteBank::GetNoFrames(unsigned long bank)
{
	return Banks[bank].NoFrames;
}

LHSprite* LHMultiSpriteBank::GetSpritePtr(unsigned long bank, long frame, long part)
{
	LHSpriteFrameBank* spriteBank = &Banks[bank];
	return spriteBank->GetSpritePtr(frame, part);
}

LHSpritePart* LHMultiSpriteBank::GetSpritePart(unsigned long bank, long frame, long part)
{
	LHSpriteFrameBank* spriteBank = &Banks[bank];
	return spriteBank->GetSpritePart(frame, part);
}

void LHMultiSpriteBank::GetSpritePtrOffsets(long* x, long* y, unsigned long bank, long frame, long part)
{
	Banks[bank].GetSpritePtrOffsets(x, y, frame, part);
}
