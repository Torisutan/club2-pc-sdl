// MD5 and DES are the code of RSAREF; the declarations follow its des.h and md5.h. They are in desc.c and md5c.c.
// PowerModulo (modulo.c) and the md5 class have our names.
#ifndef NET_CRYPT_H
#define NET_CRYPT_H

typedef struct {
	unsigned long subkeys[32];
	unsigned long iv[2];
	unsigned long originalIV[2];
	int encrypt;
} DES_CBC_CTX;

void DES_CBCInit(DES_CBC_CTX *context, unsigned char *key, unsigned char *iv, int encrypt);
int DES_CBCUpdate(DES_CBC_CTX *context, unsigned char *output, unsigned char *input, unsigned int length);
void DES_CBCRestart(DES_CBC_CTX *context);

class netMD5 {
public:
	void Init();
	void Update(const unsigned char *input, unsigned int inputLen);
	void Final(unsigned char digest[16]);

private:
	static void Transform(unsigned int state[4], const unsigned char block[64]);
	static void Encode(unsigned char *output, const unsigned int *input, unsigned int len);
	static void Decode(unsigned int *output, const unsigned char *input, unsigned int len);

	unsigned int state[4];               // +0x00
	unsigned int count[2];               // +0x10, bits so far, the low half first
	unsigned char buffer[64];            // +0x18
};

// base to the power of exponent, modulo modulus
unsigned long long PowerModulo(unsigned long long base, unsigned long long exponent, unsigned long long modulus);

const unsigned long long KeyBase = 5;
const unsigned long long KeyModulus = 0x00C8D81E3654C8DF;

#endif
