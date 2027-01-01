// DESC.C - Data Encryption Standard routines for RSAREF
//
// Copyright (C) RSA Laboratories, a division of RSA Data Security, Inc., created 1994. All rights reserved.
//
// The code and its names are those of RSAREF 2.0; there it says that it is based on the implementation of Karn, Hoey and
// Outerbridge. The tables are the published ones: with them the standard test vector comes out right.
#include "net/crypt.h"


enum { RE_LEN = 0x0406 };

typedef unsigned long UINT4;
typedef unsigned short UINT2;

static UINT2 BYTE_BIT[8] = {
	0200, 0100, 040, 020, 010, 04, 02, 01,
};

static UINT4 BIG_BYTE[24] = {
	0x800000, 0x400000, 0x200000, 0x100000, 0x080000, 0x040000,
	0x020000, 0x010000, 0x008000, 0x004000, 0x002000, 0x001000,
	0x000800, 0x000400, 0x000200, 0x000100, 0x000080, 0x000040,
	0x000020, 0x000010, 0x000008, 0x000004, 0x000002, 0x000001,
};

static unsigned char PC1[56] = {
	56, 48, 40, 32, 24, 16,  8,  0, 57, 49, 41, 33, 25, 17,
	 9,  1, 58, 50, 42, 34, 26, 18, 10,  2, 59, 51, 43, 35,
	62, 54, 46, 38, 30, 22, 14,  6, 61, 53, 45, 37, 29, 21,
	13,  5, 60, 52, 44, 36, 28, 20, 12,  4, 27, 19, 11,  3,
};

static unsigned char TOTAL_ROTATIONS[16] = {
	1, 2, 4, 6, 8, 10, 12, 14, 15, 17, 19, 21, 23, 25, 27, 28,
};

static unsigned char PC2[48] = {
	13, 16, 10, 23,  0,  4,  2, 27, 14,  5, 20,  9,
	22, 18, 11,  3, 25,  7, 15,  6, 26, 19, 12,  1,
	40, 51, 30, 36, 46, 54, 29, 39, 50, 44, 32, 47,
	43, 48, 38, 55, 33, 52, 45, 41, 49, 35, 28, 31,
};

static UINT4 SP1[64] = {
	0x01010400, 0x00000000, 0x00010000, 0x01010404, 0x01010004, 0x00010404, 0x00000004, 0x00010000,
	0x00000400, 0x01010400, 0x01010404, 0x00000400, 0x01000404, 0x01010004, 0x01000000, 0x00000004,
	0x00000404, 0x01000400, 0x01000400, 0x00010400, 0x00010400, 0x01010000, 0x01010000, 0x01000404,
	0x00010004, 0x01000004, 0x01000004, 0x00010004, 0x00000000, 0x00000404, 0x00010404, 0x01000000,
	0x00010000, 0x01010404, 0x00000004, 0x01010000, 0x01010400, 0x01000000, 0x01000000, 0x00000400,
	0x01010004, 0x00010000, 0x00010400, 0x01000004, 0x00000400, 0x00000004, 0x01000404, 0x00010404,
	0x01010404, 0x00010004, 0x01010000, 0x01000404, 0x01000004, 0x00000404, 0x00010404, 0x01010400,
	0x00000404, 0x01000400, 0x01000400, 0x00000000, 0x00010004, 0x00010400, 0x00000000, 0x01010004,
};

static UINT4 SP2[64] = {
	0x80108020, 0x80008000, 0x00008000, 0x00108020, 0x00100000, 0x00000020, 0x80100020, 0x80008020,
	0x80000020, 0x80108020, 0x80108000, 0x80000000, 0x80008000, 0x00100000, 0x00000020, 0x80100020,
	0x00108000, 0x00100020, 0x80008020, 0x00000000, 0x80000000, 0x00008000, 0x00108020, 0x80100000,
	0x00100020, 0x80000020, 0x00000000, 0x00108000, 0x00008020, 0x80108000, 0x80100000, 0x00008020,
	0x00000000, 0x00108020, 0x80100020, 0x00100000, 0x80008020, 0x80100000, 0x80108000, 0x00008000,
	0x80100000, 0x80008000, 0x00000020, 0x80108020, 0x00108020, 0x00000020, 0x00008000, 0x80000000,
	0x00008020, 0x80108000, 0x00100000, 0x80000020, 0x00100020, 0x80008020, 0x80000020, 0x00100020,
	0x00108000, 0x00000000, 0x80008000, 0x00008020, 0x80000000, 0x80100020, 0x80108020, 0x00108000,
};

static UINT4 SP3[64] = {
	0x00000208, 0x08020200, 0x00000000, 0x08020008, 0x08000200, 0x00000000, 0x00020208, 0x08000200,
	0x00020008, 0x08000008, 0x08000008, 0x00020000, 0x08020208, 0x00020008, 0x08020000, 0x00000208,
	0x08000000, 0x00000008, 0x08020200, 0x00000200, 0x00020200, 0x08020000, 0x08020008, 0x00020208,
	0x08000208, 0x00020200, 0x00020000, 0x08000208, 0x00000008, 0x08020208, 0x00000200, 0x08000000,
	0x08020200, 0x08000000, 0x00020008, 0x00000208, 0x00020000, 0x08020200, 0x08000200, 0x00000000,
	0x00000200, 0x00020008, 0x08020208, 0x08000200, 0x08000008, 0x00000200, 0x00000000, 0x08020008,
	0x08000208, 0x00020000, 0x08000000, 0x08020208, 0x00000008, 0x00020208, 0x00020200, 0x08000008,
	0x08020000, 0x08000208, 0x00000208, 0x08020000, 0x00020208, 0x00000008, 0x08020008, 0x00020200,
};

static UINT4 SP4[64] = {
	0x00802001, 0x00002081, 0x00002081, 0x00000080, 0x00802080, 0x00800081, 0x00800001, 0x00002001,
	0x00000000, 0x00802000, 0x00802000, 0x00802081, 0x00000081, 0x00000000, 0x00800080, 0x00800001,
	0x00000001, 0x00002000, 0x00800000, 0x00802001, 0x00000080, 0x00800000, 0x00002001, 0x00002080,
	0x00800081, 0x00000001, 0x00002080, 0x00800080, 0x00002000, 0x00802080, 0x00802081, 0x00000081,
	0x00800080, 0x00800001, 0x00802000, 0x00802081, 0x00000081, 0x00000000, 0x00000000, 0x00802000,
	0x00002080, 0x00800080, 0x00800081, 0x00000001, 0x00802001, 0x00002081, 0x00002081, 0x00000080,
	0x00802081, 0x00000081, 0x00000001, 0x00002000, 0x00800001, 0x00002001, 0x00802080, 0x00800081,
	0x00002001, 0x00002080, 0x00800000, 0x00802001, 0x00000080, 0x00800000, 0x00002000, 0x00802080,
};

static UINT4 SP5[64] = {
	0x00000100, 0x02080100, 0x02080000, 0x42000100, 0x00080000, 0x00000100, 0x40000000, 0x02080000,
	0x40080100, 0x00080000, 0x02000100, 0x40080100, 0x42000100, 0x42080000, 0x00080100, 0x40000000,
	0x02000000, 0x40080000, 0x40080000, 0x00000000, 0x40000100, 0x42080100, 0x42080100, 0x02000100,
	0x42080000, 0x40000100, 0x00000000, 0x42000000, 0x02080100, 0x02000000, 0x42000000, 0x00080100,
	0x00080000, 0x42000100, 0x00000100, 0x02000000, 0x40000000, 0x02080000, 0x42000100, 0x40080100,
	0x02000100, 0x40000000, 0x42080000, 0x02080100, 0x40080100, 0x00000100, 0x02000000, 0x42080000,
	0x42080100, 0x00080100, 0x42000000, 0x42080100, 0x02080000, 0x00000000, 0x40080000, 0x42000000,
	0x00080100, 0x02000100, 0x40000100, 0x00080000, 0x00000000, 0x40080000, 0x02080100, 0x40000100,
};

static UINT4 SP6[64] = {
	0x20000010, 0x20400000, 0x00004000, 0x20404010, 0x20400000, 0x00000010, 0x20404010, 0x00400000,
	0x20004000, 0x00404010, 0x00400000, 0x20000010, 0x00400010, 0x20004000, 0x20000000, 0x00004010,
	0x00000000, 0x00400010, 0x20004010, 0x00004000, 0x00404000, 0x20004010, 0x00000010, 0x20400010,
	0x20400010, 0x00000000, 0x00404010, 0x20404000, 0x00004010, 0x00404000, 0x20404000, 0x20000000,
	0x20004000, 0x00000010, 0x20400010, 0x00404000, 0x20404010, 0x00400000, 0x00004010, 0x20000010,
	0x00400000, 0x20004000, 0x20000000, 0x00004010, 0x20000010, 0x20404010, 0x00404000, 0x20400000,
	0x00404010, 0x20404000, 0x00000000, 0x20400010, 0x00000010, 0x00004000, 0x20400000, 0x00404010,
	0x00004000, 0x00400010, 0x20004010, 0x00000000, 0x20404000, 0x20000000, 0x00400010, 0x20004010,
};

static UINT4 SP7[64] = {
	0x00200000, 0x04200002, 0x04000802, 0x00000000, 0x00000800, 0x04000802, 0x00200802, 0x04200800,
	0x04200802, 0x00200000, 0x00000000, 0x04000002, 0x00000002, 0x04000000, 0x04200002, 0x00000802,
	0x04000800, 0x00200802, 0x00200002, 0x04000800, 0x04000002, 0x04200000, 0x04200800, 0x00200002,
	0x04200000, 0x00000800, 0x00000802, 0x04200802, 0x00200800, 0x00000002, 0x04000000, 0x00200800,
	0x04000000, 0x00200800, 0x00200000, 0x04000802, 0x04000802, 0x04200002, 0x04200002, 0x00000002,
	0x00200002, 0x04000000, 0x04000800, 0x00200000, 0x04200800, 0x00000802, 0x00200802, 0x04200800,
	0x00000802, 0x04000002, 0x04200802, 0x04200000, 0x00200800, 0x00000000, 0x00000002, 0x04200802,
	0x00000000, 0x00200802, 0x04200000, 0x00000800, 0x04000002, 0x04000800, 0x00000800, 0x00200002,
};

static UINT4 SP8[64] = {
	0x10001040, 0x00001000, 0x00040000, 0x10041040, 0x10000000, 0x10001040, 0x00000040, 0x10000000,
	0x00040040, 0x10040000, 0x10041040, 0x00041000, 0x10041000, 0x00041040, 0x00001000, 0x00000040,
	0x10040000, 0x10000040, 0x10001000, 0x00001040, 0x00041000, 0x00040040, 0x10040040, 0x10041000,
	0x00001040, 0x00000000, 0x00000000, 0x10040040, 0x10000040, 0x10001000, 0x00041040, 0x00040000,
	0x00041040, 0x00040000, 0x10041000, 0x00001000, 0x00000040, 0x10040040, 0x00001000, 0x00041040,
	0x10001000, 0x00000040, 0x10000040, 0x10040000, 0x10040040, 0x10000000, 0x00040000, 0x10001040,
	0x00000000, 0x10041040, 0x00040040, 0x10000040, 0x10040000, 0x10001000, 0x10001040, 0x00000000,
	0x10041040, 0x00041000, 0x00041000, 0x00001040, 0x00001040, 0x00040040, 0x10000000, 0x10041000,
};

static void Pack(UINT4 *into, unsigned char *outof);
static void Unpack(unsigned char *into, UINT4 *outof);
static void CookKey(UINT4 *subkeys, UINT4 *kn, int encrypt);
static void DESKey(UINT4 *subkeys, unsigned char *key, int encrypt);
static void DESFunction(UINT4 *block, UINT4 *subkeys);

// 0x005E8AC0
void DES_CBCInit(DES_CBC_CTX *context, unsigned char *key, unsigned char *iv, int encrypt)
{
	context->encrypt = encrypt;
	Pack(context->iv, iv);
	context->originalIV[0] = context->iv[0];
	context->originalIV[1] = context->iv[1];
	DESKey(context->subkeys, key, encrypt);
}

// 0x005E84D0
int DES_CBCUpdate(DES_CBC_CTX *context, unsigned char *output, unsigned char *input, unsigned int length)
{
	UINT4 inputBlock[2], work[2];
	unsigned int i;

	if (length % 8)
		return RE_LEN;

	for (i = 0; i < length / 8; i++) {
		Pack(inputBlock, &input[8 * i]);

		// Chain if encrypting.
		if (context->encrypt) {
			work[0] = inputBlock[0] ^ context->iv[0];
			work[1] = inputBlock[1] ^ context->iv[1];
		} else {
			work[0] = inputBlock[0];
			work[1] = inputBlock[1];
		}

		DESFunction(work, context->subkeys);

		// Chain if decrypting, then update the initialisation vector.
		if (context->encrypt) {
			context->iv[0] = work[0];
			context->iv[1] = work[1];
		} else {
			work[0] ^= context->iv[0];
			work[1] ^= context->iv[1];
			context->iv[0] = inputBlock[0];
			context->iv[1] = inputBlock[1];
		}
		Unpack(&output[8 * i], work);
	}
	return 0;
}

// 0x005E7C40
void DES_CBCRestart(DES_CBC_CTX *context)
{
	context->iv[0] = context->originalIV[0];
	context->iv[1] = context->originalIV[1];
}

// 0x005E7C60
static void Pack(UINT4 *into, unsigned char *outof)
{
	*into = (*outof++ & 0xFFUL) << 24;
	*into |= (*outof++ & 0xFFUL) << 16;
	*into |= (*outof++ & 0xFFUL) << 8;
	*into++ |= *outof++ & 0xFFUL;
	*into = (*outof++ & 0xFFUL) << 24;
	*into |= (*outof++ & 0xFFUL) << 16;
	*into |= (*outof++ & 0xFFUL) << 8;
	*into |= *outof & 0xFFUL;
}

// 0x005E7CC0
static void Unpack(unsigned char *into, UINT4 *outof)
{
	*into++ = (unsigned char)((*outof >> 24) & 0xFFUL);
	*into++ = (unsigned char)((*outof >> 16) & 0xFFUL);
	*into++ = (unsigned char)((*outof >> 8) & 0xFFUL);
	*into++ = (unsigned char)(*outof++ & 0xFFUL);
	*into++ = (unsigned char)((*outof >> 24) & 0xFFUL);
	*into++ = (unsigned char)((*outof >> 16) & 0xFFUL);
	*into++ = (unsigned char)((*outof >> 8) & 0xFFUL);
	*into = (unsigned char)(*outof & 0xFFUL);
}

// 0x005E85F0
static void DESKey(UINT4 *subkeys, unsigned char *key, int encrypt)
{
	UINT4 kn[32];
	int i, j, l, m, n;
	unsigned char pc1m[56], pcr[56];

	for (j = 0; j < 56; j++) {
		l = PC1[j];
		m = l & 07;
		pc1m[j] = (unsigned char)((key[l >> 3] & BYTE_BIT[m]) ? 1 : 0);
	}
	for (i = 0; i < 16; i++) {
		m = i << 1;
		n = m + 1;
		kn[m] = kn[n] = 0UL;
		for (j = 0; j < 28; j++) {
			l = j + TOTAL_ROTATIONS[i];
			if (l < 28)
				pcr[j] = pc1m[l];
			else
				pcr[j] = pc1m[l - 28];
		}
		for (j = 28; j < 56; j++) {
			l = j + TOTAL_ROTATIONS[i];
			if (l < 56)
				pcr[j] = pc1m[l];
			else
				pcr[j] = pc1m[l - 28];
		}
		for (j = 0; j < 24; j++) {
			if (pcr[PC2[j]])
				kn[m] |= BIG_BYTE[j];
			if (pcr[PC2[j + 24]])
				kn[n] |= BIG_BYTE[j];
		}
	}
	CookKey(subkeys, kn, encrypt);
}

// 0x005E7D00
static void CookKey(UINT4 *subkeys, UINT4 *kn, int encrypt)
{
	UINT4 *cooked, *raw0, *raw1;
	int increment;
	unsigned int i;

	raw1 = kn;
	cooked = encrypt ? subkeys : &subkeys[30];
	increment = encrypt ? 1 : -3;

	for (i = 0; i < 16; i++, raw1++) {
		raw0 = raw1++;
		*cooked = (*raw0 & 0x00FC0000UL) << 6;
		*cooked |= (*raw0 & 0x00000FC0UL) << 10;
		*cooked |= (*raw1 & 0x00FC0000UL) >> 10;
		*cooked++ |= (*raw1 & 0x00000FC0UL) >> 6;
		*cooked = (*raw0 & 0x0003F000UL) << 12;
		*cooked |= (*raw0 & 0x0000003FUL) << 16;
		*cooked |= (*raw1 & 0x0003F000UL) >> 4;
		*cooked |= (*raw1 & 0x0000003FUL);
		cooked += increment;
	}
}

// 0x005E7F20
static void DESFunction(UINT4 *block, UINT4 *subkeys)
{
	UINT4 fval, work, right, left;
	int round;

	left = block[0];
	right = block[1];
	work = ((left >> 4) ^ right) & 0x0F0F0F0FUL;
	right ^= work;
	left ^= (work << 4);
	work = ((left >> 16) ^ right) & 0x0000FFFFUL;
	right ^= work;
	left ^= (work << 16);
	work = ((right >> 2) ^ left) & 0x33333333UL;
	left ^= work;
	right ^= (work << 2);
	work = ((right >> 8) ^ left) & 0x00FF00FFUL;
	left ^= work;
	right ^= (work << 8);
	right = ((right << 1) | ((right >> 31) & 1UL)) & 0xFFFFFFFFUL;
	work = (left ^ right) & 0xAAAAAAAAUL;
	left ^= work;
	right ^= work;
	left = ((left << 1) | ((left >> 31) & 1UL)) & 0xFFFFFFFFUL;

	for (round = 0; round < 8; round++) {
		work = (right << 28) | (right >> 4);
		work ^= *subkeys++;
		fval = SP7[work & 0x3FUL];
		fval |= SP5[(work >> 8) & 0x3FUL];
		fval |= SP3[(work >> 16) & 0x3FUL];
		fval |= SP1[(work >> 24) & 0x3FUL];
		work = right ^ *subkeys++;
		fval |= SP8[work & 0x3FUL];
		fval |= SP6[(work >> 8) & 0x3FUL];
		fval |= SP4[(work >> 16) & 0x3FUL];
		fval |= SP2[(work >> 24) & 0x3FUL];
		left ^= fval;
		work = (left << 28) | (left >> 4);
		work ^= *subkeys++;
		fval = SP7[work & 0x3FUL];
		fval |= SP5[(work >> 8) & 0x3FUL];
		fval |= SP3[(work >> 16) & 0x3FUL];
		fval |= SP1[(work >> 24) & 0x3FUL];
		work = left ^ *subkeys++;
		fval |= SP8[work & 0x3FUL];
		fval |= SP6[(work >> 8) & 0x3FUL];
		fval |= SP4[(work >> 16) & 0x3FUL];
		fval |= SP2[(work >> 24) & 0x3FUL];
		right ^= fval;
	}

	right = (right << 31) | (right >> 1);
	work = (left ^ right) & 0xAAAAAAAAUL;
	left ^= work;
	right ^= work;
	left = (left << 31) | (left >> 1);
	work = ((left >> 8) ^ right) & 0x00FF00FFUL;
	right ^= work;
	left ^= (work << 8);
	work = ((left >> 2) ^ right) & 0x33333333UL;
	right ^= work;
	left ^= (work << 2);
	work = ((right >> 16) ^ left) & 0x0000FFFFUL;
	left ^= work;
	right ^= (work << 16);
	work = ((right >> 4) ^ left) & 0x0F0F0F0FUL;
	left ^= work;
	right ^= (work << 4);
	*block++ = right;
	*block = left;
}
