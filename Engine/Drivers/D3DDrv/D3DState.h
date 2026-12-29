/****************************************************************************************/
/*  D3DSTATE.H                                                                          */
/*                                                                                      */
/*  Description: Remembers the device's settings, so that none is set twice             */
/*                                                                                      */
/*  This is not in any published version of Genesis3D: it was written for FDNY          */
/*  Firefighter, from what the game's D3DDrv.dll does.                                  */
/*                                                                                      */
/****************************************************************************************/
#ifndef D3DSTATE_H
#define D3DSTATE_H

#include "D3D_Main.h"

#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)

HRESULT __fastcall Device_SetRenderState(int State, DWORD Value);
HRESULT __fastcall Device_GetRenderState(int State, DWORD *Value);
HRESULT __fastcall Device_SetTextureStageState(DWORD Stage, int State, DWORD Value);
HRESULT __fastcall Device_GetTextureStageState(DWORD Stage, int State, DWORD *Value);
HRESULT __fastcall Device_SetTexture(DWORD Stage, LPDIRECT3DTEXTURE2 Texture);
HRESULT __fastcall Device_DrawPrimitive(D3DPRIMITIVETYPE Type, DWORD Format, void *Verts, DWORD NumVerts, DWORD Flags);
HRESULT __fastcall Device_BeginScene(void);
HRESULT __fastcall Device_EndScene(void);
void __fastcall Device_FinishScene(void);
void __fastcall Device_ForgetStates(void);
void __fastcall Device_Forget(void);		// For a new device

#else

#define Device_SetRenderState(State, Value)							AppInfo.lpD3DDevice->SetRenderState((D3DRENDERSTATETYPE)(State), Value)
#define Device_GetRenderState(State, Value)							AppInfo.lpD3DDevice->GetRenderState((D3DRENDERSTATETYPE)(State), Value)
#define Device_SetTextureStageState(Stage, State, Value)			AppInfo.lpD3DDevice->SetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)(State), Value)
#define Device_GetTextureStageState(Stage, State, Value)			AppInfo.lpD3DDevice->GetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)(State), Value)
#define Device_SetTexture(Stage, Texture)							AppInfo.lpD3DDevice->SetTexture(Stage, Texture)
#define Device_DrawPrimitive(Type, Format, Verts, NumVerts, Flags)	AppInfo.lpD3DDevice->DrawPrimitive(Type, Format, Verts, NumVerts, Flags)
#define Device_BeginScene()											AppInfo.lpD3DDevice->BeginScene()
#define Device_EndScene()											AppInfo.lpD3DDevice->EndScene()

#endif
#endif
