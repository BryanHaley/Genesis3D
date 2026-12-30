/****************************************************************************************/
/*  XFORM3DINLINE.H                                                                         */
/*                                                                                      */
/*  Description: The matrix functions, for the compiler to put in place                */
/*                                                                                      */
/*  FDNY Firefighter's version of the engine has these in its headers. The exported     */
/*  functions are still there, for the game.                                            */
/*                                                                                      */
/****************************************************************************************/
#ifndef GE_XFORM3DINLINE_H
#define GE_XFORM3DINLINE_H

#include <math.h>
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif

__inline void geXForm3d_SetIdentityInline(geXForm3d *M)
{
	memset(M, 0, sizeof(*M));
	M->AX = M->BY = M->CZ = 1.0f;
}

__inline void geXForm3d_SetTranslationInline(geXForm3d *M, geFloat x, geFloat y, geFloat z)
{
	M->Translation.X = x;
	M->Translation.Y = y;
	M->Translation.Z = z;

	M->AX = M->BY = M->CZ = 1.0f;
	M->AY = M->AZ = 0.0f;
	M->BX = M->BZ = 0.0f;
	M->CX = M->CY = 0.0f;
}

__inline void geXForm3d_CopyInline(const geXForm3d *Src, geXForm3d *Dst)
{
	*Dst = *Src;
}

__inline void geXForm3d_TransformInline(const geXForm3d *M, const geVec3d *V, geVec3d *Result)
{
	geVec3d VL;

	VL = *V;

	Result->X = GE_SUM3((VL.X * M->AX), (VL.Y * M->AY), (VL.Z * M->AZ)) + M->Translation.X;
	Result->Y = GE_SUM3((VL.X * M->BX), (VL.Y * M->BY), (VL.Z * M->BZ)) + M->Translation.Y;
	Result->Z = GE_SUM3((VL.X * M->CX), (VL.Y * M->CY), (VL.Z * M->CZ)) + M->Translation.Z;
}

__inline void geXForm3d_RotateInline(const geXForm3d *M, const geVec3d *V, geVec3d *Result)
{
	geVec3d VL;

	VL = *V;

	Result->X = GE_SUM3((VL.X * M->AX), (VL.Y * M->AY), (VL.Z * M->AZ));
	Result->Y = GE_SUM3((VL.X * M->BX), (VL.Y * M->BY), (VL.Z * M->BZ));
	Result->Z = GE_SUM3((VL.X * M->CX), (VL.Y * M->CY), (VL.Z * M->CZ));
}

__inline void geXForm3d_GetLeftInline(const geXForm3d *M, geVec3d *Left)
{
	Left->X = -M->AX;
	Left->Y = -M->BX;
	Left->Z = -M->CX;
}

__inline void geXForm3d_GetUpInline(const geXForm3d *M, geVec3d *Up)
{
	Up->X = M->AY;
	Up->Y = M->BY;
	Up->Z = M->CY;
}

__inline void geXForm3d_GetInInline(const geXForm3d *M, geVec3d *In)
{
	In->X = -M->AZ;
	In->Y = -M->BZ;
	In->Z = -M->CZ;
}

#pragma float_control(precise, on, push) // rounds every step, as the original did
__inline void geXForm3d_TransposeTransformInline(const geXForm3d *M, const geVec3d *V, geVec3d *Result)
{
#if defined(GENESIS_FDNY_BEHAVIOR) && defined(TAS_MATCHING)
	struct {double X, Y, Z;} V1;		// The original did not round these
	V1.X = (double)V->X - M->Translation.X;
	V1.Y = (double)V->Y - M->Translation.Y;
	V1.Z = (double)V->Z - M->Translation.Z;
#else
	geVec3d V1;

	V1.X = V->X - M->Translation.X;
	V1.Y = V->Y - M->Translation.Y;
	V1.Z = V->Z - M->Translation.Z;
#endif

	Result->X = GE_SUM3((V1.X * M->AX), (V1.Y * M->BX), (V1.Z * M->CX));
	Result->Y = GE_SUM3((V1.X * M->AY), (V1.Y * M->BY), (V1.Z * M->CY));
	Result->Z = GE_SUM3((V1.X * M->AZ), (V1.Y * M->BZ), (V1.Z * M->CZ));
}
#pragma float_control(pop)

__inline void geXForm3d_OrthonormalizeInline(geXForm3d *M)
{
	geVec3d Col1, Col2, Col3;

	Col1.X = M->AX;
	Col1.Y = M->BX;
	Col1.Z = M->CX;
	geVec3d_Normalize(&Col1);
	M->AX = Col1.X;
	M->BX = Col1.Y;
	M->CX = Col1.Z;

	Col2.X = M->AY;
	Col2.Y = M->BY;
	Col2.Z = M->CY;
	geVec3d_Normalize(&Col2);
	M->AY = Col2.X;
	M->BY = Col2.Y;
	M->CY = Col2.Z;

	geVec3d_CrossProduct(&Col1, &Col2, &Col3);
	M->AZ = Col3.X;
	M->BZ = Col3.Y;
	M->CZ = Col3.Z;
}

#ifdef __cplusplus
}
#endif

#define geXForm3d_SetIdentity(M)	geXForm3d_SetIdentityInline(M)
#define geXForm3d_SetTranslation(M, x, y, z)	geXForm3d_SetTranslationInline(M, x, y, z)
#define geXForm3d_Copy(Src, Dst)	geXForm3d_CopyInline(Src, Dst)
#define geXForm3d_Transform(M, V, Result)	geXForm3d_TransformInline(M, V, Result)
#define geXForm3d_Rotate(M, V, Result)	geXForm3d_RotateInline(M, V, Result)
#define geXForm3d_GetLeft(M, Left)	geXForm3d_GetLeftInline(M, Left)
#define geXForm3d_GetUp(M, Up)	geXForm3d_GetUpInline(M, Up)
#define geXForm3d_GetIn(M, In)	geXForm3d_GetInInline(M, In)

#define geXForm3d_TransposeTransform(M, V, Result)	geXForm3d_TransposeTransformInline(M, V, Result)
#define geXForm3d_Orthonormalize(M)	geXForm3d_OrthonormalizeInline(M)

#endif
