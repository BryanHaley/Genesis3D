/****************************************************************************************/
/*  POLYQUEUE.C                                                                         */
/*                                                                                      */
/*  Description: Collects polygons, to give them to the driver sorted                   */
/*                                                                                      */
/*  This is not in any published version of Genesis3D: it was written for FDNY          */
/*  Firefighter, from what the game's Genesis.dll does.                                 */
/*                                                                                      */
/****************************************************************************************/
#include "Platform.h"
#include <stdlib.h>
#include <string.h>

#include "PolyQueue.h"

#define MAX_POLYS	4096
#define MAX_VERTS	(4096*4)
#define MAX_DECALS	4096

typedef enum
{
	POLY_WORLD,
	POLY_MISC,
	POLY_GOURAUD
} PolyKind;

typedef struct
{
	PolyKind			Kind;
	DRV_TLVertex		*Verts;
	int32				NumVerts;
	geRDriver_THandle	*THandle;
	DRV_TexInfo			TexInfo;
	DRV_LInfo			*LInfo;
	uint32				Flags;
	geFloat				Nearest;		// The smallest z, when sorted from back to front
} Poly;

typedef int (*PolyCompare)(const void *, const void *);

typedef struct
{
	Poly				Polys[MAX_POLYS];
	DRV_TLVertex		Verts[MAX_VERTS];
	int32				NumPolys;
	int32				NumVerts;
	PolyCompare			Compare;		// NULL keeps the order
	Poly				*Order[MAX_POLYS];
} PolyList;

typedef struct
{
	RECT				Rect;
	char				HasRect;
	int32				x;
	int32				y;
	geRDriver_THandle	*THandle;
} Decal;

static int32		NumDecals;
static Decal		Decals[MAX_DECALS];
static DRV_Driver	*Driver;
static PolyList		Solid;
static PolyList		Later;
static PolyList		Blended;

PolyList * GENESISCC PolyList_Clear(PolyList *List)
{
	memset(List, 0, sizeof(*List));
	return List;
}

// Forgets the polygons, once they are drawn
void PolyList_Empty(PolyList *List)
{
	List->NumPolys = 0;
	List->NumVerts = 0;
}

// Polygons with the same texture together, and then the nearest first
int CompareTextures(const void *a, const void *b)
{
	const Poly	*Poly1 = *(const Poly **)a;
	const Poly	*Poly2 = *(const Poly **)b;

	if (a == b)
		return 0;
	if (Poly1->THandle < Poly2->THandle)
		return -1;
	if (Poly1->THandle > Poly2->THandle)
		return 1;
	if (Poly1->Verts->z < Poly2->Verts->z)
		return -1;
	if (Poly1->Verts->z > Poly2->Verts->z)
		return 1;
	return 0;
}

// The farthest first
int CompareDistances(const void *a, const void *b)
{
	const Poly	*Poly1 = *(const Poly **)a;
	const Poly	*Poly2 = *(const Poly **)b;

	if (a == b)
		return 0;
	if (Poly1->Nearest < Poly2->Nearest)
		return 1;
	if (Poly1->Nearest > Poly2->Nearest)
		return -1;
	if (Poly1 < Poly2)
		return -1;
	return Poly1 > Poly2;
}

void PolyList_Sort(PolyList *List)
{
	Poly		*Current;
	Poly		**Order;
	int			i, k;

	Current = List->Polys;
	Order = List->Order;

	if (List->Compare == CompareDistances)
	{
		for (i=List->NumPolys; i>0; i--)
		{
			Current->Nearest = Current->Verts[0].z;

			for (k=1; k<Current->NumVerts; k++)
			{
				if (Current->Verts[k].z < Current->Nearest)
					Current->Nearest = Current->Verts[k].z;
			}

			*Order++ = Current++;
		}
	}
	else
	{
		for (i=List->NumPolys; i>0; i--)
			*Order++ = Current++;
	}

	qsort(List->Order, List->NumPolys, sizeof(Poly*), List->Compare);
}

void Poly_Render(Poly *Current)
{
	switch (Current->Kind)
	{
		case POLY_WORLD:
			Driver->RenderWorldPoly(Current->Verts, Current->NumVerts, Current->THandle, &Current->TexInfo, Current->LInfo, Current->Flags);
			break;
		case POLY_MISC:
			Driver->RenderMiscTexturePoly(Current->Verts, Current->NumVerts, Current->THandle, Current->Flags);
			break;
		case POLY_GOURAUD:
			Driver->RenderGouraudPoly(Current->Verts, Current->NumVerts, Current->Flags);
			break;
	}
}

void PolyList_Flush(PolyList *List)
{
	Poly	*Current;
	int		i;

	if (List->Compare)
	{
		PolyList_Sort(List);

		for (i=0; i<List->NumPolys; i++)
			Poly_Render(List->Order[i]);
	}
	else
	{
		Current = List->Polys;
		for (i=0; i<List->NumPolys; i++)
			Poly_Render(Current++);
	}

	PolyList_Empty(List);
}

void GENESISCC PolyQueue_Add(DRV_TLVertex *Verts, int32 NumVerts, geRDriver_THandle *THandle, DRV_TexInfo *TexInfo, DRV_LInfo *LInfo, uint32 Flags, PolyKind Kind)
{
	PolyList	*List;
	Poly		*New;

	if (!NumVerts)
		return;

	if (Flags & DRV_RENDER_LATER)
		List = &Later;
	else
	{
		List = &Solid;
		if (Flags & POLYQUEUE_BLENDED)
			List = &Blended;
	}

	if (List->NumPolys >= MAX_POLYS-1 || List->NumVerts + NumVerts >= MAX_VERTS)
		PolyList_Flush(List);

	New = &List->Polys[List->NumPolys++];
	New->NumVerts = NumVerts;
	New->Verts = &List->Verts[List->NumVerts];
	List->NumVerts += NumVerts;
	memcpy(New->Verts, Verts, sizeof(DRV_TLVertex)*NumVerts);
	New->THandle = THandle;
	if (TexInfo)
		New->TexInfo = *TexInfo;
	New->LInfo = LInfo;
	New->Flags = Flags;
	New->Kind = Kind;
}

geBoolean GENESISCC PolyQueue_RenderWorldPoly(DRV_TLVertex *Verts, int32 NumVerts, geRDriver_THandle *THandle, DRV_TexInfo *TexInfo, DRV_LInfo *LInfo, uint32 Flags)
{
	if (Flags & DRV_RENDER_FLUSH)
		Driver->RenderWorldPoly(Verts, NumVerts, THandle, TexInfo, LInfo, Flags);
	else
		PolyQueue_Add(Verts, NumVerts, THandle, TexInfo, LInfo, Flags, POLY_WORLD);
	return GE_TRUE;
}

geBoolean GENESISCC PolyQueue_RenderMiscPoly(DRV_TLVertex *Verts, int32 NumVerts, geRDriver_THandle *THandle, uint32 Flags, char Blended)
{
	if (Blended)
		Flags |= DRV_RENDER_ALPHA|DRV_RENDER_BLEND;

	if (Flags & DRV_RENDER_FLUSH)
		Driver->RenderMiscTexturePoly(Verts, NumVerts, THandle, Flags);
	else
		PolyQueue_Add(Verts, NumVerts, THandle, NULL, NULL, Flags, POLY_MISC);
	return GE_TRUE;
}

geBoolean GENESISCC PolyQueue_RenderGouraudPoly(DRV_TLVertex *Verts, int32 NumVerts, uint32 Flags)
{
	if (Flags & DRV_RENDER_FLUSH)
		Driver->RenderGouraudPoly(Verts, NumVerts, Flags);
	else
		PolyQueue_Add(Verts, NumVerts, NULL, NULL, NULL, Flags, POLY_GOURAUD);
	return GE_TRUE;
}

geBoolean GENESISCC PolyQueue_DrawDecal(geRDriver_THandle *THandle, RECT *SRect, int32 x, int32 y)
{
	if (NumDecals < MAX_DECALS)
	{
		if (SRect)
		{
			Decals[NumDecals].Rect = *SRect;
			Decals[NumDecals].HasRect = 1;
		}
		else
			Decals[NumDecals].HasRect = 0;

		Decals[NumDecals].THandle = THandle;
		Decals[NumDecals].x = x;
		Decals[NumDecals].y = y;
		NumDecals++;
	}
	return GE_FALSE;
}

geBoolean GENESISCC PolyQueue_Flush(void)
{
	int		i;

	PolyList_Flush(&Solid);
	PolyList_Flush(&Blended);
	PolyList_Flush(&Later);

	for (i=0; i<NumDecals; i++)
	{
		if (Decals[i].HasRect)
			Driver->DrawDecal(Decals[i].THandle, &Decals[i].Rect, Decals[i].x, Decals[i].y);
		else
			Driver->DrawDecal(Decals[i].THandle, NULL, Decals[i].x, Decals[i].y);
	}

	NumDecals = 0;
	return GE_TRUE;
}

geBoolean GENESISCC PolyQueue_Init(DRV_Driver *NewDriver)
{
	Solid.NumVerts = Solid.NumPolys = 0;
	Blended.NumVerts = Blended.NumPolys = 0;
	Later.NumVerts = Later.NumPolys = 0;
	NumDecals = 0;
	Driver = NewDriver;
	Solid.Compare = CompareTextures;
	Blended.Compare = CompareDistances;
	return GE_TRUE;
}

geBoolean GENESISCC PolyQueue_Shutdown(void)
{
	Driver = NULL;
	return GE_TRUE;
}
