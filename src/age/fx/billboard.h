// Quads that face the camera, for particles. The file is not known; all names are ours.
#ifndef FX_BILLBOARD_H
#define FX_BILLBOARD_H

void fxBeginBillboards(int count);
void fxEndBillboards();
int fxRoundToShort(float value);
// One quad. tile: which part of the texture. angle: around the line from the camera.
void fxDrawBillboard(int tile, float angle, float x, float y, float z, float width, float height, unsigned int color);
void fxSetBillboardColumns(int columns);                          // how many tiles the texture has in a row, 1 to 8

// Gets the axes of the camera, before a view is drawn.
void fxUpdateBillboardAxes();

#endif
