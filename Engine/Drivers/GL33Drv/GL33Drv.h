/****************************************************************************************/
/*  GL33Drv.h                                                                           */
/*                                                                                      */
/*  Description: OpenGL 3.3 driver. It draws what D3DDrv does, in the same order        */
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
#include "GlFunctions.h"
#include "platform.h"
#include "basetype.h"
#include "dcommon.h"
#include <vector>

struct Texture_Mip
{
	int32				Size;				// of a line, in pixels
	int32				Height;
	std::vector<uint16>	Bits;				// as the engine wrote them
	GLuint				Name;				// 0 before it is used
	bool				NeedsUpdate;
};

struct geRDriver_THandle
{
	int32					Width, Height, Stride;
	uint8					Log;			// The texture is square, and as large as 1<<Log
	geRDriver_PixelFormat	PixelFormat;
	std::vector<Texture_Mip>	Mips;
};

struct Fog_Info
{
	geBoolean	Enable;
	geFloat		r, g, b, Start, End;
};

extern DRV_Driver	GL33DRV;
extern Fog_Info		Fog;
extern int32		ScreenWidth, ScreenHeight;	// of the picture
extern int32		ViewWidth, ViewHeight;		// of the one with the 3d view

void SetDriverError(int32 Error, const char *Text);

// Textures.cpp
geRDriver_THandle *DRIVERCC THandle_Create(int32 Width, int32 Height, int32 NumMipLevels, const geRDriver_PixelFormat *PixelFormat);
geBoolean DRIVERCC THandle_Destroy(geRDriver_THandle *THandle);
geBoolean DRIVERCC THandle_Lock(geRDriver_THandle *THandle, int32 MipLevel, void **Bits);
geBoolean DRIVERCC THandle_UnLock(geRDriver_THandle *THandle, int32 MipLevel);
geBoolean DRIVERCC THandle_GetInfo(geRDriver_THandle *THandle, int32 MipLevel, geRDriver_THandleInfo *Info);
void THandle_DestroyAll();
GLuint THandle_GetTexture(geRDriver_THandle *THandle, int32 MipLevel);					// with what is new in it
GLuint THandle_GetLightmap(DRV_LInfo *LInfo, int32 Which);

// Render.cpp
bool Render_Init();
void Render_Shutdown();
void Render_BeginScene();
void Render_BeginOverlay();																// What comes next is over the view
void BeginOverlayPicture();
void Render_Flush();																	// Draws what was collected
void Render_BeforeChange(GLuint Texture);												// Does so if it needs the texture
geBoolean DRIVERCC RenderGouraudPoly(DRV_TLVertex *Pnts, int32 NumPoints, uint32 Flags);
geBoolean DRIVERCC RenderWorldPoly(DRV_TLVertex *Pnts, int32 NumPoints, geRDriver_THandle *THandle, DRV_TexInfo *TexInfo, DRV_LInfo *LInfo, uint32 Flags);
geBoolean DRIVERCC RenderMiscTexturePoly(DRV_TLVertex *Pnts, int32 NumPoints, geRDriver_THandle *THandle, uint32 Flags);
geBoolean DRIVERCC DrawDecal(geRDriver_THandle *THandle, RECT *SRect, int32 x, int32 y);
