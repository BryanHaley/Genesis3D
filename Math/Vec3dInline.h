/****************************************************************************************/
/*  VEC3DINLINE.H                                                                           */
/*                                                                                      */
/*  Description: The vector functions, for the compiler to put in place                */
/*                                                                                      */
/*  FDNY Firefighter's version of the engine has these in its headers. The exported     */
/*  functions are still there, for the game.                                            */
/*                                                                                      */
/****************************************************************************************/
#ifndef GE_VEC3DINLINE_H
#define GE_VEC3DINLINE_H

#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif

__inline void geVec3d_SetInline(geVec3d *V, geFloat X, geFloat Y, geFloat Z)
{
	V->X = X;
	V->Y = Y;
	V->Z = Z;
}

__inline void geVec3d_ClearInline(geVec3d *V)
{
	V->X = 0.0f;
	V->Y = 0.0f;
	V->Z = 0.0f;
}

__inline void geVec3d_CopyInline(const geVec3d *VSrc, geVec3d *VDst)
{
	*VDst = *VSrc;
}

__inline void geVec3d_AddInline(const geVec3d *V1, const geVec3d *V2, geVec3d *V1PlusV2)
{
	V1PlusV2->X = V1->X + V2->X;
	V1PlusV2->Y = V1->Y + V2->Y;
	V1PlusV2->Z = V1->Z + V2->Z;
}

__inline void geVec3d_SubtractInline(const geVec3d *V1, const geVec3d *V2, geVec3d *V1MinusV2)
{
	V1MinusV2->X = V1->X - V2->X;
	V1MinusV2->Y = V1->Y - V2->Y;
	V1MinusV2->Z = V1->Z - V2->Z;
}

__inline void geVec3d_ScaleInline(const geVec3d *VSrc, geFloat Scale, geVec3d *VDst)
{
	VDst->X = VSrc->X * Scale;
	VDst->Y = VSrc->Y * Scale;
	VDst->Z = VSrc->Z * Scale;
}

__inline void geVec3d_AddScaledInline(const geVec3d *V1, const geVec3d *V2, geFloat Scale, geVec3d *V1PlusV2Scaled)
{
	V1PlusV2Scaled->X = V1->X + V2->X*Scale;
	V1PlusV2Scaled->Y = V1->Y + V2->Y*Scale;
	V1PlusV2Scaled->Z = V1->Z + V2->Z*Scale;
}

__inline void geVec3d_InverseInline(geVec3d *V)
{
	V->X = -V->X;
	V->Y = -V->Y;
	V->Z = -V->Z;
}

__inline void geVec3d_CrossProductInline(const geVec3d *V1, const geVec3d *V2, geVec3d *VResult)
{
	geVec3d Result;

	Result.X = V1->Y*V2->Z - V1->Z*V2->Y;
	Result.Y = V1->Z*V2->X - V1->X*V2->Z;
	Result.Z = V1->X*V2->Y - V1->Y*V2->X;
	*VResult = Result;
}

__inline geBoolean geVec3d_CompareInline(const geVec3d *V1, const geVec3d *V2, geFloat Tolerance)
{
	if (fabs(V2->X - V1->X) > Tolerance)
		return GE_FALSE;
	if (fabs(V2->Y - V1->Y) > Tolerance)
		return GE_FALSE;
	if (fabs(V2->Z - V1->Z) > Tolerance)
		return GE_FALSE;
	return GE_TRUE;
}

__inline geBoolean geVec3d_IsValidInline(const geVec3d *V)
{
	if (V == NULL)
		return GE_FALSE;
	if ((V->X * V->X) < 0.0f)
		return GE_FALSE;
	if ((V->Y * V->Y) < 0.0f)
		return GE_FALSE;
	if ((V->Z * V->Z) < 0.0f)
		return GE_FALSE;
	return GE_TRUE;
}

__inline geFloat geVec3d_LengthInline(const geVec3d *V1)
{
	return (geFloat)sqrt(geVec3d_DotProduct(V1, V1));
}

__inline geFloat geVec3d_NormalizeInline(geVec3d *V1)
{
	geFloat OneOverDist;
	geFloat Dist;

	Dist = (geFloat)sqrt(geVec3d_DotProduct(V1, V1));
	if (Dist == 0.0)
		return 0.0f;
	OneOverDist = 1.0f/Dist;
	V1->X *= OneOverDist;
	V1->Y *= OneOverDist;
	V1->Z *= OneOverDist;
	return Dist;
}

__inline geFloat geVec3d_DistanceBetweenInline(const geVec3d *V1, const geVec3d *V2)
{
	geVec3d B;

	geVec3d_Subtract(V1, V2, &B);
	return geVec3d_Length(&B);
}

__inline void geVec3d_MAInline(geVec3d *V1, geFloat Scale, const geVec3d *V2, geVec3d *V1PlusV2Scaled)
{
	V1PlusV2Scaled->X = V1->X + V2->X*Scale;
	V1PlusV2Scaled->Y = V1->Y + V2->Y*Scale;
	V1PlusV2Scaled->Z = V1->Z + V2->Z*Scale;
}

__inline geFloat geVec3d_GetElementInline(const geVec3d *V, int32 Index)
{
	return (&V->X)[Index];
}

__inline geFloat geVec3d_DotProductInline(const geVec3d *V1, const geVec3d *V2)
{
	return GE_SUM3(V1->X*V2->X, V1->Y*V2->Y, V1->Z*V2->Z);
}

#ifdef __cplusplus
}
#endif

#define geVec3d_MA(V1, Scale, V2, V1PlusV2Scaled)	geVec3d_MAInline(V1, Scale, V2, V1PlusV2Scaled)
#define geVec3d_DotProduct(V1, V2)	geVec3d_DotProductInline(V1, V2)
#define geVec3d_Set(V, X, Y, Z)	geVec3d_SetInline(V, X, Y, Z)
#define geVec3d_Clear(V)	geVec3d_ClearInline(V)
#define geVec3d_Copy(VSrc, VDst)	geVec3d_CopyInline(VSrc, VDst)
#define geVec3d_Add(V1, V2, V1PlusV2)	geVec3d_AddInline(V1, V2, V1PlusV2)
#define geVec3d_Subtract(V1, V2, V1MinusV2)	geVec3d_SubtractInline(V1, V2, V1MinusV2)
#define geVec3d_Scale(VSrc, Scale, VDst)	geVec3d_ScaleInline(VSrc, Scale, VDst)
#define geVec3d_AddScaled(V1, V2, Scale, V1PlusV2Scaled)	geVec3d_AddScaledInline(V1, V2, Scale, V1PlusV2Scaled)
#define geVec3d_Inverse(V)	geVec3d_InverseInline(V)
#define geVec3d_CrossProduct(V1, V2, VResult)	geVec3d_CrossProductInline(V1, V2, VResult)
#define geVec3d_Compare(V1, V2, Tolerance)	geVec3d_CompareInline(V1, V2, Tolerance)
#define geVec3d_IsValid(V)	geVec3d_IsValidInline(V)
#define geVec3d_Length(V1)	geVec3d_LengthInline(V1)
#define geVec3d_Normalize(V1)	geVec3d_NormalizeInline(V1)
#define geVec3d_DistanceBetween(V1, V2)	geVec3d_DistanceBetweenInline(V1, V2)
#define geVec3d_GetElement(V, Index)		geVec3d_GetElementInline(V, Index)

#endif
