/****************************************************************************************/
/*  GL33DrvGame.h                                                                           */
/*                                                                                      */
/*  Description: What the game tells the driver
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

#ifdef __cplusplus
extern "C" {
#endif

// The size of the picture, and of the one the 3d view is drawn in before it goes there. Call it between frames
void GL33Drv_SetSize(int Width, int Height, int ViewWidth, int ViewHeight);
// Where 2d pictures go, as they still are on a screen of 1024 by 768. Sharpness is how much larger the pixels of a picture are
// than the original showed them: their edges get no wider than they were
void GL33Drv_SetPicturePlace(float Scale, float Left, float Top, float Sharpness);

// The original shows the color of the last fog around a menu
void GL33Drv_SetBlackBackground(int IsBlack);

// Called with each finished picture. It isn't shown if that gives 0
void GL33Drv_SetPresentHook(int (*Hook)(void));
// Called when it is in the window, to draw something over it there
void GL33Drv_SetOverlayHook(void (*Hook)(void));
// Shows the last picture again
void GL33Drv_Present(void);

#ifdef __cplusplus
}
#endif
