# The network protocol

What the retail program sends and expects, read from `src/age/net` and `src/mcgame` (`manager.cpp`, `netmanager.c`, `netpacket.h`). Nothing here has
been compared with recorded packets of retail yet. "Unknown" members keep the names they have in the headers.

## Transport

- UDP, one socket for everything, port 9741 (`-netport`); the next ones if it is taken. Hosts are searched with a broadcast to 255.255.255.255 on that port.
- At most 512 bytes in a packet. Numbers are little endian and the structs lie in the packet as in memory, with their padding; only IP addresses and ports
  are in network order. Names are 32 UTF-16 characters.
- Up to eight peers. The host is peer 0. Everybody sends the state of the own car to everybody; all events go to the host, who sends them on.
- More than 256 kbit/s are not sent: what is above is dropped without a message.

Every packet starts with 28 bytes (`netPacket`):

| Offset | Size | |
|---|---|---|
| 0x00 | 1 | 0 plain, 0x80 encrypted |
| 0x01 | 1 | kind |
| 0x02 | 2 | size of the whole packet before the encryption |
| 0x04 | 4 | the next reliable packet that the sender expects |
| 0x08 | 4 | number of this packet, bit 31 set for a reliable one |
| 0x0C | 16 | MD5 of the packet with these 16 bytes as 0 |

**Encryption:** kinds 2 to 6 are plain, everything else is encrypted with DES-CBC from byte 1 on (start value 1 to 8, length rounded up to 8). The key of each pair of
peers comes from a Diffie-Hellman exchange: base 5, modulus 0x00C8D81E3654C8DF, the public halves in the packets of the join. 56 bits and a random number seeded
with the clock: it keeps out accidents, not an attacker.

**Reliable packets** are numbered for each peer, accepted only in order, and sent again every 1000 ms until the other side confirms them, in the header of any packet or
with an ACK of its own. 32 may wait for a peer; if there are more, the host throws that peer out, or a client leaves.

**Unreliable packets** have numbers of their own. Older ones and repeated ones are accepted; one that is more than 10 ahead of the expected number is refused.

## Join

1. QUERY_HOSTS as a broadcast. A host that is not closed answers with HOST_INFO, which has the version: 0x2160117.
2. REQUEST_JOIN to the host: version, password, name, addresses, public key, car and paint. The host refuses if
   the game is closed, full or changes its phase, or if the password is wrong: a QUIT with a reason. It does not look at the version; clients only ask hosts with their own.
   Otherwise it sends NEW_JOIN about the new one to the others and about the others to the new one, and WELCOME with its index. A NEW_JOIN that comes before the WELCOME is
   not confirmed, so it comes again after a second.
3. The host sends RACE_CONFIG; the lobby is the phase STAGING.

Over the internet the host lets each pair of clients find a way through their routers (NAT_START, NAT_STOP, NAT_RESULT and the server of GameSpy, which is gone). Not
used in a LAN.

## Phases

The host moves all to the next phase: PHASE_STARTING to all, each answers PHASE_READY when it is there, then PHASE_GO, and each confirms with PHASE_GO_ACK. Who does not answer
in time is thrown out (QUIT_NOT_RESPONDING). For a race:

1. The lobby: START_COUNTDOWN, then the host closes the game, sends CUSTOM_RACE for a race of the editor, RACE_CONFIG, and starts LOADING_GAME (5 s for each of the two steps).
2. All load. `mcGameState::EnterGameState` waits for LOADING_GAME and then for READY: the host gives 35 s, a client leaves after 25 s without the host (10 s more with
   the animated loading screen; 200 s with `-slowload`).
3. In the race the host sends RACE_STATE for the countdown, the start and the end.

## Packets

"Reliable, host" goes to the host, who acts on it and sends it to all others. Sizes in bytes, with the header.

| Kind | Name | Size | Sent | |
|---|---|---|---|---|
| 1 | ACK | 28 | unreliable | |
| 2 | QUERY_HOSTS | 28 | broadcast | |
| 3 | HOST_INFO | 32 | answer | version |
| 4 | REQUEST_JOIN | 160 | to the host | |
| 5 | NEW_JOIN | 120 | reliable, from the host | index, address, name, key of a peer |
| 6 | WELCOME | 184 | reliable, from the host | index, names, key |
| 7 | QUIT | 32 | reliable, and plain as a refusal | index, reason |
| 15–18 | PHASE_STARTING, READY, GO, GO_ACK | 32 | reliable | phase |
| 32 | INPUT | 40 | nobody sends it | |
| 33 | PLAYER | 72 | nobody sends it | |
| 34 | PLAYER_AND_INPUT | 84 | unreliable, to all | controls (10), position, rotation, speed and contacts of the own car (44) |
| 35 | RACE_CONFIG | 128 | reliable, from the host | the race, cars, paints and teams of all |
| 36, 37 | PAUSE, RESUME_SIMULATION | 32 | reliable, host | |
| 38, 39 | LOAD_RACE, RESET | | nobody sends them | |
| 40 | COMPLAINT | 40 | reliable, to the host | a peer that does not answer; two complaints throw it out |
| 41, 42 | GAME_STATE, RACE_STATE | 32 | reliable, host | |
| 43 | PLAYER_CONFIG | 32 | reliable, to the host | car and paint; the host answers with RACE_CONFIG to the others |
| 44 | CHECKPOINT | 40 | reliable, host | |
| 45–49 | RESET, PICKUP, RETURN, DROP, SWAP_FLAG | 40, 40, 44, 52, 44 | reliable, host | flag and bomb |
| 50 | SHOOT_PLAYER | 40 | reliable, host | |
| 51 | SWAP_AND_TRIGGER | 40 | reliable, host | |
| 52 | AMBIENTS | 32 + 20 for each event | reliable, from the host | traffic: up to 24 cars that appear, move, change lanes or vanish |
| 53 | HEARTBEAT | 40 | unreliable | clock, and its echo for the ping |
| 54 | PLAYER_DAMAGE | 60 | reliable to the host, who sends it back reliably and to the others unreliably, except for the one with the bomb in Detonate | |
| 55 | PICKUP | 36 | reliable, host | |
| 56 | CHAT | 72 | reliable, host | |
| 57 | CUSTOM_RACE | 252 | reliable, from the host | a race of the editor |
| 58, 59 | START, STOP_COUNTDOWN | 28 | reliable, from the host | of the lobby |
| 60–62 | NAT_START, STOP, RESULT | 56, 32, 48 | reliable, host and the two | |
| 63 | CONNECTION_STATUS | | nobody sends it | |
| 64 | TEAM_REQUEST | 36 | reliable, to the host | the answer is the team; the others get RACE_CONFIG |

**Times:** the own car every 33 ms with up to three players, 66 with four or five, 99 with more, 133 in a ranked game. A heartbeat goes out every 400 ms once nothing has answered for 7 s; after 13 s
the host throws the peer out, a client leaves, or a client complains about another one.

## What breaks it

Read in the code, in `docs/BUGS.md` where it is a bug of retail:

- The size of a packet is not compared with that of its struct, and indices of players in a packet are used as they are.
- The answer of SWAP_AND_TRIGGER goes out as player -1, which the sending function refuses.
- A chat message is copied by the length in the packet, up to 256 bytes into 41.
- A break of more than ten unreliable packets in a row (0.4 s with two players) makes all later ones of that peer be refused.

For 64 bit and Linux: names are `wchar_t`, which has four bytes there; the state of DES uses `unsigned long`.
