/****************************************************************************************/
/*  D3D_Fx.cpp                                                                          */
/*                                                                                      */
/*  Author: John Pollard                                                                */
/*  Description: D3D renderstate wrapper                                                */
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
#include <Windows.h>
#include <stdio.h>
#include <DDraw.h>
#include <D3D.h>

#include "D3DDrv.h"
#include "DCommon.h"
#include "Render.h"
#include "Scene.h"
#include "D3D_FX.h"
#include "D3D_Main.h"
#include "D3D_Err.h"
#include "D3DState.h"

static D3DTEXTUREHANDLE OldTexHandle = NULL;

//======================================================================================================
//======================================================================================================
void D3DSetTexHandle(D3DTEXTUREHANDLE TexHandle)
{
	if (TexHandle == OldTexHandle)
		return;

	OldTexHandle = TexHandle;

	Device_SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, TexHandle);
}
	
static LPDIRECT3DTEXTURE2 OldTexture[8];

//======================================================================================================
//======================================================================================================
void D3DSetTexture(int32 Stage, LPDIRECT3DTEXTURE2 Texture)
{
#if !defined(GENESIS_FDNY_MATCHING) && !defined(GENESIS_FDNY_BEHAVIOR)
	if (Texture == OldTexture[Stage])
		return;

	OldTexture[Stage] = Texture;
#endif

	Device_SetTexture(Stage, Texture);
}
		
//======================================================================================================
//======================================================================================================
void D3DBilinearFilter(D3DTEXTUREFILTER Min, D3DTEXTUREFILTER Mag)
{
	Device_SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
	Device_SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);

	if (AppInfo.CanDoMultiTexture)
	{
		Device_SetTextureStageState(1, D3DTSS_MINFILTER, D3DTFN_LINEAR);
		Device_SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
	}
}

//======================================================================================================
// Old one uses D3DTLVERTEX vertex format
//======================================================================================================
void D3DTexturedPolyOld(void *Pnts, int32 NumPoints)
{
	Device_DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, Pnts, NumPoints, D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT | D3DDP_DONOTCLIP);
}	

//======================================================================================================
//	D3DTexturedPoly
//======================================================================================================
void D3DTexturedPoly(void *Pnts, int32 NumPoints)
{
	Device_DrawPrimitive(	D3DPT_TRIANGLEFAN, 
										//D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX2, 
										D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX2, 
										Pnts, 
										NumPoints, 
										D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT | D3DDP_DONOTCLIP);
										//D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTCLIP);
}	

#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)
//======================================================================================================
//	D3DOutlinePoly
//	Draws the edges of the triangles in a polygon, to look for mistakes. Nothing calls it
//======================================================================================================
typedef struct
{
	geFloat		x, y, z;
	geFloat		rhw;
	DWORD		color;
	DWORD		specular;
	geFloat		uv[4];
} Outline_Vert;

typedef struct
{
	geFloat		x, y, z;
	geFloat		rhw;
	DWORD		color;
} Line_Vert;

static __forceinline void SetLineVert(Line_Vert *Dest, const Outline_Vert *Src, const DWORD *Colors, bool ByDistance, bool OverTexture)
{
	Dest->x = Src->x;
	Dest->y = Src->y;
	Dest->z = 0.0f;
	Dest->rhw = 1e10f;
	if (ByDistance)
	{
		int		Index = 4 - (int)(Src->rhw * 1250.0);

		if (Index < 0)
			Index = 0;
		Dest->color = Colors[Index];
	}
	else
		Dest->color = OverTexture ? 0xffa0a0a0 : 0xffffffff;
}

void D3DOutlinePoly(void *Pnts, int32 NumPoints, bool ByDistance, bool ShowInner, bool OverTexture)
{
	Outline_Vert	*Verts = (Outline_Vert*)Pnts;
	Line_Vert		Line[2];
	DWORD			Stage[6];
	DWORD			Colors[5] = { 0xffffffff, 0xff00ffff, 0xffa0ff00, 0xffff8000, 0xffc00000 };
	DWORD			DFunc, SFunc;
	int32			i;

	if (!OverTexture)
	{
		Device_GetTextureStageState(0, D3DTSS_COLORARG1, &Stage[0]);
		Device_GetTextureStageState(0, D3DTSS_COLOROP, &Stage[1]);
		Device_GetTextureStageState(0, D3DTSS_ALPHAOP, &Stage[2]);
		Device_GetTextureStageState(1, D3DTSS_COLORARG1, &Stage[3]);
		Device_GetTextureStageState(1, D3DTSS_COLOROP, &Stage[4]);
		Device_GetTextureStageState(1, D3DTSS_ALPHAOP, &Stage[5]);

		Device_SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		Device_SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		Device_SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		Device_SetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		Device_SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		Device_SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	}

	if (AppInfo.FogEnable)
		Device_SetRenderState(D3DRENDERSTATE_FOGENABLE, FALSE);

	Device_GetRenderState(D3DRENDERSTATE_SRCBLEND, &SFunc);
	Device_GetRenderState(D3DRENDERSTATE_DESTBLEND, &DFunc);
	Device_SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
	Device_SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ZERO);

	for (i=1; i<NumPoints-1; i++)
	{
		SetLineVert(&Line[0], &Verts[0], Colors, ByDistance, OverTexture);
		SetLineVert(&Line[1], &Verts[i], Colors, ByDistance, OverTexture);
		if (ShowInner && i > 1)
		{
			Line[0].color = 0xffff8080;
			Line[1].color = 0xffff8080;
		}
		Device_DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, Line, 2, D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT | D3DDP_DONOTCLIP);

		SetLineVert(&Line[0], &Verts[i], Colors, ByDistance, OverTexture);
		SetLineVert(&Line[1], &Verts[i+1], Colors, ByDistance, OverTexture);
		Device_DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, Line, 2, D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT | D3DDP_DONOTCLIP);

		SetLineVert(&Line[0], &Verts[i+1], Colors, ByDistance, OverTexture);
		SetLineVert(&Line[1], &Verts[0], Colors, ByDistance, OverTexture);
		if (ShowInner && i < NumPoints-2)
		{
			Line[0].color = 0xffff8080;
			Line[1].color = 0xffff8080;
		}
		Device_DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_XYZRHW | D3DFVF_DIFFUSE, Line, 2, D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT | D3DDP_DONOTCLIP);
	}

	if (!OverTexture)
	{
		Device_SetTextureStageState(0, D3DTSS_COLORARG1, Stage[0]);
		Device_SetTextureStageState(0, D3DTSS_COLOROP, Stage[1]);
		Device_SetTextureStageState(0, D3DTSS_ALPHAOP, Stage[2]);
		Device_SetTextureStageState(1, D3DTSS_COLORARG1, Stage[3]);
		Device_SetTextureStageState(1, D3DTSS_COLOROP, Stage[4]);
		Device_SetTextureStageState(1, D3DTSS_ALPHAOP, Stage[5]);
	}

	if (AppInfo.FogEnable)
	{
		Device_SetRenderState(D3DRENDERSTATE_FOGENABLE, TRUE);
		Device_SetRenderState(D3DRENDERSTATE_FOGCOLOR, ((DWORD)AppInfo.FogR<<16)|((DWORD)AppInfo.FogG<<8)|(DWORD)AppInfo.FogB);
	}

	Device_SetRenderState(D3DRENDERSTATE_SRCBLEND, SFunc);
	Device_SetRenderState(D3DRENDERSTATE_DESTBLEND, DFunc);
}
#endif

//======================================================================================================
//	D3DViewport
//======================================================================================================
void D3DViewport (int32 x, int32 y, int32 width, int32 height)
{
	D3DVIEWPORT2 vport;

	return;

    vport.dwSize = sizeof(D3DVIEWPORT2);
    AppInfo.lpD3DViewport->GetViewport2(&vport);
    vport.dwX = x;
    vport.dwY = AppInfo.OldHeight - (y + height);
    vport.dwWidth = width;
    vport.dwHeight = height;
    vport.dvClipX = -1.0f;
    vport.dvClipY = 1.0f;
    vport.dvClipWidth = (geFloat)width /2.0f;
    vport.dvClipHeight = (geFloat)height/2.0f;
    AppInfo.lpD3DViewport->SetViewport2(&vport);
}

//======================================================================================================
//======================================================================================================
void D3DDepthRange (geFloat zNear, geFloat zFar)
{
    D3DVIEWPORT2 vport;
    vport.dwSize = sizeof(D3DVIEWPORT2);
    AppInfo.lpD3DViewport->GetViewport2(&vport);
    vport.dvMinZ = (D3DVALUE)(((-1.0) * (zFar + zNear)) / (zFar - zNear));
    vport.dvMaxZ = (D3DVALUE)(((-1.0) * (zFar + zNear - 2.0)) / (zFar - zNear));
    AppInfo.lpD3DViewport->SetViewport2(&vport);
}

static D3DBLEND OldSFunc = D3DBLEND_ONE;
static D3DBLEND OldDFunc = D3DBLEND_ONE;

//======================================================================================================
//======================================================================================================
void D3DBlendFunc (D3DBLEND SFunc, D3DBLEND DFunc)
{
#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)
	Device_SetRenderState(D3DRENDERSTATE_SRCBLEND, SFunc);
	Device_SetRenderState(D3DRENDERSTATE_DESTBLEND, DFunc);
#else
	if (SFunc != OldSFunc)
	{
		Device_SetRenderState(D3DRENDERSTATE_SRCBLEND, SFunc);
		OldSFunc = SFunc;
	}
	if (DFunc != OldDFunc)
	{
		Device_SetRenderState(D3DRENDERSTATE_DESTBLEND, DFunc);
		OldDFunc = DFunc;
	}

#endif
}

static BOOL OldBlend = FALSE;

//======================================================================================================
//======================================================================================================
void D3DBlendEnable(BOOL Enable)
{
#if !defined(GENESIS_FDNY_MATCHING) && !defined(GENESIS_FDNY_BEHAVIOR)
	if (OldBlend == Enable)
		return;
#endif

	Device_SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, Enable);

#if !defined(GENESIS_FDNY_MATCHING) && !defined(GENESIS_FDNY_BEHAVIOR)
	OldBlend = Enable;
#endif
}

static BOOL OldWrap = FALSE;

void D3DTexWrap(DWORD Stage, BOOL Wrap)
{
	if (OldWrap == Wrap)
		return;

	OldWrap = Wrap;

	if (Wrap)
	{
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESS, D3DTADDRESS_WRAP);
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	}
	else
	{
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESS, D3DTADDRESS_CLAMP);
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
		Device_SetTextureStageState(Stage, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
	}
}

void D3DZWriteEnable (BOOL Enable)
{
	Device_SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, Enable);
}

void D3DZFunc (D3DCMPFUNC Func)
{
	Device_SetRenderState(D3DRENDERSTATE_ZFUNC, Func);
}

void D3DZEnable(BOOL Enable)
{
#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)
	// The z buffer stays on: without the test everything passes
	if (Enable)
		Device_SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	else
		Device_SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
#else
	Device_SetRenderState(D3DRENDERSTATE_ZENABLE, Enable);
#endif
}

void D3DPolygonMode (D3DFILLMODE Mode)
{
	Device_SetRenderState(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);
}



