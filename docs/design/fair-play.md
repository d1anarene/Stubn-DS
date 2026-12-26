# Fair play: anti-cheat and ratings for multiplayer

Status: **Kortnen protocol v3 implemented** (sections 2–3:
commit–reveal seed, encrypted private hands, replay verification; identity
keys and signatures not yet). Ratings (section 5) and Raafn (section 4) are
still design. Covers Kortnen DS (Wattn) and Raafn DS. Single-player needs
none of this.

Protocol 3 adds the private card exchange. A guest submits the index
of a card in their own hand. The host resolves the index and keeps the
exact card out of the public announcement. The ninth byte of each private
block carries the other caller’s card after both calls, or 0xFF otherwise.
All consoles at the table must use the same protocol version.

## 1. The honest starting point

A homebrew ROM runs on flashcarts, SD cards and emulators. Every player owns
their console, their ROM file and their save files. **We cannot stop anyone
from running a modified build**, and any secret built into the ROM (a key, a
checksum, an "official build" flag) can be read out and copied. A "ROM hash
check" between consoles only catches accidents, because a modded build can
simply send the hash of the original.

So the design does not try to prove *which code* a console runs. It makes
every console **check what the others do**:

> A cheat may only ever fool the cheater's own console. Anything that would
> affect another player must be verified by that player's console, and a
> match that fails verification is not rated.

Three rules follow:

1. **Verify results, not builds.** Every console recomputes the match from
   the shared log with its own rules code and refuses to confirm a result it
   cannot reproduce.
2. **Need-to-know data.** A console only receives the secrets its player is
   allowed to know (relevant for cards; a fighting game has no hidden state).
3. **Ratings are computed, never trusted.** A rating is derived from match
   records that every participant signed. Nobody can send "my Elo is 2400".

## 2. Building blocks

| Block | What it is | Used for |
| --- | --- | --- |
| **Identity key** | EdDSA key pair created on first start, kept in `/data/stubn/identity.dat`. The public key is the player's ID; shown as a short fingerprint (e.g. 4 words) next to the firmware name. | signing results |
| **Session keys** | X25519 key exchange in the lobby between host and each guest; XChaCha20-Poly1305 for private messages. | private hand cards |
| **Commit–reveal** | Each console picks 32 random bytes, sends `hash(bytes)` first, reveals the bytes later. The shared seed is the hash of all revealed bytes. | fair shuffle, nobody picks the seed |
| **Transcript hash** | Running BLAKE2b hash over every action (and, in Raafn, every input frame). | what gets signed |
| **Match record** | `{game, rules, player keys, nonces, result, transcript hash, counter}` plus one signature per human player. | ratings |

Library: **Monocypher** (single C file, CC0/BSD-2, no allocation, used on
microcontrollers) provides EdDSA signatures, X25519, XChaCha20-Poly1305 and
BLAKE2b.
This would be the project's first third-party dependency and is recorded in
DECISIONS.md (D18) before it is added. Cost on the ARM9 must be measured;
signatures are only needed at match start/end and in the lobby, never per
frame.

## 3. Kortnen DS (Wattn)

### Today (protocol v1)

The host owns the match and validates every action (guests cannot play
illegal cards or fake raises). Two weaknesses:

- **The seed is broadcast.** Guests replay the match from the seed, so a
  modded guest can compute everyone's hand. *This is the most important hole
  to close.*
- **The host chooses the seed** and computes everything, so a modded host
  could pick a seed that deals itself good cards, or let CPU seats play with
  full knowledge.

### Protocol v2

1. **Lobby:** consoles set up a session key with the host (identity keys
   come with ratings). Each console sends a commitment to its random bytes.
2. **Shuffle:** the host reveals its bytes only after it has every
   commitment; guests reveal theirs to the host privately. The match seed is
   `BLAKE2b(all bytes)`. The host cannot steer it: it committed before
   seeing the others, and one honest console is enough to make it random.
3. **Dealing:** the host sends each guest **only its own cards**, encrypted
   with that guest's session key. The public log carries actions and played
   cards only. A sniffing or modded guest learns nothing hidden.
4. **Play:** as today, the host validates. Guests additionally check each
   public action against what they can see (e.g. a played card was not
   already played).
5. **End of match:** guests reveal their random bytes to everyone. Every
   console now knows the seed and **replays the whole match**: deals, every
   action's legality, scores, and every CPU decision (CPUs are deterministic
   given the seed and their own view). Same result → the console signs the
   match record. Any difference → it refuses, the match is shown as
   *"Ergebnis nicht bestätigt"* and is not rated.

What this stops: seeing others' cards as a guest, a stacked deck, illegal
moves by anyone, faked scores, CPUs that cheat for the host.

What it cannot stop:

- **The host sees all hands** during the match, because it deals. Full
  "mental poker" (no one sees the deck) costs too much on a 67 MHz console.
  Mitigations: (a) rated tables can use a **table console** that hosts but
  does not play (a fifth DS, e.g. at a tournament); (b) the host seat is
  shown, so players know who hosts.
- **Collusion** between real players (signals, phones) — no software fixes
  that, at a card table or anywhere else.

## 4. Raafn DS

A fighting game has no hidden information, which makes it easier:

1. **Lockstep inputs.** Consoles exchange only button states per frame (a
   few bytes), never positions, health or damage. Both run the same
   deterministic `Fight` (integer maths, no floats — already the case).
2. **State checksums.** Every 30 frames each console sends a hash of its
   fight state. If they differ, a build changed the rules (more damage,
   faster walking, no knock-out…) → the match stops as *desync*, unrated.
   A cheat therefore cannot change the outcome on the other console.
3. **Signed round results** (see leavers below), signed match result at the
   end, both including the input transcript hash.

What it cannot stop: input aids (turbo buttons, a modded build that reacts
for you with perfect timing). Inputs are legal by definition. Possible later:
flag superhuman patterns (e.g. many blocks within 2 frames of an attack
start) as a *warning*, never as automatic proof.

## 5. Ratings (Elo) that cannot be faked

### Records, not numbers

- After a verified match every human console signs the **match record**.
  Each console stores all records it took part in
  (`/data/stubn/records.dat`, append-only).
- A rating is **recomputed** from records with standard Elo (start 1000,
  K = 32 for the first 20 matches, then 16; teams in Wattn use the team
  average, both partners get the same change). Order is fixed by a logical
  clock in each record (Lamport counter), ties by record hash, so every
  console computes the same numbers from the same records.
- One rating per game (Wattn, Raafn), not shared.

### Why editing files does not help

- **Changing a rating number:** there is no stored number to change.
- **Editing or forging a record:** signatures no longer match → the record
  is dropped. You cannot sign for your opponent.
- **Deleting your losses:** only from your own copy. The opponent keeps the
  record and **gossips** it: whenever two consoles meet in a lobby they swap
  records they are missing (verified on arrival). Your loss comes back.
- **Inventing fake opponents** (Sybil): someone could create extra
  identities on emulators and sign wins against themselves. Defence: **your
  console only counts records whose players are all in your circle** — the
  identities you have personally played a verified match against. Fake
  identities never sat at a table with you, so their records are ignored.
  The cheater's inflated number exists only on their own console.

### The ladder you see

"Rangliste" shows your circle: you and everyone you have played, ranked by
rating computed from all records among them that your console holds. Two
friends may see slightly different numbers until their consoles have met
and synced; after a sync they agree exactly.

### Leaving to dodge a loss

Records alone would let a losing player switch off. So the match also
produces **signed checkpoints**: Wattn after each hand (score so far), Raafn
after each round. When a match ends without a final record, each console
rates it from the last checkpoint everyone signed: whoever was behind gets
the loss, an even score counts as a draw. Leaving while ahead just costs
you the win.

### Limits, stated plainly

- Two real players can still throw games to each other (collusion).
- Whoever copies another console's identity file can play as them (same as
  lending someone your console).
- Without an online server there is no single world ranking; the ladder is
  your circle. A server could be added later on top of the same records,
  unchanged.

## 6. Order of work

1. Monocypher integration in a new `packages/crypto` (DS + host), with
   speed measured on melonDS/hardware. Decision D18 first.
2. Kortnen protocol v2: commit–reveal seed, encrypted private hands, end of
   match replay verification. **Closes the hand-leak of v1.**
3. Identity, match records, gossip, Elo and ladder screen (shared code in
   `packages/rating`, used by both apps).
4. Raafn local wireless uses lockstep inputs and checksums to detect
   divergent game states. See [Local wireless](../games/raafn.md#local-wireless).
5. Checkpoints and leaver handling; heuristics for input aids last.
