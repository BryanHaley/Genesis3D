/****************************************************************************************/
/*  Shaders.h                                                                        */
/*                                                                                      */
/*  Description: How the pixels of a polygon get their colors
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
#pragma once

#define SHADING_COLOR			0		// Only the vertices' colors
#define SHADING_TEXTURE			1		// The texture, times that
#define SHADING_LIGHTMAP		2		// The lightmap, times that
#define SHADING_ONLY_LIGHTMAP	3		// Fog that is in a lightmap
#define SHADING_PICTURE			4		// A 2d picture

// The engine has already put the vertices on the screen. Their distance is what makes textures go into the depth.
static const char VertexShaderText[] = R"(#version 330 core
layout(location = 0) in vec3 Position;
layout(location = 1) in vec4 Places;
layout(location = 2) in vec4 Color;
layout(location = 3) in float Fog;
layout(location = 4) in vec4 Edges;
uniform vec2 Screen;
out vec4 PixelColor;
out vec4 PixelPlaces;
out float PixelFog;
flat out vec4 PixelEdges;

void main()
{
	vec2 Place = (Position.xy + 0.5) / Screen * 2.0 - 1.0;
	// The depth is 1 - 1/z. The picture is upside down, so that pixels on an edge go where the original had them.
	gl_Position = vec4(Place.x * Position.z, Place.y * Position.z, Position.z - 2.0, Position.z);
	PixelColor = Color;
	PixelPlaces = Places;
	PixelFog = Fog;
	PixelEdges = Edges;
}
)";

static const char FragmentShaderText[] = R"(#version 330 core
in vec4 PixelColor;
in vec4 PixelPlaces;
in float PixelFog;
flat in vec4 PixelEdges;
uniform sampler2D Texture;
uniform sampler2D Lightmap;
uniform int Shading;
uniform bool HasFog;
uniform vec3 FogColor;
uniform float Sharpness;
out vec4 Result;

// Between two of the texture's pixels the color changes over a part of the way, which is smaller the larger they are
vec4 GetTexture()
{
	if (Sharpness <= 1.0)
		return texture(Texture, PixelPlaces.xy);
	vec2 Size = textureSize(Texture, 0);
	vec2 Place = PixelPlaces.xy * Size - 0.5;
	vec2 First = floor(Place);
	Place = (First + clamp((Place - First - 0.5) * Sharpness + 0.5, 0.0, 1.0) + 0.5) / Size;
	return texture(Texture, clamp(Place, PixelEdges.xy, PixelEdges.zw));
}

void main()
{
	Result = PixelColor;
	if (Shading == 4)
	{
		Result = GetTexture();
		if (Result.a < 0.5)
			discard;
		Result.rgb /= Result.a;
		return;
	}
	if (Shading == 1 || Shading == 2)
		Result *= GetTexture();
	if (Shading == 2)
		Result *= vec4(texture(Lightmap, PixelPlaces.zw).rgb, PixelColor.a);
	if (Shading == 3)
		Result.rgb = texture(Lightmap, PixelPlaces.zw).rgb;
	if (HasFog)
		Result.rgb = mix(FogColor, Result.rgb, PixelFog);
}
)";
