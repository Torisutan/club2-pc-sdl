// The programs of the graphics card, in the place of the fixed function and the shaders of Direct3D 9, and what they read.
#ifndef GFX_PROGRAMS_H
#define GFX_PROGRAMS_H

#include "vector/matrix44.h"

enum gfxVertexProgram {
	gfxVertexModel,                                      // what has no program of its own, lit or not
	gfxVertexScreen,                                     // is on the screen already. Used for vertices that say so, in place of gfxVertexModel
	gfxVertexSkinned,                                    // one bone
	gfxVertexSkinned3,                                   // three
	gfxVertexFresnel,                                    // reflects more where it is seen from the side
	gfxVertexFresnelHeadlights,                          // the same in the light of the headlights
	gfxVertexProgramCount
};

enum gfxPixelProgram {
	gfxPixelTexture,                                     // the color, times the textures of the first two stages if they are on
	gfxPixelBright,                                      // texture * color * 2, with the alpha of the color
	gfxPixelMasked,                                      // texture * color, with the alpha of the second texture
	gfxPixelStealth,                                     // only the second texture, darkened, with the alpha of texture * color
	gfxPixelFresnel,                                     // texture * color + the reflection
	gfxPixelHeadlights,                                  // texture * color, lit by the third and fourth texture
	gfxPixelHeadlightsWindows,                           // the same with the second texture where the first is transparent
	gfxPixelHeadlightsCar,                               // the same with the reflection
	gfxPixelHeadlightsDetail,                            // the same, times the second texture
	gfxPixelProgramCount
};

// What the texture coordinates of a stage are made from: those of the vertex, or its normal or position in the space of the camera.
enum gfxTexSource { gfxTexCoord0, gfxTexCoord1, gfxTexEyeNormal, gfxTexEyePosition };

enum { gfxStageCount = 4, gfxMaxLights = 4, gfxMaxBones = 80 };

// The uniform block "State" of the programs, in the layout std140.
struct gfxProgramState {
	enum { NotLit, Lit, LitWithColors };

	Matrix44 Composite;                                  // from the model to the clip space
	Matrix44 Modelview;
	Matrix44 View;
	Matrix44 NormalMatrix;                               // the normals from the model to the world
	Matrix44 TexMatrix[gfxStageCount];
	int TexMatrixSize[gfxStageCount];                    // how many coordinates it makes, 0 if it is not used
	int TexSource[gfxStageCount];                        // gfxTexSource
	int TexProjected[gfxStageCount];
	int TexEnabled[gfxStageCount];
	Vector4 MaterialDiffuse;
	Vector4 MaterialAmbient;
	Vector4 MaterialEmissive;
	Vector4 Ambient;
	Vector4 LightColor[gfxMaxLights];
	Vector4 LightDirection[gfxMaxLights];                // to the light, and in w what makes its length 1
	int LightEnabled[gfxMaxLights];
	Vector4 FogColor;
	Vector4 ConstantColor;
	float Window[4];                                     // x, y, width and height
	float DepthRange[2];
	float FogScale[2];                                   // the fog is x - y * depth, 1 for none
	float Fresnel[4];
	int UseConstant[2];                                  // in place of the color and of the alpha of the vertices
	int Lighting;
	int Fog;
	int AlphaTest;                                       // what passes: 1 less than AlphaRef, 2 equal, 4 greater
	int AlphaRef;
	int Unused[2];
};

bool gfxCreatePrograms();                                // false if one does not work, with an error
void gfxReleasePrograms();
void gfxUseProgram(gfxVertexProgram vertex, gfxPixelProgram pixel);
void gfxUploadState(const gfxProgramState &state);
// Three rows for each bone.
void gfxUploadBones(const Vector4 *rows, int count);

#endif
