#ifndef VECTOR_VEC_H
#define VECTOR_VEC_H

// Four floats each. The tokenizer calls both of them "Vec"; Vec3 and Vec4 are our names. Vec3 is read as three floats and gets w = 1.
class Vec3 {
public:
	float x, y, z, w;
};

class Vec4 {
public:
	float x, y, z, w;
};

#endif
