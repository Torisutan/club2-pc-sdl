// The file name and the function names are ours, see pack.cpp.
#ifndef VECTOR_PACK_H
#define VECTOR_PACK_H

class Vector3;

unsigned short PackFraction16(float value);                // from -1..1
int PackAngles(const Vector3 &angles);                 // 11 bits for x and y, 10 for z

#endif
