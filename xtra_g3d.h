/****************************************************************************************/
/*  XTRA_G3D.H                                                                          */
/*                                                                                      */
/*  Description: Commands for the driver itself                                         */
/*                                                                                      */
/*  Genesis.h includes this file, but the published engine doesn't have it. This is     */
/*  what FDNY Firefighter's version of the engine does.                                 */
/*                                                                                      */
/****************************************************************************************/
#ifndef GE_XTRA_G3D_H
#define GE_XTRA_G3D_H

#ifdef __cplusplus
extern "C" {
#endif

struct IDirectDrawSurface4;

typedef enum
{
	GE_NATIVE_GET_FRONT_BUFFER = 1		// The surface on the screen. The caller releases it
} geNativeCommandType;

typedef struct
{
	int							Size;			// sizeof(geNativeCommand)
	int							Command;		// geNativeCommandType
	int							Known;			// Set by the driver: whether it knows the command
	struct IDirectDrawSurface4	*Surface;
} geNativeCommand;

#ifdef __cplusplus
}
#endif
#endif
