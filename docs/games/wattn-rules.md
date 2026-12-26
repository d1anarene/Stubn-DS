# Wattn — South Tyrolean Watten rules (as implemented)

Watten is a trick-taking game for four players in two teams of two; partners
sit opposite each other. This document describes the rules Kortnen DS
implements (`apps/kortnen/src/wattn/rules.*`) and where each rule comes from.
Regional variants are **house rules** (`wattn::Rules`), never silently mixed:
the defaults follow South Tyrolean open Watten, alternatives are switchable.

Sources (verified December 2026):

- **[W]** watten.org (wattn.org redirects there), *Hilfe → Watten: Spielregeln* —
  "Südtirols Treffpunkt zum Online Watten"
- **[S]** watten-suedtirol.com, *Grundregeln Watten*
- **[P]** pagat.com, *Watten* (Austrian and South Tyrolean variants)
- **[Wiki]** de.wikipedia.org, *Watten (Kartenspiel)*, section South Tyrol

## Cards [W][S]

33 cards: **Herz**, **Schell(n)**, **Laab** (Laub) and **Oachl** (Eichel), each
7, 8, 9, 10, Unter, Ober, König, Ass — plus the **Weli** (Schell 6).
No Kritische (Maxi, Belli, Spitz) in South Tyrol [P][Wiki].

## Seats, dealing and announcing

| Rule | Source | Tested in |
|---|---|---|
| Partners sit opposite; seats 0+2 vs 1+3 | [W][S] | `teamOf` |
| Play goes clockwise (to the left) | [S][W] | `dealer_rotates_left…` |
| The player right of the dealer cuts and may look at the bottom card, which stays out of play | [S] | `cutter_sees_the_bottom_card…` |
| 5 cards each, packets of 3 then 2; 13 cards stay unused | [P][S] | `all_cards_dealt_are_distinct` |
| The **dealer announces Trumpf**, the player on the dealer's **left (Vorhand) announces the Schlag** | [W][S][P] | `announcement_order…` |
| Order: Schlag first, then Trumpf; the Schlag announcer leads the first trick | [P][S][W] | `announcement_order…` |
| The next hand is dealt by the player who just announced the Schlag (dealer moves left) | [W] | `dealer_rotates_left…` |
| Open Watten: both announcements are public | [S] | — |

### Calling from the hand in Kortnen DS

Choose one of your five cards with left/right and confirm with A, or tap
the same card twice. Vorhand chooses the rank and the dealer chooses the
suit. Both callers briefly see each other's chosen cards before the first
lead. Neither card leaves the hand. Partners see only the public contract
in open play. In Blindwatten they see neither call during the hand.

At the end of a hand or match, the opponents are on the left and the local
team is on the right, regardless of seat.

## Card ranking (highest first) [W][S][P]

1. **Guater** (Guate/Gute) — the trump one rank above the Schlag; with Schlag
   Ass it is the trump 7.
2. **Rechter** — the Schlag rank in the trump suit.
3. **Blinde** (Linke) — the other cards of the Schlag rank; equal, the first
   one played wins.
4. Remaining **trumps**, Ass down to 7.
5. Cards of the **suit led**. Other cards cannot win ("dant gestochen" [Wiki]).

Note: [W] phrases the last rank as "alle anderen Karten (Höhere vor
Niedrige)"; [P] and [Wiki] state explicitly that without Schlag or trump the
highest card *of the suit led* wins, which is what we implement.

## Answering trumps ("Trumpf zugeben")

When a trump is led, a player who must answer has to play a trump or beat it
with a Schlag, if possible. **Rechter and Guater never have to be given.**
There is no obligation to follow other suits. [S][W][Wiki][P]

## Requests between the announcers [W][S][Wiki][P]

On their turn to announce, before they do, each announcer may ask the other:

- **Bessere** (*Schönere*) — new cards for both announcers. They lay their
  five cards away and get five new ones from the stock ([P][Wiki]; [S] shuffles
  them back in, [W] does not say). The card the cutter saw stays out of play.
- **Schlagtausch** (*Schlagwechsel*) — the dealer names the Schlag and Vorhand
  the Trumpf. Vorhand still leads the first trick, and the next hand is dealt
  as if nothing had happened.

The other announcer agrees or refuses. After a refusal everything stays as it
was. Once agreed, a Schlag that was already named is taken back and both are
announced anew [S]. ([W] and [Wiki] only let players ask before the first
announcement; asking on one's own turn gives the dealer a chance, too.) Each
announcer may ask for each thing once per hand, and each is granted at most
once per hand: the stock has cards for one exchange.

## The first trick stays open

The four cards of the first trick stay face up next to the team that won it
until the hand is over; later tricks are put away. [S] keeps it open until the
second trick begins, in Blindwatten. The game leaves it for the whole hand and
in open play, too: everybody has seen these cards anyway.

## Winning a hand

The first team to win **three tricks** wins the hand; remaining cards are not
played. A hand is worth **2 points**.

## Bidding ("Bieten", "Halten", "Gehen") [W][S]

- At any time during the play, **either team** may raise the value by one
  ("Drei!", then "Vier!" …). Teams must alternate.
- The other team (in the game: the opponent to the raiser's left) decides:
  **hold** — play on for the higher value; or **go** — the hand ends at once
  and the raisers score the value *before* the raise.
- A team may also **give up** (*aufgeben*) at any time; the opponents score
  the current value [W].

## Gestrichen — "es gehen die Vier" [S][W]

A team two or one point short of the target is *gestrichen* (gespannt):
13–14 of 15, 9–10 of 11, 16–17 of 18.

- From then on **nobody may raise** [S].
- If exactly one team is gestrichen and the other is **4 or more points
  behind**, the hand is automatically worth **4**. After the announcements the
  gestrichen team's announcer decides: **hold** (play for 4) or **go** (the
  other team scores 2; some places 3). [S][W]
- If both teams are gestrichen, or the gap is below 4, the hand is played for
  the normal 2 points.

## Regional variants (Einstellungen / `wattn::Rules`)

| Variant | Default (South Tyrol) | Alternative | Source | In settings |
|---|---|---|---|---|
| Target score | 15 | 11 or 18 | [W][S][P] | ✅ |
| Who must answer trumps | everybody (open Watten) | only the two announcers (blind convention); nobody (Kritisch/Bavarian) | [S][W][Wiki] | ✅ |
| Guater exists | yes | no (Austrian style) | [P] | ✅ |
| Gestrichen | "die Vier" | Austria: only the gespannt team may not raise | [S][W] / [P] | ✅ |
| Weli | lowest Schell | lowest trump | [W][S][P] | ✅ |
| Points when "the four" are refused | 2 | 3 | [S][W] | engine |
| Leading the Guater obliges others to answer trumps | yes | no | [W][S] | engine |
| Guater when the Weli is the Schlag (and so the Rechter) | none | trump 7 [W], or any other trump by house agreement | [W][S] | ✅ |
| Schlagtausch may be asked for | yes | no | [W][S][Wiki][P] | ✅ |
| Better cards may be asked for | yes | no | [W][S][Wiki][P] | ✅ |
| Guater for Schlag Ass with Schell trumps | Schell 7 | Weli | [W] | engine |
| Dealer peeks at top and bottom card | no | yes | [W][S] | engine |

"engine" means the rule is implemented and tested but not yet offered on the
settings page.

## Not (yet) implemented

These customs exist [W][S] but depend on house agreements:

- **Schönere during the play** — the other *team* decides; if it agrees, the
  hand starts again with new cards and nobody scores [W].
- **Nichts ansagen** — announcing no Schlag and/or no trump.
- Two-, three- and six-player variants.
- Table talk and signals between partners (allowed in [P]) — not modelled.
