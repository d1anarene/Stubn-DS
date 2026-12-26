#include "themes.hpp"

#include <array>

#include "art.hpp"
#include "stubn/carddeck/tyrol.hpp"
#include "stubn/theme/theme.hpp"
#include "stubn/ui/theme.hpp"

namespace kortnen::themes {

using stubn::gfx::Canvas;
using stubn::gfx::Rect;
using stubn::gfx::hex;
using stubn::theme::BackTheme;
using stubn::theme::CardFace;
using stubn::theme::DeckTheme;
using stubn::theme::TableTheme;
namespace c = stubn::ui::tokens::color;

namespace {

cards::Card toCard(CardFace f) {
    if (f.rank == 0) return cards::Card::weli();
    return {static_cast<cards::Suit>(f.suit), static_cast<cards::Rank>(f.rank)};
}

void classicFace(Canvas& canvas, CardFace face, const Rect& r) { art::classicCard(canvas, toCard(face), r); }
void classicSuit(Canvas& canvas, int suit, int x, int y, int scale) {
    art::classicSuit(canvas, static_cast<cards::Suit>(suit), x, y, scale);
}

const std::array<DeckTheme, 2> kDecks{{
    stubn::carddeck::tyrolDeck(),
    {{"Schlicht", "Semplice", "Simple", "Schlicht"}, classicFace, classicSuit},
}};

// Mirrored horse heads and crossed gable boards, drawn on a 13-pixel grid.
void raiffeisenBack(Canvas& canvas, const Rect& r) {
    constexpr auto green = hex(0x007A46);
    constexpr auto light = hex(0x209561);
    constexpr const char* mark[] = {
        "...#.....#...",
        "..###...###..",
        ".#####.#####.",
        "###.#####.###",
        "##..#####..##",
        ".....###.....",
        "....#####....",
        "...###.###...",
        "..###...###..",
        ".###.....###.",
        "..#.......#..",
    };
    canvas.fillRoundRect(r, 3, c::ink);
    canvas.fillRoundRect(r.inset(1), 2, c::white);
    const Rect field = r.inset(3);
    canvas.fillRect(field, green);
    const auto mid = field.center();
    for (int y = field.y; y < field.bottom(); ++y) {
        for (int x = field.x; x < field.right(); ++x) {
            if (((x + y) & 7) == 0 || ((x - y) & 7) == 0) canvas.setPixel(x, y, light);
        }
    }
    canvas.strokeRect(field.inset(2), c::white);
    const int scale = field.w >= 34 ? 2 : 1;
    const int half = 7 * scale;
    if (field.w < 2 * half || field.h < 2 * half) return;
    canvas.fillRect({mid.x - half, mid.y - half, half * 2, half * 2}, c::white);
    const int left = mid.x - 13 * scale / 2;
    const int top = mid.y - 11 * scale / 2;
    for (int y = 0; y < 11; ++y) {
        for (int x = 0; x < 13; ++x) {
            if (mark[y][x] == '#') {
                canvas.fillRect({left + x * scale, top + y * scale, scale, scale}, green);
            }
        }
    }
}

const std::array<BackTheme, 4> kBacks{{
    {{"Kortnen rot", "Kortnen rosso", "Kortnen red", "Kortnen rot"},
     [](Canvas& cv, const Rect& r) { art::kortnenBack(cv, r, c::red, c::redDark, c::brass); }},
    {{"Kortnen grün", "Kortnen verde", "Kortnen green", "Kortnen grian"},
     [](Canvas& cv, const Rect& r) { art::kortnenBack(cv, r, c::felt, c::feltDark, c::brass); }},
    {{"Zirbe", "Cirmolo", "Stone pine", "Zirm"},
     [](Canvas& cv, const Rect& r) { art::kortnenBack(cv, r, c::wood, c::woodDark, c::paper); }},
    {{"Raiffeisen", "Raiffeisen", "Raiffeisen", "Raiffeisen"}, raiffeisenBack},
}};

const std::array<TableTheme, 3> kTables{{
    {{"Grüner Filz", "Panno verde", "Green felt", "Grianer Filz"}, hex(0x103E3D), hex(0x144846), 6,
     c::woodDeep, c::woodDark, c::feltDark},
    {{"Blauer Filz", "Panno blu", "Blue felt", "Blauer Filz"}, hex(0x1C3152), hex(0x23385C), 4, c::woodDeep, c::woodDark,
     hex(0x1C3954)},
    {{"Zirbentisch", "Tavolo in cirmolo", "Pine table", "Zirbntisch"}, hex(0xB98552), hex(0xAD7A49), 9, c::woodDeep,
     c::woodDark, c::woodDark},
}};

template <typename T, std::size_t N>
const T& at(const std::array<T, N>& a, int i) {
    return a[static_cast<std::size_t>(i >= 0 && i < static_cast<int>(N) ? i : 0)];
}

}  // namespace

int deckCount() { return static_cast<int>(kDecks.size()); }
int backCount() { return static_cast<int>(kBacks.size()); }
int tableCount() { return static_cast<int>(kTables.size()); }

std::string_view deckName(int i, Language l) { return at(kDecks, i).names[static_cast<std::size_t>(l)]; }
std::string_view backName(int i, Language l) { return at(kBacks, i).names[static_cast<std::size_t>(l)]; }
std::string_view tableName(int i, Language l) { return at(kTables, i).names[static_cast<std::size_t>(l)]; }

const DeckTheme& deck(int i) { return at(kDecks, i); }
const BackTheme& back(int i) { return at(kBacks, i); }
const TableTheme& table(int i) { return at(kTables, i); }

void select(int deckIndex, int backIndex, int tableIndex) {
    art::useThemes(deckIndex >= 0 && deckIndex < deckCount() ? deckIndex : 0,
                   backIndex >= 0 && backIndex < backCount() ? backIndex : 0,
                   tableIndex >= 0 && tableIndex < tableCount() ? tableIndex : 0);
}

}  // namespace kortnen::themes
