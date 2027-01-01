// The part of the query and reporting SDK of GameSpy (qr2.h and qr2regkeys.h) that the game calls. Third-party code: the names are those of
// the public SDK, and what the functions do proves which is which.
#ifndef GAMESPY_QR2_H
#define GAMESPY_QR2_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
	HOSTNAME_KEY = 1,
	NUMPLAYERS_KEY = 8,
	MAXPLAYERS_KEY = 10,
	GAMEMODE_KEY = 11,
	PLAYER__KEY = 21,
	PING__KEY = 24,
	NUM_RESERVED_KEYS = 50                               // the ones of the game follow
};

typedef enum { key_server, key_player, key_team } qr2_key_type;

typedef struct qr2_buffer_s *qr2_buffer_t;
typedef struct qr2_keybuffer_s *qr2_keybuffer_t;

void qr2_keybuffer_add(qr2_keybuffer_t keybuffer, int keyid);	// 0x00555E10
void qr2_buffer_add(qr2_buffer_t outbuf, const char *value);	// 0x00555E40
void qr2_buffer_add_int(qr2_buffer_t outbuf, int value);	// 0x00556E50
void qr2_register_key(int keyid, const char *key);       // 0x005571A0

extern const char *qr2_registered_key_list[];            // 0x006739B8

#ifdef __cplusplus
}
#endif

#endif
