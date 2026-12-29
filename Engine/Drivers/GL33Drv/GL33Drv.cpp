/****************************************************************************************/
/*  GL33Drv.cpp                                                                        */
/*                                                                                      */
/*  Description: OpenGL 3.3 driver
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
#include "GL33DrvGame.h"
#include "xtra_g3d.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

GlFunctions			gl;
Fog_Info			Fog;
int32				ScreenWidth, ScreenHeight, ViewWidth, ViewHeight;

static char			LastErrorText[512];
static SDL_Window	*Window;
static int			(*PresentHook)();
static void			(*OverlayHook)();
static int			BlackBackground;
static DRV_CacheInfo	CacheInfo;
static DRV_EngineSettings EngineSettings = {DRV_SUPPORT_ALPHA | DRV_SUPPORT_COLORKEY};

bool LoadGlFunctions()
{
	bool	Fine = true;

#define F(Result, Name, Parameters) \
	gl.Name = (Result (GL_CALL *) Parameters)SDL_GL_GetProcAddress("gl" #Name); \
	Fine = Fine && gl.Name;
	GL_FUNCTIONS(F)
#undef F
	return Fine;
}

void SetDriverError(int32 Error, const char *Text)
{
	SDL_strlcpy(LastErrorText, Text, sizeof(LastErrorText));
	GL33DRV.LastError = Error;
	GL33DRV.LastErrorStr = LastErrorText;
}

void GL33Drv_SetPresentHook(int (*Hook)())
{
	PresentHook = Hook;
}

void GL33Drv_SetBlackBackground(int IsBlack)
{
	BlackBackground = IsBlack;
}

void GL33Drv_SetOverlayHook(void (*Hook)())
{
	OverlayHook = Hook;
}

//============================================================================================
//	The picture
//============================================================================================
typedef struct
{
	GLuint	Framebuffer, ColorBuffer, DepthBuffer;			// The first line is the top
} Picture;

static Picture		Whole, View;							// View is only there if it has another size

static void DestroyPicture(Picture *Old)
{
	gl.DeleteFramebuffers(1, &Old->Framebuffer);
	gl.DeleteRenderbuffers(1, &Old->ColorBuffer);
	gl.DeleteRenderbuffers(1, &Old->DepthBuffer);
	memset(Old, 0, sizeof(*Old));
}

static bool CreatePicture(Picture *New, int32 Width, int32 Height)
{
	gl.GenRenderbuffers(1, &New->ColorBuffer);
	gl.BindRenderbuffer(GL_RENDERBUFFER, New->ColorBuffer);
	gl.RenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, Width, Height);
	gl.GenRenderbuffers(1, &New->DepthBuffer);
	gl.BindRenderbuffer(GL_RENDERBUFFER, New->DepthBuffer);
	gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, Width, Height);
	gl.GenFramebuffers(1, &New->Framebuffer);
	gl.BindFramebuffer(GL_FRAMEBUFFER, New->Framebuffer);
	gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, New->ColorBuffer);
	gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, New->DepthBuffer);
	if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		return false;
	gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	gl.DepthMask(1);
	gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	return true;
}

static bool HasView()
{
	return View.Framebuffer != 0;
}

void GL33Drv_SetSize(int Width, int Height, int NewViewWidth, int NewViewHeight)
{
	bool	IsNew = Width != ScreenWidth || Height != ScreenHeight;

	if (!IsNew && NewViewWidth == ViewWidth && NewViewHeight == ViewHeight)
		return;
	Render_Flush();
	if (IsNew)
	{
		DestroyPicture(&Whole);
		CreatePicture(&Whole, Width, Height);
	}
	DestroyPicture(&View);
	ScreenWidth = Width;
	ScreenHeight = Height;
	// Without memory for it, the view goes straight into the whole picture
	if ((NewViewWidth != Width || NewViewHeight != Height) && !CreatePicture(&View, NewViewWidth, NewViewHeight))
	{
		DestroyPicture(&View);
		NewViewWidth = Width;
		NewViewHeight = Height;
	}
	ViewWidth = NewViewWidth;
	ViewHeight = NewViewHeight;
}

// The view gets its place in the whole picture
void BeginOverlayPicture()
{
	if (HasView())
	{
		gl.BindFramebuffer(GL_READ_FRAMEBUFFER, View.Framebuffer);
		gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, Whole.Framebuffer);
		gl.BlitFramebuffer(0, 0, ViewWidth, ViewHeight, 0, 0, ScreenWidth, ScreenHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);
	}
	gl.BindFramebuffer(GL_FRAMEBUFFER, Whole.Framebuffer);
	gl.Viewport(0, 0, ScreenWidth, ScreenHeight);
}

//============================================================================================
//	Start and end
//============================================================================================
static geBoolean DRIVERCC DrvInit(DRV_DriverHook *Hook)
{
	Window = Hook->hWnd;
	ScreenWidth = Hook->Width;
	ScreenHeight = Hook->Height;
	SetDriverError(DRV_ERROR_NONE, "");
	if (!SDL_GL_GetCurrentContext() || !LoadGlFunctions())
	{
		SetDriverError(DRV_ERROR_INIT_ERROR, "This needs OpenGL 3.3.");
		return GE_FALSE;
	}
	gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
	ViewWidth = ScreenWidth;
	ViewHeight = ScreenHeight;
	return CreatePicture(&Whole, ScreenWidth, ScreenHeight) && Render_Init();
}

static geBoolean DRIVERCC DrvShutdown(void)
{
	if (!Window)
		return GE_TRUE;
	THandle_DestroyAll();
	Render_Shutdown();
	DestroyPicture(&Whole);
	DestroyPicture(&View);
	Window = NULL;
	return GE_TRUE;
}

static geBoolean DRIVERCC DrvReset(void)
{
	THandle_DestroyAll();
	return GE_TRUE;
}

static geBoolean DRIVERCC DrvUpdateWindow(void)
{
	return GE_TRUE;
}

static geBoolean DRIVERCC DrvSetActive(geBoolean Active)
{
	return GE_TRUE;
}

static geBoolean DRIVERCC DrvNativeCommand(void *Command)
{
	((geNativeCommand*)Command)->Known = GE_FALSE;
	return GE_TRUE;
}

//============================================================================================
//	What there is
//============================================================================================
static geBoolean DRIVERCC EnumSubDrivers(DRV_ENUM_DRV_CB *Cb, void *Context)
{
	Cb(0, "OpenGL 3.3", Context);
	return GE_TRUE;
}

static geBoolean DRIVERCC EnumModes(S32 Driver, char *DriverName, DRV_ENUM_MODES_CB *Cb, void *Context)
{
	Cb(0, "1024x768", 1024, 768, Context);
	return GE_TRUE;
}

static geBoolean DRIVERCC EnumPixelFormats(DRV_ENUM_PFORMAT_CB *Cb, void *Context)
{
	static geRDriver_PixelFormat	Formats[] =
	{
		{GE_PIXELFORMAT_16BIT_555_RGB, RDRIVER_PF_3D | RDRIVER_PF_COMBINE_LIGHTMAP},
		{GE_PIXELFORMAT_16BIT_4444_ARGB, RDRIVER_PF_3D | RDRIVER_PF_COMBINE_LIGHTMAP},
		{GE_PIXELFORMAT_16BIT_555_RGB, RDRIVER_PF_2D | RDRIVER_PF_CAN_DO_COLORKEY},
		{GE_PIXELFORMAT_16BIT_555_RGB, RDRIVER_PF_LIGHTMAP},
		{GE_PIXELFORMAT_16BIT_1555_ARGB, RDRIVER_PF_3D | RDRIVER_PF_COMBINE_LIGHTMAP},
	};

	for (geRDriver_PixelFormat &Format : Formats)
	{
		if (!Cb(&Format, Context))
			break;
	}
	return GE_TRUE;
}

//============================================================================================
//	Scenes
//============================================================================================
static geBoolean DRIVERCC BeginScene(geBoolean Clear, geBoolean ClearZ, RECT *WorldRect)
{
	GLbitfield	What = (Clear ? GL_COLOR_BUFFER_BIT : 0) | (ClearZ ? GL_DEPTH_BUFFER_BIT : 0);

	GL33DRV.NumRenderedPolys = 0;
	Render_BeginScene();
	if (Fog.Enable && !BlackBackground)
		gl.ClearColor(Fog.r/255.0f, Fog.g/255.0f, Fog.b/255.0f, 1.0f);
	else
		gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	gl.DepthMask(1);
	if (HasView())
	{
		gl.BindFramebuffer(GL_FRAMEBUFFER, Whole.Framebuffer);
		gl.Clear(GL_DEPTH_BUFFER_BIT);
	}
	gl.BindFramebuffer(GL_FRAMEBUFFER, HasView() ? View.Framebuffer : Whole.Framebuffer);
	gl.Viewport(0, 0, ViewWidth, ViewHeight);
	if (What)
		gl.Clear(What);
	return GE_TRUE;
}

static geBoolean DRIVERCC EndScene(void)
{
	Render_Flush();
	Render_BeginOverlay();
	if (!PresentHook || PresentHook())
		GL33Drv_Present();
	return GE_TRUE;
}

void GL33Drv_Present()
{
	int		Width, Height;

	SDL_GetWindowSizeInPixels(Window, &Width, &Height);

	// As large as fits
	int32	ShownWidth = Width, ShownHeight = Width*ScreenHeight/ScreenWidth;
	if (ShownHeight > Height)
	{
		ShownHeight = Height;
		ShownWidth = Height*ScreenWidth/ScreenHeight;
	}
	int32	Left = (Width-ShownWidth)/2, Bottom = (Height-ShownHeight)/2;

	gl.BindFramebuffer(GL_READ_FRAMEBUFFER, Whole.Framebuffer);
	gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	gl.Clear(GL_COLOR_BUFFER_BIT);
	gl.BlitFramebuffer(0, ScreenHeight, ScreenWidth, 0, Left, Bottom, Left+ShownWidth, Bottom+ShownHeight, GL_COLOR_BUFFER_BIT, GL_LINEAR);
	gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
	if (OverlayHook)
		OverlayHook();
	SDL_GL_SwapWindow(Window);
}

static geBoolean DRIVERCC DoNothing(void)
{
	return GE_TRUE;
}

static geBoolean DRIVERCC SetGamma(geFloat Gamma)
{
	return GE_TRUE;					// The engine changes its bitmaps
}

static geBoolean DRIVERCC GetGamma(geFloat *Gamma)
{
	*Gamma = 1.0f;
	return GE_TRUE;
}

static geBoolean DRIVERCC SetFogEnable(geBoolean Enable, geFloat r, geFloat g, geFloat b, geFloat Start, geFloat End)
{
	Fog.Enable = Enable;
	Fog.r = r;
	Fog.g = g;
	Fog.b = b;
	Fog.Start = Start;
	Fog.End = End;
	return GE_TRUE;
}

//============================================================================================
//	ScreenShot
//	The picture as a BMP file
//============================================================================================
static geBoolean DRIVERCC ScreenShot(const char *Name)
{
	int32				Line = (ScreenWidth*3 + 3) & ~3;
	std::vector<uint8>	Bits(Line*ScreenHeight);
	uint32				Header[13] = {54 + (uint32)Bits.size(), 0, 54, 40, (uint32)ScreenWidth, (uint32)ScreenHeight, 1 | 24<<16, 0, (uint32)Bits.size()};
	FILE				*File = fopen(Name, "wb");

	if (!File)
		return GE_FALSE;
	Render_Flush();
	gl.BindFramebuffer(GL_READ_FRAMEBUFFER, Whole.Framebuffer);
	gl.PixelStorei(GL_PACK_ALIGNMENT, 4);
	gl.ReadPixels(0, 0, ScreenWidth, ScreenHeight, GL_BGR, GL_UNSIGNED_BYTE, Bits.data());
	fwrite("BM", 1, 2, File);
	fwrite(Header, 1, sizeof(Header), File);
	for (int32 y=ScreenHeight-1; y>=0; y--)
		fwrite(&Bits[y*Line], 1, Line, File);
	return fclose(File) == 0;
}

//============================================================================================
//	The driver
//============================================================================================
DRV_Driver GL33DRV =
{
	"OpenGL 3.3 driver. v" DRV_VMAJS "." DRV_VMINS,
	DRV_VERSION_MAJOR,
	DRV_VERSION_MINOR,

	DRV_ERROR_NONE,
	LastErrorText,

	EnumSubDrivers,
	EnumModes,
	EnumPixelFormats,

	DrvInit,
	DrvShutdown,
	DrvReset,
	DrvUpdateWindow,
	DrvSetActive,
	DrvNativeCommand,

	THandle_Create,
	THandle_Destroy,
	THandle_Lock,
	THandle_UnLock,
	NULL,								// SetPalette
	NULL,								// GetPalette
	NULL,								// SetAlpha
	NULL,								// GetAlpha
	THandle_GetInfo,

	BeginScene,
	EndScene,
	DoNothing,							// BeginWorld
	DoNothing,							// EndWorld
	DoNothing,							// BeginMeshes
	DoNothing,							// EndMeshes
	DoNothing,							// BeginModels
	DoNothing,							// EndModels

	RenderGouraudPoly,
	RenderWorldPoly,
	RenderMiscTexturePoly,
	DrawDecal,

	0, 0, 0,
	&CacheInfo,
	ScreenShot,
	SetGamma,
	GetGamma,
	SetFogEnable,
	&EngineSettings,
	NULL,								// SetupLightmap, which the engine sets
	NULL								// GlobalInfo, too
};

extern "C" geBoolean DriverHook(DRV_Driver **Driver)
{
	*Driver = &GL33DRV;
	return GE_TRUE;
}
