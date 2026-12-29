/****************************************************************************************/
/*  Textures.cpp                                                                        */
/*                                                                                      */
/*  Description: Textures, lightmaps and 2d pictures
/*                                                                                      */
/*  The contents of this file are subject to the Genesis3D Public License               */
/*  Version 1.01 (the "License"); you may not use this file except in                   */
/*  compliance with the License. You may obtain a copy of the License at                */
/*  http://www.genesis3d.com                                                            */
/*                                                                                      */
/*  Software distributed under the License is distributed on an "AS IS"                 */
/*  basis, WITHOUT WARRANTY OF ANY KIND, either express or implied.  See                */
/*  the License for the specific language governing rights and limitations              */
/*  under the License.                                                                  */
/*                                                                                      */
/*  The Original Code is Genesis3D, released March 25, 1999.                            */
/*Genesis3D Version 1.1 released November 15, 1999                            */
/*  Copyright (C) 1999 WildTangent, Inc. All Rights Reserved           */
/*                                                                                      */
/****************************************************************************************/
#pragma once
#include "GL33Drv.h"
#include <unordered_set>

static std::unordered_set<geRDriver_THandle*>	Handles;
static std::vector<uint32>						Pixels;

//============================================================================================
//	THandle_Create
//============================================================================================
geRDriver_THandle *DRIVERCC THandle_Create(int32 Width, int32 Height, int32 NumMipLevels, const geRDriver_PixelFormat *PixelFormat)
{
	geRDriver_THandle	*THandle = new geRDriver_THandle();
	bool				Is2d = (PixelFormat->Flags & RDRIVER_PF_2D) != 0;

	while ((1<<THandle->Log) < Width || (1<<THandle->Log) < Height)
		THandle->Log++;
	THandle->Width = Width;
	THandle->Height = Height;
	THandle->Stride = Is2d ? Width : 1<<THandle->Log;
	THandle->PixelFormat = *PixelFormat;
	THandle->Mips.resize(NumMipLevels);

	for (int32 i=0; i<NumMipLevels; i++)
	{
		Texture_Mip	&Mip = THandle->Mips[i];

		Mip.Size = THandle->Stride>>i;
		Mip.Height = Is2d ? Height : Mip.Size;
		if (Mip.Size < 1)
			Mip.Size = Mip.Height = 1;
		Mip.Bits.resize(Mip.Size*Mip.Height);
		Mip.NeedsUpdate = true;
	}

	Handles.insert(THandle);
	return THandle;
}

//============================================================================================
//	THandle_Destroy
//============================================================================================
geBoolean DRIVERCC THandle_Destroy(geRDriver_THandle *THandle)
{
	for (Texture_Mip &Mip : THandle->Mips)
	{
		if (Mip.Name)
		{
			Render_BeforeChange(Mip.Name);
			gl.DeleteTextures(1, &Mip.Name);
		}
	}
	Handles.erase(THandle);
	delete THandle;
	return GE_TRUE;
}

void THandle_DestroyAll()
{
	while (!Handles.empty())
		THandle_Destroy(*Handles.begin());
}

//============================================================================================
//	THandle_Lock
//============================================================================================
geBoolean DRIVERCC THandle_Lock(geRDriver_THandle *THandle, int32 MipLevel, void **Bits)
{
	*Bits = THandle->Mips[MipLevel].Bits.data();
	return GE_TRUE;
}

geBoolean DRIVERCC THandle_UnLock(geRDriver_THandle *THandle, int32 MipLevel)
{
	THandle->Mips[MipLevel].NeedsUpdate = true;
	return GE_TRUE;
}

geBoolean DRIVERCC THandle_GetInfo(geRDriver_THandle *THandle, int32 MipLevel, geRDriver_THandleInfo *Info)
{
	bool	HasKey = (THandle->PixelFormat.Flags & RDRIVER_PF_CAN_DO_COLORKEY) != 0;

	Info->Width = THandle->Width>>MipLevel;
	Info->Height = THandle->Height>>MipLevel;
	Info->Stride = THandle->Stride>>MipLevel;
	Info->Flags = HasKey ? RDRIVER_THANDLE_HAS_COLORKEY : 0;
	Info->ColorKey = HasKey ? 1 : 0;
	Info->PixelFormat = THandle->PixelFormat;
	return GE_TRUE;
}

//============================================================================================
//	Colors with fewer bits, as OpenGL's RGBA
//============================================================================================
static uint32 Expand(uint32 Value, int32 Bits)
{
	return (Value*255 + ((1<<Bits)-1)/2) / ((1<<Bits)-1);
}

static uint32 ToRgba(gePixelFormat Format, uint16 c)
{
	switch (Format)
	{
		case GE_PIXELFORMAT_16BIT_4444_ARGB:
			return Expand(c>>8&15, 4) | Expand(c>>4&15, 4)<<8 | Expand(c&15, 4)<<16 | Expand(c>>12, 4)<<24;
		case GE_PIXELFORMAT_16BIT_1555_ARGB:
			return Expand(c>>10&31, 5) | Expand(c>>5&31, 5)<<8 | Expand(c&31, 5)<<16 | (c>>15 ? 0xff000000 : 0);
		default:
			return Expand(c>>10&31, 5) | Expand(c>>5&31, 5)<<8 | Expand(c&31, 5)<<16 | 0xff000000;
	}
}

static void Upload(Texture_Mip &Mip)
{
	bool	IsNew = !Mip.Name;

	if (IsNew)
		gl.GenTextures(1, &Mip.Name);
	else
		Render_BeforeChange(Mip.Name);
	gl.ActiveTexture(GL_TEXTURE0);
	gl.BindTexture(GL_TEXTURE_2D, Mip.Name);
	if (IsNew)
	{
		gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
		gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Mip.Size, Mip.Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, Pixels.data());
	}
	else
		gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Mip.Size, Mip.Height, GL_RGBA, GL_UNSIGNED_BYTE, Pixels.data());
}

GLuint THandle_GetTexture(geRDriver_THandle *THandle, int32 MipLevel)
{
	Texture_Mip	&Mip = THandle->Mips[MipLevel];

	if (Mip.NeedsUpdate)
	{
		bool	HasKey = (THandle->PixelFormat.Flags & RDRIVER_PF_CAN_DO_COLORKEY) != 0;

		Pixels.resize(Mip.Bits.size());
		for (size_t i=0; i<Mip.Bits.size(); i++)
			Pixels[i] = HasKey && Mip.Bits[i] == 1 ? 0 : ToRgba(THandle->PixelFormat.PixelFormat, Mip.Bits[i]);
		Upload(Mip);
		Mip.NeedsUpdate = false;
	}
	return Mip.Name;
}

//============================================================================================
//	THandle_GetLightmap
//	Which is LMAP_TYPE_LIGHT or LMAP_TYPE_FOG. Both use the same texture, one after the other.
//	The engine doesn't say when a light changed while nobody saw it, so this compares them
//============================================================================================
GLuint THandle_GetLightmap(DRV_LInfo *LInfo, int32 Which)
{
	Texture_Mip		&Mip = LInfo->THandle->Mips[0];
	const DRV_RGB	*Light = LInfo->RGBLight[Which];

	for (int32 y=0; y<LInfo->Height; y++)
	{
		uint16	*Bits = &Mip.Bits[y*Mip.Size];

		for (int32 x=0; x<LInfo->Width; x++, Light++)
		{
			uint16	Color = (uint16)((Light->r>>3)<<10 | (Light->g>>3)<<5 | Light->b>>3);

			Mip.NeedsUpdate |= Bits[x] != Color;
			Bits[x] = Color;
		}
	}
	return THandle_GetTexture(LInfo->THandle, 0);
}
