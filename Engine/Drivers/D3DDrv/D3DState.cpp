/****************************************************************************************/
/*  D3DSTATE.CPP                                                                        */
/*                                                                                      */
/*  Description: Remembers the device's settings, so that none is set twice             */
/*                                                                                      */
/*  This is not in any published version of Genesis3D: it was written for FDNY          */
/*  Firefighter, from what the game's D3DDrv.dll does.                                  */
/*                                                                                      */
/****************************************************************************************/
#include "D3DState.h"

#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)

#define MAX_RENDER_STATES			64
#define MAX_TEXTURE_STAGES			8
#define MAX_TEXTURE_STAGE_STATES	25

// What was set last, and whether that is known
static DWORD				StageStates[MAX_TEXTURE_STAGE_STATES][MAX_TEXTURE_STAGES];
static DWORD				RenderStates[MAX_RENDER_STATES];
static bool					TextureKnown[MAX_TEXTURE_STAGES];
static bool					StageStateKnown[MAX_TEXTURE_STAGE_STATES][MAX_TEXTURE_STAGES];
static bool					InScene;
static LPDIRECT3DTEXTURE2	Textures[MAX_TEXTURE_STAGES];
static bool					RenderStateKnown[MAX_RENDER_STATES];

void __fastcall Device_ForgetStates(void)
{
	memset(RenderStateKnown, 0, sizeof(RenderStateKnown));
	memset(StageStateKnown, 0, sizeof(StageStateKnown));
	memset(TextureKnown, 0, sizeof(TextureKnown));
}

HRESULT __fastcall Device_SetRenderState(int State, DWORD Value)
{
	if (State >= 0 && State < MAX_RENDER_STATES)
	{
		if (RenderStateKnown[State] && Value == RenderStates[State])
			return DD_OK;

		HRESULT	Result = AppInfo.lpD3DDevice->SetRenderState((D3DRENDERSTATETYPE)State, Value);
		if (SUCCEEDED(Result))
		{
			RenderStates[State] = Value;
			RenderStateKnown[State] = true;
		}
		else
			RenderStateKnown[State] = false;
		return Result;
	}
	return AppInfo.lpD3DDevice->SetRenderState((D3DRENDERSTATETYPE)State, Value);
}

HRESULT __fastcall Device_GetRenderState(int State, DWORD *Value)
{
	if (State >= 0 && State < MAX_RENDER_STATES)
	{
		if (RenderStateKnown[State])
		{
			*Value = RenderStates[State];
			return DD_OK;
		}

		HRESULT	Result = AppInfo.lpD3DDevice->GetRenderState((D3DRENDERSTATETYPE)State, Value);
		if (SUCCEEDED(Result))
		{
			RenderStateKnown[State] = true;
			RenderStates[State] = *Value;
		}
		else
			RenderStateKnown[State] = false;
		return Result;
	}
	return AppInfo.lpD3DDevice->GetRenderState((D3DRENDERSTATETYPE)State, Value);
}

HRESULT __fastcall Device_BeginScene(void)
{
	if (InScene)
		return DD_OK;
	InScene = true;
	return AppInfo.lpD3DDevice->BeginScene();
}

// Leaves a scene alone that Device_BeginScene began: Device_FinishScene ends that
HRESULT __fastcall Device_EndScene(void)
{
	if (InScene)
		return DD_OK;
	return AppInfo.lpD3DDevice->EndScene();
}

HRESULT __fastcall Device_GetTextureStageState(DWORD Stage, int State, DWORD *Value)
{
	if (Stage < MAX_TEXTURE_STAGES && State >= 0 && State < MAX_TEXTURE_STAGE_STATES)
	{
		if (StageStateKnown[State][Stage])
		{
			if (Value)
				*Value = StageStates[State][Stage];
			return DD_OK;
		}

		DWORD	Current;
		HRESULT	Result = AppInfo.lpD3DDevice->GetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)State, &Current);
		if (SUCCEEDED(Result))
		{
			StageStateKnown[State][Stage] = true;
			StageStates[State][Stage] = Current;
			if (Value)
				*Value = Current;
		}
		else
			StageStateKnown[State][Stage] = false;
		return Result;
	}
	return AppInfo.lpD3DDevice->GetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)State, Value);
}

HRESULT __fastcall Device_SetTextureStageState(DWORD Stage, int State, DWORD Value)
{
	if (Stage < MAX_TEXTURE_STAGES && State >= 0 && State < MAX_TEXTURE_STAGE_STATES)
	{
		if (StageStateKnown[State][Stage] && Value == StageStates[State][Stage])
			return DD_OK;

		HRESULT	Result = AppInfo.lpD3DDevice->SetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)State, Value);
		if (SUCCEEDED(Result))
		{
			StageStates[State][Stage] = Value;
			StageStateKnown[State][Stage] = true;
		}
		else
			StageStateKnown[State][Stage] = false;
		return Result;
	}
	return AppInfo.lpD3DDevice->SetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)State, Value);
}

HRESULT __fastcall Device_SetTexture(DWORD Stage, LPDIRECT3DTEXTURE2 Texture)
{
	if (Stage < MAX_TEXTURE_STAGES)
	{
		if (TextureKnown[Stage] && Texture == Textures[Stage])
			return DD_OK;

		HRESULT	Result = AppInfo.lpD3DDevice->SetTexture(Stage, Texture);
		if (SUCCEEDED(Result))
		{
			Textures[Stage] = Texture;
			TextureKnown[Stage] = true;
		}
		else
			TextureKnown[Stage] = false;
		return Result;
	}
	return AppInfo.lpD3DDevice->SetTexture(Stage, Texture);
}

HRESULT __fastcall Device_DrawPrimitive(D3DPRIMITIVETYPE Type, DWORD Format, void *Verts, DWORD NumVerts, DWORD Flags)
{
	return AppInfo.lpD3DDevice->DrawPrimitive(Type, Format, Verts, NumVerts, Flags);
}

void __fastcall Device_Forget(void)
{
	Device_ForgetStates();
	InScene = false;
}

void __fastcall Device_FinishScene(void)
{
	if (InScene)
	{
		InScene = false;
		AppInfo.lpD3DDevice->EndScene();
	}
}

#endif
