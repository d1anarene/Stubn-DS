# Wattn — South Tyrolean Watten rules (as implemented)

Watten is a trick-taking game for four players in two teams of two; partners
sit opposite each other. This document describes the rules Kortnen DS
implements (`apps/kortnen/src/wattn/rules.*`). Watten has many regional
variants; options where sources disagree are **house rules** (`wattn::Rules`).

> Research note: wattn.org was not reachable from the development
> environment. The rules below are compiled from the public sources listed at
> the end and should be cross-checked against wattn.org and local players
> (see "Open questions").

## Cards

33 cards of the German-suited (Tyrolean) deck: the suits **Herz**, **Schelln**,
**Laab** (Grün/Laub) and **Oachl** (Eichel), each with 7, 8, 9, 10, Unter,
Ober, König, Ass — plus the **Weli**, the Schelln 6.

## Dealing

The dealer shuffles; the player to the dealer's right may cut. Five cards per
player, dealt clockwise starting with the player left of the dealer
(**Vorhand**), first a packet of three, then two. The remaining 13 cards are
not used. The deal passes clockwise after every hand.

## Announcing

1. **Vorhand** announces the **Schlag**: a rank (7 … Ass, or 6 = Weli).
2. The **dealer** announces **Trumpf**: a suit.

Both announcements are public ("open Watten"). *Blind Watten*, where only the
announcers know, is a planned variant.

## Card ranking (highest first)

1. **Guater** — the trump one rank above the Schlag (if the Schlag is Ass, the
   trump 7). There is no Guater when the Weli is the Schlag. House rule
   `guater` (default on).
2. **Rechter** (Hauptschlag) — the Schlag rank in the trump suit. When the
   Schlag is 6, the Weli is the only Schlag card and is the Rechter.
3. **Blinde** — the other cards of the Schlag rank. Between Blinde, the one
   played first wins.
4. **Trumps** — the remaining trump-suit cards by rank (Ass high, Weli lowest
   when Schelln is trump).
5. **Cards of the led suit** by rank.
6. Any other card cannot win.

No Kritische (Maxi/Belli/Spitz): South Tyrol plays "unkritisch".

## Playing

Vorhand leads the first trick; the winner of each trick leads the next.
There is no obligation to follow suit. **Trumpfzwang**: when a trump is led,
a player holding a trump or Schlag must play one of those — except that the
Rechter and the Guater never have to be given. House rule `trumpObligation`:
`Always` (default), `FirstTrickOnly`, `Never`.

The first team to win **three tricks** wins the hand; remaining cards are not
played.

## Scoring and raising

- A hand is worth **2 points** (`baseValue`).
- **Bieten** (raising): on their turn, before playing, a player may raise the
  hand's value by 1. The next opponent (to the raiser's left) answers:
  - *accept* — the value increases by 1 and play continues;
  - *refuse* ("Gehen") — the raising team wins the hand at its value before
    the raise.
- A team may not raise twice in a row; the other team must raise in between.
- **Gespannt**: a team with at least `target − 2` points (13 of 15) may not raise.
- The first team to reach **15 points** (`targetScore`) wins the match.

## House rules in the game

*Einstellungen* offers the variants players disagree on most: target score
(11 / 15 / 18), Trumpfzwang scope (always / first trick only / never) and
whether the Guater exists. A multiplayer host's settings apply to everyone at
the table.

## Open questions (to verify with wattn.org / local players)

- Exact Trumpfzwang scope in South Tyrol (always vs. only when the
  Schlag-Ansager leads trump in the first trick).
- Special treatment of the Weli when cutting ("Weli beim Abheben").
- Scoring against a gespannt team (some regions start the hand at 3 points
  and let the gespannt team fold for 2).
- Whether raising is allowed before the first card is played, by players other
  than the one on turn, and value caps relative to the target.
- Blind Watten conventions (signals between partners).

## Sources

- watten-suedtirol.com: [Grundregeln](https://watten-suedtirol.com/grundregeln-watten/),
  [Glossar](https://watten-suedtirol.com/watten-glossar/),
  [Punkte zählen](https://watten-suedtirol.com/watten-punkte-zaehlen),
  [Kritisch Watten](https://watten-suedtirol.com/varianten/kritisch-watten/),
  [Blindwatten](https://watten-suedtirol.com/varianten/blindwatten/)
- [pagat.com — Watten](https://www.pagat.com/trumps/watten.html)
- [Wikipedia (de) — Watten](https://de.wikipedia.org/wiki/Watteln)
- [spielregeln-spielanleitungen.de — Watten](https://www.spielregeln-spielanleitungen.de/kartenspiel/watten/)
- [watten.org — Hilfe](https://www.watten.org/hilfe)
- [howto.cards — Watten](https://howto.cards/en/watten/)
- [kartenspiele.net — Watten](https://kartenspiele.net/watten/)
