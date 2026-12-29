/****************************************************************************************/
/*  Render.cpp                                                                        */
/*                                                                                      */
/*  Description: Draws polygons and pictures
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
#include "Shaders.h"
#include <math.h>
#include <string.h>
#include <utility>
#include <vector>

#define MAX_POLY_VERTS		512
#define MAX_BATCH_VERTS		(4*1024)
#define BUFFER_VERTS		(64*1024)

typedef struct
{
	geFloat		x, y, z;			// z is the distance from the camera
	geFloat		u, v, lu, lv;		// for the texture and the lightmap
	uint32		Color;				// ARGB
	uint8		Fog;				// 255 is none
	uint8		Unused[3];
	geFloat		Edges[4];			// of the part of the texture that a sharp picture may show
} Vertex;

typedef enum {BLEND_NONE, BLEND_ALPHA, BLEND_ADD_ALPHA, BLEND_ADD} Blend_Mode;

// What is the same for all polygons that are drawn at once
typedef struct
{
	GLuint	Texture, Lightmap;
	int32	Shading;				// see Shaders.h
	int32	Blend;
	int32	ZTest, ZWrite;
	int32	Wrap, LightmapWrap, NoFilter;
	int32	Overlay, Sharp;
} Draw_State;

static Draw_State	State, Batch;	// the next polygon's, and those of the ones collected
static int32		LastWrap;
static Vertex		Verts[MAX_BATCH_VERTS];
static int32		NumVerts, BufferUsed;
static GLuint		Program, VertexArray, VertexBuffer, Samplers[2][2];
static GLint		ShadingPlace, ScreenPlace, FogColorPlace, FogPlace, SharpnessPlace;
static bool			InOverlay;

// Some pictures over the view come before the view is done. If it has its own size, they wait here for its end
typedef struct
{
	Draw_State			State;
	std::vector<Vertex>	Verts;
} Waiting_Batch;

static std::vector<Waiting_Batch>	Waiting;
static struct {geFloat Scale, Left, Top, Sharpness;} PicturePlace = {1.0f, 0.0f, 0.0f, 1.0f};

//============================================================================================
//	Render_Init
//============================================================================================
static GLuint CompileShader(GLenum Type, const char *Text)
{
	GLuint	Shader = gl.CreateShader(Type);
	GLint	Fine;

	gl.ShaderSource(Shader, 1, &Text, NULL);
	gl.CompileShader(Shader);
	gl.GetShaderiv(Shader, GL_COMPILE_STATUS, &Fine);
	if (!Fine)
	{
		char	Error[512];
		gl.GetShaderInfoLog(Shader, sizeof(Error), NULL, Error);
		SetDriverError(DRV_ERROR_INIT_ERROR, Error);
		gl.DeleteShader(Shader);
		return 0;
	}
	return Shader;
}

bool Render_Init()
{
	GLuint	VertexShader = CompileShader(GL_VERTEX_SHADER, VertexShaderText);
	GLuint	FragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragmentShaderText);
	GLint	Fine = 0;

	Program = gl.CreateProgram();
	if (VertexShader && FragmentShader)
	{
		gl.AttachShader(Program, VertexShader);
		gl.AttachShader(Program, FragmentShader);
		gl.LinkProgram(Program);
		gl.GetProgramiv(Program, GL_LINK_STATUS, &Fine);
	}
	gl.DeleteShader(VertexShader);
	gl.DeleteShader(FragmentShader);
	if (!Fine)
		return false;

	gl.UseProgram(Program);
	ShadingPlace = gl.GetUniformLocation(Program, "Shading");
	ScreenPlace = gl.GetUniformLocation(Program, "Screen");
	FogColorPlace = gl.GetUniformLocation(Program, "FogColor");
	FogPlace = gl.GetUniformLocation(Program, "HasFog");
	SharpnessPlace = gl.GetUniformLocation(Program, "Sharpness");
	gl.Uniform1i(gl.GetUniformLocation(Program, "Texture"), 0);
	gl.Uniform1i(gl.GetUniformLocation(Program, "Lightmap"), 1);

	gl.GenVertexArrays(1, &VertexArray);
	gl.BindVertexArray(VertexArray);
	gl.GenBuffers(1, &VertexBuffer);
	gl.BindBuffer(GL_ARRAY_BUFFER, VertexBuffer);
	gl.BufferData(GL_ARRAY_BUFFER, BUFFER_VERTS*sizeof(Vertex), NULL, GL_STREAM_DRAW);
	BufferUsed = 0;
	gl.VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void*)offsetof(Vertex, x));
	gl.VertexAttribPointer(1, 4, GL_FLOAT, 0, sizeof(Vertex), (void*)offsetof(Vertex, u));
	gl.VertexAttribPointer(2, GL_BGRA, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void*)offsetof(Vertex, Color));
	gl.VertexAttribPointer(3, 1, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void*)offsetof(Vertex, Fog));
	gl.VertexAttribPointer(4, 4, GL_FLOAT, 0, sizeof(Vertex), (void*)offsetof(Vertex, Edges));
	for (int32 i=0; i<5; i++)
		gl.EnableVertexAttribArray(i);

	gl.GenSamplers(4, &Samplers[0][0]);
	for (int32 Wrap=0; Wrap<2; Wrap++)
	{
		for (int32 NoFilter=0; NoFilter<2; NoFilter++)
		{
			GLuint	Sampler = Samplers[Wrap][NoFilter];

			gl.SamplerParameteri(Sampler, GL_TEXTURE_WRAP_S, Wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE);
			gl.SamplerParameteri(Sampler, GL_TEXTURE_WRAP_T, Wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE);
			gl.SamplerParameteri(Sampler, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			gl.SamplerParameteri(Sampler, GL_TEXTURE_MAG_FILTER, NoFilter ? GL_NEAREST : GL_LINEAR);
		}
	}
	memset(&State, 0, sizeof(State));
	State.Wrap = State.LightmapWrap = LastWrap = 1;
	NumVerts = 0;
	return true;
}

void Render_Shutdown()
{
	NumVerts = 0;
	gl.DeleteSamplers(4, &Samplers[0][0]);
	gl.DeleteBuffers(1, &VertexBuffer);
	gl.DeleteVertexArrays(1, &VertexArray);
	gl.DeleteProgram(Program);
}

//============================================================================================
//	Render_BeginScene
//	Other parts of the program may have used OpenGL since the last one
//============================================================================================
void Render_BeginScene()
{
	gl.Disable(GL_CULL_FACE);
	gl.Disable(GL_SCISSOR_TEST);
	gl.Enable(GL_DEPTH_CLAMP);
	gl.UseProgram(Program);
	gl.BindVertexArray(VertexArray);
	gl.BindBuffer(GL_ARRAY_BUFFER, VertexBuffer);
	gl.Uniform2f(ScreenPlace, (GLfloat)ViewWidth, (GLfloat)ViewHeight);
	InOverlay = false;
	Waiting.clear();
	gl.Uniform3f(FogColorPlace, (GLfloat)((int32)Fog.r/255.0f), (GLfloat)((int32)Fog.g/255.0f), (GLfloat)((int32)Fog.b/255.0f));
	gl.Uniform1i(FogPlace, Fog.Enable);
}

void Render_BeginOverlay()
{
	if (InOverlay)
		return;
	Render_Flush();
	InOverlay = true;
	BeginOverlayPicture();
	gl.Uniform2f(ScreenPlace, (GLfloat)ScreenWidth, (GLfloat)ScreenHeight);
	for (const Waiting_Batch &Next : std::exchange(Waiting, {}))
	{
		Batch = Next.State;
		NumVerts = (int32)Next.Verts.size();
		memcpy(Verts, Next.Verts.data(), NumVerts*sizeof(Vertex));
		Render_Flush();
	}
}

void GL33Drv_SetPicturePlace(float Scale, float Left, float Top, float Sharpness)
{
	// What waits still belongs to the old one
	if (PicturePlace.Sharpness != Sharpness)
	{
		Render_Flush();
		if (Waiting.size())
			Render_BeginOverlay();
	}
	PicturePlace = {Scale, Left, Top, Sharpness};
}

//============================================================================================
//	Render_Flush
//============================================================================================
void Render_Flush()
{
	static const GLenum	Blends[][2] = {{GL_ONE, GL_ZERO}, {GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA}, {GL_SRC_ALPHA, GL_ONE}, {GL_ONE, GL_ONE}};

	if (!NumVerts)
		return;
	if (Batch.Overlay && !InOverlay && (ViewWidth != ScreenWidth || ViewHeight != ScreenHeight))
	{
		Waiting.push_back({Batch, std::vector<Vertex>(Verts, Verts+NumVerts)});
		NumVerts = 0;
		return;
	}

	if (Batch.Blend == BLEND_NONE)
		gl.Disable(GL_BLEND);
	else
	{
		gl.Enable(GL_BLEND);
		gl.BlendFunc(Blends[Batch.Blend][0], Blends[Batch.Blend][1]);
	}
	// Without the test OpenGL doesn't write a depth, either, but the game clears it that way for the player's tool
	if (Batch.ZTest || Batch.ZWrite)
		gl.Enable(GL_DEPTH_TEST);
	else
		gl.Disable(GL_DEPTH_TEST);
	gl.DepthFunc(Batch.ZTest ? GL_LEQUAL : GL_ALWAYS);
	gl.DepthMask((GLboolean)Batch.ZWrite);

	gl.ActiveTexture(GL_TEXTURE0+1);
	gl.BindTexture(GL_TEXTURE_2D, Batch.Lightmap);
	gl.BindSampler(1, Samplers[Batch.LightmapWrap][0]);
	gl.ActiveTexture(GL_TEXTURE0);
	gl.BindTexture(GL_TEXTURE_2D, Batch.Texture);
	gl.BindSampler(0, Samplers[Batch.Wrap][Batch.NoFilter]);
	gl.Uniform1i(ShadingPlace, Batch.Shading);
	gl.Uniform1f(SharpnessPlace, Batch.Sharp ? PicturePlace.Sharpness : 1.0f);

	if (BufferUsed + NumVerts > BUFFER_VERTS)
	{
		// A new one, as the graphics card may still be reading the old
		gl.BufferData(GL_ARRAY_BUFFER, BUFFER_VERTS*sizeof(Vertex), NULL, GL_STREAM_DRAW);
		BufferUsed = 0;
	}
	gl.BufferSubData(GL_ARRAY_BUFFER, BufferUsed*sizeof(Vertex), NumVerts*sizeof(Vertex), Verts);
	gl.DrawArrays(GL_TRIANGLES, BufferUsed, NumVerts);
	BufferUsed += NumVerts;
	NumVerts = 0;
}

void Render_BeforeChange(GLuint Texture)
{
	if (Texture == Batch.Texture || Texture == Batch.Lightmap)
		Render_Flush();
}

static void AddPoly(const Vertex *Poly, int32 NumPoints)
{
	if (NumPoints < 3)
		return;
	if (memcmp(&State, &Batch, sizeof(State)) || NumVerts + (NumPoints-2)*3 > MAX_BATCH_VERTS)
		Render_Flush();
	Batch = State;
	for (int32 i=2; i<NumPoints; i++)
	{
		Verts[NumVerts++] = Poly[0];
		Verts[NumVerts++] = Poly[i-1];
		Verts[NumVerts++] = Poly[i];
	}
}

//============================================================================================
//	What the flags of a polygon mean
//============================================================================================
// The original remembers one setting for both of its texture stages, so not every change reaches the texture's
static void SetWrap(int32 *Stage, int32 Wrap)
{
	if (LastWrap != Wrap)
		*Stage = LastWrap = Wrap;
}

static void SetupFlags(uint32 Flags)
{
	if (Flags & DRV_RENDER_ADD)
		State.Blend = BLEND_ADD_ALPHA;
	else
		State.Blend = Flags & (DRV_RENDER_ALPHA|DRV_RENDER_BLEND) ? BLEND_ALPHA : BLEND_NONE;
	State.NoFilter = Flags & DRV_RENDER_NO_FILTER ? 1 : 0;
	State.ZTest = Flags & DRV_RENDER_NO_ZMASK ? 0 : 1;
	State.ZWrite = Flags & DRV_RENDER_NO_ZWRITE ? 0 : 1;
	State.Overlay = Flags & DRV_RENDER_OVERLAY ? 1 : 0;
	State.Sharp = Flags & DRV_RENDER_SHARP ? 1 : 0;
	State.Texture = State.Lightmap = 0;
	SetWrap(&State.Wrap, Flags & DRV_RENDER_CLAMP_UV ? 0 : 1);
}

// How much of a vertex shows through the fog
static uint8 GetFog(geFloat z)
{
	if (!Fog.Enable)
		return 0;
	if (z > Fog.End)
		z = Fog.End;
	uint32	Value = (uint32)((Fog.End-z)/(Fog.End-Fog.Start)*255.0f);
	return (uint8)(Value > 255 ? 255 : Value);
}

// Some colors are out of range, such as those of a full heat bar. They reach into the next one, as they did in the original
static uint32 ToByte(geFloat Value)
{
	return (uint32)(int32)Value;
}

static void SetVertex(Vertex *To, const DRV_TLVertex *From, geFloat Alpha)
{
	To->x = From->x;
	To->y = From->y;
	To->z = From->z;
	To->Color = ToByte(Alpha)<<24 | ToByte(From->r)<<16 | ToByte(From->g)<<8 | ToByte(From->b);
	To->Fog = GetFog(From->z);
	To->u = To->v = To->lu = To->lv = 0.0f;
}

static int32 GetMipLevel(const DRV_TLVertex *Verts, int32 NumVerts, geFloat ScaleU, geFloat ScaleV, int32 MaxMipLevel)
{
	geFloat	MipScale = 999999.0f;
	int32	Mip;

	if (MaxMipLevel == 0)
		return 0;

	for (int32 i=0; i<NumVerts; i++)
	{
		const DRV_TLVertex	*pVert0 = &Verts[i], *pVert1 = &Verts[(i+1)%NumVerts];
		geFloat				du = (pVert1->u - pVert0->u)*ScaleU, dv = (pVert1->v - pVert0->v)*ScaleV;
		geFloat				dx = pVert1->x - pVert0->x, dy = pVert1->y - pVert0->y;
		geFloat				MipScaleT = (du*du + dv*dv) / (dx*dx + dy*dy);

		if (MipScaleT < MipScale)
			MipScale = MipScaleT;			// The one closest to the eye
	}

	if (MipScale <= 4)
		Mip = 0;
	else if (MipScale <= 15)
		Mip = 1;
	else if (MipScale <= 40)
		Mip = 2;
	else
		Mip = 3;
	return Mip > MaxMipLevel ? MaxMipLevel : Mip;
}

// A picture may be next to others in its texture. This keeps it apart from them, by half a texel
static void SetEdges(Vertex *Poly, int32 NumPoints, int32 Width, int32 Height)
{
	geFloat	Edges[4] = {Poly[0].u, Poly[0].v, Poly[0].u, Poly[0].v};

	for (int32 i=1; i<NumPoints; i++)
	{
		Edges[0] = fminf(Edges[0], Poly[i].u);
		Edges[1] = fminf(Edges[1], Poly[i].v);
		Edges[2] = fmaxf(Edges[2], Poly[i].u);
		Edges[3] = fmaxf(Edges[3], Poly[i].v);
	}
	Edges[0] += 0.5f/Width;
	Edges[1] += 0.5f/Height;
	Edges[2] -= 0.5f/Width;
	Edges[3] -= 0.5f/Height;
	for (int32 i=0; i<NumPoints; i++)
		memcpy(Poly[i].Edges, Edges, sizeof(Edges));
}

//============================================================================================
//	RenderGouraudPoly
//============================================================================================
geBoolean DRIVERCC RenderGouraudPoly(DRV_TLVertex *Pnts, int32 NumPoints, uint32 Flags)
{
	Vertex	Poly[MAX_POLY_VERTS];

	if (NumPoints > MAX_POLY_VERTS)
		return GE_FALSE;

	SetupFlags(Flags);
	State.Shading = SHADING_COLOR;
	for (int32 i=0; i<NumPoints; i++)
		SetVertex(&Poly[i], &Pnts[i], Pnts[i].a);
	AddPoly(Poly, NumPoints);
	return GE_TRUE;
}

//============================================================================================
//	RenderMiscTexturePoly
//============================================================================================
geBoolean DRIVERCC RenderMiscTexturePoly(DRV_TLVertex *Pnts, int32 NumPoints, geRDriver_THandle *THandle, uint32 Flags)
{
	Vertex	Poly[MAX_POLY_VERTS];
	geFloat	InvScale = 1.0f / (geFloat)(1<<THandle->Log);
	int32	MipLevel;

	if (NumPoints > MAX_POLY_VERTS)
		return GE_FALSE;

	SetupFlags(Flags);
	State.Shading = SHADING_TEXTURE;
	MipLevel = GetMipLevel(Pnts, NumPoints, (geFloat)THandle->Width, (geFloat)THandle->Height, (int32)THandle->Mips.size()-1);
	State.Texture = THandle_GetTexture(THandle, MipLevel);

	for (int32 i=0; i<NumPoints; i++)
	{
		SetVertex(&Poly[i], &Pnts[i], Flags & DRV_RENDER_ALPHA ? Pnts[0].a : 255.0f);
		Poly[i].u = Pnts[i].u*(geFloat)THandle->Width*InvScale;
		Poly[i].v = Pnts[i].v*(geFloat)THandle->Height*InvScale;
		if (Flags & (DRV_RENDER_ADD|DRV_RENDER_NO_FOG))
			Poly[i].Fog = 255;
	}
	if (State.Sharp)
		SetEdges(Poly, NumPoints, THandle->Mips[MipLevel].Size, THandle->Mips[MipLevel].Size);
	AddPoly(Poly, NumPoints);
	return GE_TRUE;
}

//============================================================================================
//	RenderWorldPoly
//============================================================================================
geBoolean DRIVERCC RenderWorldPoly(DRV_TLVertex *Pnts, int32 NumPoints, geRDriver_THandle *THandle, DRV_TexInfo *TexInfo, DRV_LInfo *LInfo, uint32 Flags)
{
	Vertex		Poly[MAX_POLY_VERTS];
	geFloat		ScaleU = 1.0f / TexInfo->DrawScaleU, ScaleV = 1.0f / TexInfo->DrawScaleV;
	geFloat		InvScale = 1.0f / (geFloat)(1<<THandle->Log);
	geBoolean	Dynamic;

	if (NumPoints > MAX_POLY_VERTS)
		return GE_FALSE;
	if (Flags & DRV_RENDER_BLEND)
		LInfo = NULL;

	SetupFlags(Flags);
	GL33DRV.NumRenderedPolys++;
	State.Shading = SHADING_TEXTURE;
	State.Texture = THandle_GetTexture(THandle, GetMipLevel(Pnts, NumPoints, ScaleU, ScaleV, (int32)THandle->Mips.size()-1));

	for (int32 i=0; i<NumPoints; i++)
	{
		SetVertex(&Poly[i], &Pnts[i], Flags & DRV_RENDER_ALPHA ? Pnts[i].a : 255.0f);
		Poly[i].u = (Pnts[i].u*ScaleU + TexInfo->ShiftU)*InvScale;
		Poly[i].v = (Pnts[i].v*ScaleV + TexInfo->ShiftV)*InvScale;
	}
	if (LInfo)
	{
		// A light is in the middle of 16 by 16 texels
		geFloat	InvLScale = 1.0f / (geFloat)((1<<LInfo->THandle->Log)<<4);

		for (int32 i=0; i<NumPoints; i++)
		{
			Poly[i].lu = (Pnts[i].u - (geFloat)LInfo->MinU + 8.0f)*InvLScale;
			Poly[i].lv = (Pnts[i].v - (geFloat)LInfo->MinV + 8.0f)*InvLScale;
		}
		SetWrap(&State.LightmapWrap, 0);
		State.Shading = SHADING_LIGHTMAP;
		GL33DRV.SetupLightmap(LInfo, &Dynamic);
		State.Lightmap = THandle_GetLightmap(LInfo, LMAP_TYPE_LIGHT);
	}
	AddPoly(Poly, NumPoints);

	if (LInfo && LInfo->RGBLight[LMAP_TYPE_FOG])
	{
		State.Blend = BLEND_ADD;
		State.Shading = SHADING_ONLY_LIGHTMAP;
		State.Lightmap = THandle_GetLightmap(LInfo, LMAP_TYPE_FOG);
		AddPoly(Poly, NumPoints);
	}
	return GE_TRUE;
}

//============================================================================================
//	DrawDecal
//	A picture without a depth. Pixels with the color key aren't drawn
//============================================================================================
geBoolean DRIVERCC DrawDecal(geRDriver_THandle *THandle, RECT *SRect, int32 x, int32 y)
{
	RECT	All = {0, 0, THandle->Width, THandle->Height}, Part = SRect ? *SRect : All;
	int32	Width = Part.right - Part.left, Height = Part.bottom - Part.top;
	bool	IsExact = PicturePlace.Scale == 1.0f && ScreenWidth == 1024 && ScreenHeight == 768;

	if (SRect)
	{
		Width++;
		Height++;
	}
	if (IsExact && (x+Width <= 0 || y+Height <= 0 || x >= ScreenWidth || y >= ScreenHeight))
		return GE_TRUE;

	// This leaves out the last line and column, as the original did
	if (IsExact && x+Width >= ScreenWidth-1)
		Part.right -= x+Width - (ScreenWidth-1);
	if (IsExact && y+Height >= ScreenHeight-1)
		Part.bottom -= y+Height - (ScreenHeight-1);
	if (IsExact && x < 0)
	{
		Part.left -= x;
		x = 0;
	}
	if (IsExact && y < 0)
	{
		Part.top -= y;
		y = 0;
	}
	Width = Part.right - Part.left;
	Height = Part.bottom - Part.top;
	if (Width <= 0 || Height <= 0)
		return GE_TRUE;

	State.Shading = SHADING_PICTURE;
	State.Blend = BLEND_NONE;
	State.ZTest = State.ZWrite = 0;
	State.NoFilter = PicturePlace.Scale == 1.0f ? 1 : 0;
	State.Overlay = 1;
	State.Sharp = !State.NoFilter;
	State.Lightmap = 0;
	State.Texture = THandle_GetTexture(THandle, 0);

	static const int32	Corners[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
	Vertex				Poly[4];

	for (int32 i=0; i<4; i++)
	{
		int32	Right = Corners[i][0]*Width, Down = Corners[i][1]*Height;

		memset(&Poly[i], 0xff, sizeof(Vertex));
		Poly[i].x = roundf((geFloat)(x+Right)*PicturePlace.Scale + PicturePlace.Left) - 0.5f;	// The middle of a pixel is at 0
		Poly[i].y = roundf((geFloat)(y+Down)*PicturePlace.Scale + PicturePlace.Top) - 0.5f;
		Poly[i].z = 1.0f;
		Poly[i].u = (geFloat)(Part.left+Right) / (geFloat)THandle->Mips[0].Size;
		Poly[i].v = (geFloat)(Part.top+Down) / (geFloat)THandle->Mips[0].Height;
		Poly[i].lu = Poly[i].lv = 0.0f;
	}
	SetEdges(Poly, 4, THandle->Mips[0].Size, THandle->Mips[0].Height);
	AddPoly(Poly, 4);
	return GE_TRUE;
}
