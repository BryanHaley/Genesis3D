/****************************************************************************************/
/*  Plane.h                                                                             */
/*                                                                                      */
/*  Author: John Pollard                                                                */
/*  Description: Handy functions that deal with GFX_Plane's                             */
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
/*  Genesis3D Version 1.1 released November 15, 1999                                 */
/*  Copyright (C) 1999 WildTangent, Inc. All Rights Reserved           */
/*                                                                                      */
/****************************************************************************************/
#ifndef GE_PLANE_H
#define GE_PLANE_H

#include <Assert.h>
#include "Platform.h"

#include "GBSPFile.h"
#include "Vec3d.h"

#ifdef __cplusplus
extern "C" {
#endif

//=====================================================================================
//	Defines / Structure defines
//=====================================================================================

//=====================================================================================
//	Function ProtoTypes
//=====================================================================================
geBoolean GENESISCC Plane_SetEngine(geEngine *Engine);
geBoolean GENESISCC Plane_SetWorld(geWorld *World);
geBoolean GENESISCC Plane_SetGBSP(World_BSP *BSP);

int32 GENESISCC Plane_FindLeaf(const geWorld *World, int32 Node, const geVec3d *POV);

#if defined(GENESIS_FDNY_MATCHING) || defined(GENESIS_FDNY_BEHAVIOR)
#pragma float_control(precise, on, push) // rounds every step, as the original did
__inline geFloat_Exact GENESISCC Plane_PlaneDistanceFast(const GFX_Plane *Plane, const geVec3d *Point)
{
	geFloat_Exact	Dist;
	geFloat	PDist;

	PDist = Plane->Dist;

	switch (Plane->Type)
	{
		case PLANE_X:
			Dist = ((geFloat_Exact)Point->X - PDist);
			break;
		case PLANE_Y:
			Dist = ((geFloat_Exact)Point->Y - PDist);
			break;
		case PLANE_Z:
			Dist = ((geFloat_Exact)Point->Z - PDist);
			break;
	      
		default:
			Dist = GE_DOT(Point, &Plane->Normal) - PDist;
			break;
	}

	return Dist;
}
#pragma float_control(pop)
#else
geFloat GENESISCC Plane_PlaneDistanceFast(const GFX_Plane *Plane, const geVec3d *Point);
#endif
geFloat GENESISCC Plane_FaceDistanceFast(const GFX_Face *Face, const geVec3d *Point);
geFloat GENESISCC Plane_PlaneDistance(const GFX_Plane *Plane, const geVec3d *Point);
void gePlane_SetFromVerts(GFX_Plane *Plane, const geVec3d *V1, const geVec3d *V2, const geVec3d *V3);


#ifdef __cplusplus
}
#endif

#endif
