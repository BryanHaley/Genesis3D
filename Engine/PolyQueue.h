/****************************************************************************************/
/*  POLYQUEUE.H                                                                         */
/*                                                                                      */
/*  Description: Collects polygons, to give them to the driver sorted                   */
/*                                                                                      */
/*  This is not in any published version of Genesis3D: it was written for FDNY          */
/*  Firefighter, from what the game's Genesis.dll does.                                 */
/*                                                                                      */
/****************************************************************************************/
#ifndef GE_POLYQUEUE_H
#define GE_POLYQUEUE_H

#include "basetype.h"
#include "dcommon.h"

#ifdef __cplusplus
extern "C" {
#endif

// Drawn from back to front
#define POLYQUEUE_BLENDED	(DRV_RENDER_ALPHA|DRV_RENDER_BLEND|DRV_RENDER_ADD)

geBoolean GENESISCC PolyQueue_Init(DRV_Driver *Driver);
geBoolean GENESISCC PolyQueue_Shutdown(void);

geBoolean GENESISCC PolyQueue_RenderWorldPoly(DRV_TLVertex *Verts, int32 NumVerts, geRDriver_THandle *THandle, DRV_TexInfo *TexInfo, DRV_LInfo *LInfo, uint32 Flags);
geBoolean GENESISCC PolyQueue_RenderMiscPoly(DRV_TLVertex *Verts, int32 NumVerts, geRDriver_THandle *THandle, uint32 Flags, char Blended);
geBoolean GENESISCC PolyQueue_RenderGouraudPoly(DRV_TLVertex *Verts, int32 NumVerts, uint32 Flags);
geBoolean GENESISCC PolyQueue_DrawDecal(geRDriver_THandle *THandle, RECT *SRect, int32 x, int32 y);

// How the rest of the engine draws polygons: the driver itself is only used by other versions of the engine
#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)
#define Draw_WorldPoly(Driver, Verts, NumVerts, THandle, TexInfo, LInfo, Flags)		PolyQueue_RenderWorldPoly(Verts, NumVerts, THandle, TexInfo, LInfo, Flags)
#define Draw_MiscPoly(Driver, Verts, NumVerts, THandle, Flags, Blended)				PolyQueue_RenderMiscPoly(Verts, NumVerts, THandle, Flags, Blended)
#define Draw_GouraudPoly(Driver, Verts, NumVerts, Flags)							PolyQueue_RenderGouraudPoly(Verts, NumVerts, Flags)
#else
#define Draw_WorldPoly(Driver, Verts, NumVerts, THandle, TexInfo, LInfo, Flags)		(Driver)->RenderWorldPoly(Verts, NumVerts, THandle, TexInfo, LInfo, Flags)
#define Draw_MiscPoly(Driver, Verts, NumVerts, THandle, Flags, Blended)				(Driver)->RenderMiscTexturePoly(Verts, NumVerts, THandle, Flags)
#define Draw_GouraudPoly(Driver, Verts, NumVerts, Flags)							(Driver)->RenderGouraudPoly(Verts, NumVerts, Flags)
#endif

// Gives everything to the driver
geBoolean GENESISCC PolyQueue_Flush(void);

#ifdef __cplusplus
}
#endif
#endif
