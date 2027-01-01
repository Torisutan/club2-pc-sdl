// RSA arithmetic on 64-bit numbers (0x005E78F0 to 0x005E7C3F). The names of the file and of the first function are ours.
#include "net/crypt.h"


// The product has 128 bits: it is built from the sums of 16-bit columns, and the remainder byte by byte from it.
// 0x005E78F0
static unsigned __int64 MultiplyModulo(unsigned __int64 a, unsigned __int64 b, unsigned __int64 modulus)
{
	unsigned int a0 = (unsigned int)(a & 0xFFFF);
	unsigned int a1 = (unsigned int)((a >> 16) & 0xFFFF);
	unsigned int a2 = (unsigned int)((a >> 32) & 0xFFFF);
	unsigned int a3 = (unsigned int)(a >> 48);
	unsigned int b0 = (unsigned int)(b & 0xFFFF);
	unsigned int b1 = (unsigned int)((b >> 16) & 0xFFFF);
	unsigned int b2 = (unsigned int)((b >> 32) & 0xFFFF);
	unsigned int b3 = (unsigned int)(b >> 48);

	unsigned __int64 sums[8];
	sums[0] = b0 * a0;
	sums[1] = (unsigned __int64)(b0 * a1) + b1 * a0;
	sums[2] = (unsigned __int64)(b0 * a2) + b1 * a1 + b2 * a0;
	sums[3] = (unsigned __int64)(b0 * a3) + b1 * a2 + b2 * a1 + b3 * a0;
	sums[4] = (unsigned __int64)(b1 * a3) + b2 * a2 + b3 * a1;
	sums[5] = (unsigned __int64)(b2 * a3) + b3 * a2;
	sums[6] = b3 * a3;
	sums[7] = 0;

	unsigned char product[16];
	unsigned __int64 carry = 0;
	for (int i = 0; i < 8; i++) {
		carry += sums[i];
		product[i * 2] = (unsigned char)carry;
		carry >>= 8;
		product[i * 2 + 1] = (unsigned char)carry;
		carry >>= 8;
	}

	unsigned __int64 result = 0;
	for (int j = 15; j >= 0; j--) {
		result = result * 256 + product[j];
		result -= result / modulus * modulus;
	}
	return result;
}

// 0x005E7BA0
unsigned __int64 PowerModulo(unsigned __int64 base, unsigned __int64 exponent, unsigned __int64 modulus)
{
	unsigned __int64 result = 1;
	while (exponent) {
		if (exponent & 1)
			result = MultiplyModulo(result, base, modulus);
		exponent >>= 1;
		base = MultiplyModulo(base, base, modulus);
	}
	return result;
}
