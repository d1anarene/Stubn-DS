#pragma once

#include <array>
#include <cstdint>

namespace kortnen::cards {

/// Suits of the German-suited (Tyrolean/Salzburg pattern) deck.
enum class Suit : std::uint8_t { Herz, Schelln, Laab, Oachl };
inline constexpr int kSuitCount = 4;

/// Ranks in ascending order. `Six` exists only as the Weli (Schelln 6).
enum class Rank : std::uint8_t { Six, Seven, Eight, Nine, Ten, Unter, Ober, Koenig, Ass };
inline constexpr int kRankCount = 9;

/// A playing card. Default-constructed cards are Herz 7.
struct Card {
    Suit suit = Suit::Herz;
    Rank rank = Rank::Seven;

    constexpr bool isWeli() const { return rank == Rank::Six; }

    /// Dense index 0..32 (Weli = 32), handy for bitsets and tables.
    constexpr int index() const {
        return isWeli() ? 32 : static_cast<int>(suit) * 8 + (static_cast<int>(rank) - 1);
    }
    static constexpr Card fromIndex(int i) {
        if (i == 32) return weli();
        return {static_cast<Suit>(i / 8), static_cast<Rank>(i % 8 + 1)};
    }
    static constexpr Card weli() { return {Suit::Schelln, Rank::Six}; }

    friend constexpr bool operator==(Card, Card) = default;
};

/// Watten deck: 32 cards (7..Ass in four suits) plus the Weli.
inline constexpr int kWattenDeckSize = 33;

constexpr std::array<Card, kWattenDeckSize> wattenDeck() {
    std::array<Card, kWattenDeckSize> deck{};
    for (int i = 0; i < kWattenDeckSize; ++i) deck[static_cast<std::size_t>(i)] = Card::fromIndex(i);
    return deck;
}

/// Set of cards as a 33-bit mask over Card::index().
class CardSet {
public:
    constexpr bool contains(Card c) const { return (bits_ >> c.index()) & 1u; }
    constexpr void insert(Card c) { bits_ |= std::uint64_t{1} << c.index(); }
    constexpr void erase(Card c) { bits_ &= ~(std::uint64_t{1} << c.index()); }
    constexpr int size() const { return __builtin_popcountll(bits_); }
    constexpr bool empty() const { return bits_ == 0; }
    constexpr std::uint64_t bits() const { return bits_; }

private:
    std::uint64_t bits_ = 0;
};

}  // namespace kortnen::cards
