#include "menus.hpp"

#include <string>

#include "art.hpp"
#include "help_strings.hpp"
#include "sound.hpp"
#include "stubn/audio/audio.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"
#include "themes.hpp"

#ifndef KORTNEN_VERSION
#define KORTNEN_VERSION "dev"
#endif

namespace kortnen {

using stubn::gfx::Canvas;
using stubn::gfx::Rect;
using stubn::ui::FocusList;
using stubn::ui::InputFrame;
using stubn::ui::OptionRow;
namespace tok = stubn::ui::tokens;
namespace col = stubn::ui::tokens::color;

namespace {

constexpr int kFooterHeight = 18;
constexpr int kButtonWidth = 184;

const stubn::gfx::Font& font() { return stubn::gfx::fonts::stubnSans(); }

std::string str(Language l, Text t) { return std::string(tr(l, t)); }

template <std::size_t N>
std::array<Rect, N> stackedButtons(int top, int h, int gap) {
    std::array<Rect, N> r{};
    const int x = (stubn::gfx::kScreenWidth - kButtonWidth) / 2;
    for (std::size_t i = 0; i < N; ++i) r[i] = {x, top + static_cast<int>(i) * (h + gap), kButtonWidth, h};
    return r;
}

/// Panel on the Stube wall with a heading and a paragraph.
void drawInfoCard(Canvas& canvas, std::string_view title, std::string_view body) {
    art::drawStubeWall(canvas, 160);
    Rect card{20, 14, canvas.width() - 40, 136};
    canvas.fillRoundRect(card, 10, tok::evening::line);
    canvas.fillRoundRect(card.inset(1), 9, tok::evening::night);
    canvas.hline(42, card.y, 36, tok::evening::mint);
    stubn::gfx::drawTextIn(canvas, font(), title, {card.x, card.y + 8, card.w, 20}, tok::evening::mint);
    canvas.hline(card.x + 24, card.y + 32, card.w - 48, tok::evening::line);
    stubn::gfx::drawTextIn(canvas, font(), stubn::gfx::wrapText(font(), body, card.w - 20),
                           {card.x + 8, card.y + 38, card.w - 16, card.h - 46}, col::paper);
}

template <typename E>
E cycle(E value, int delta, int count) {
    return static_cast<E>(((static_cast<int>(value) + delta) % count + count) % count);
}

}  // namespace

void drawMenuHints(Canvas& canvas, const Context& ctx, bool withMove, bool withBack) {
    const Language lang = ctx.settings.language;
    Rect footer = art::drawFooter(canvas, kFooterHeight);
    int y = footer.y + 4;
    int x = tok::space::md;
    if (withMove) x = stubn::ui::drawDpadHint(canvas, x, y, tr(lang, Text::HintMove), col::paper) + tok::space::lg;
    x = stubn::ui::drawButtonHint(canvas, x, y, "A", tr(lang, Text::HintConfirm), col::paper, col::paper, col::woodDeep);
    if (withBack)
        stubn::ui::drawButtonHint(canvas, x + tok::space::lg, y, "B", tr(lang, Text::Back), col::paper, col::paper,
                                  col::woodDeep);
}

// ---------------------------------------------------------------------------
// TitleScreen: the game collection

TitleScreen::TitleScreen() : menu_(kItemCount) {}

std::array<Rect, TitleScreen::kItemCount> TitleScreen::itemRects() {
    auto r = stackedButtons<kItemCount>(40, 28, 12);
    r[kWattn].h = 34;  // the game is the big button
    for (int i = 1; i < kItemCount; ++i) r[static_cast<std::size_t>(i)].y += 6;
    return r;
}

MenuOutcome TitleScreen::update(const InputFrame& input, Context& ctx) {
    MenuOutcome out;
    FocusList::Result r = menu_.update(input, itemRects());
    out.redraw.bottom = r.changed;
    if (r.activated >= 0) playSfx(Sfx::Click);
    switch (r.activated) {
        case kWattn: out.nav = Nav::WattnMenu; break;
        case kLanguage:
            ctx.settings.language = nextLanguage(ctx.settings.language);
            out.settingsChanged = true;
            out.redraw = {true, true};
            break;
        case kAppearance: out.nav = Nav::Appearance; break;
        default: break;
    }
    return out;
}

void TitleScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    art::drawStubeWall(canvas, 138);
    // A view through the pine frame above the table.
    for (int x : {0, 248}) {
        canvas.fillRect({x, 0, 8, 138}, col::woodDeep);
        canvas.vline(x + 3, 0, 138, col::wood);
    }
    canvas.fillRoundRect({36, 82, 184, 70}, 10, col::brass);
    canvas.fillRoundRect({37, 83, 182, 68}, 9, tok::evening::night);
    art::drawLogo(canvas, 92);
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.settings.language, Text::Tagline), {40, 117, 176, 30},
                           col::paper);
    std::string plaque = std::string("Stubn DS · v") + KORTNEN_VERSION;
    int pw = stubn::gfx::measureText(font(), plaque) + 2 * tok::space::md;
    Rect p{(canvas.width() - pw) / 2, 160, pw, 15};
    canvas.fillRoundRect(p.translated(0, 1), tok::radius::sm, col::woodDeep);
    canvas.fillRoundRect(p, tok::radius::sm, col::brassDark);
    canvas.fillRoundRect(p.inset(1), tok::radius::sm - 1, col::brass);
    stubn::gfx::drawTextIn(canvas, font(), plaque, p, col::woodDeep);
}

void TitleScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    art::drawFelt(canvas);
    auto rects = itemRects();
    // Brass inlay and the four hand-painted suits above the game list.
    canvas.hline(38, 19, 40, col::brassDark);
    canvas.hline(178, 19, 40, col::brassDark);
    for (int i = 0; i < 4; ++i) {
        const int x = 86 + i * 23;
        canvas.fillRoundRect({x, 9, 16, 20}, 3, col::paper);
        art::drawSuit(canvas, static_cast<art::Suit>(i), x + 2, 13);
    }
    const Rect w = rects[kWattn];
    stubn::ui::drawButton(canvas, w, "", stubn::ui::ButtonVariant::Primary,
                          {menu_.focused() == kWattn, menu_.pressed() == kWattn});
    const int sink = menu_.pressed() == kWattn ? 2 : 0;
    stubn::gfx::drawTextIn(canvas, font(), tr(lang, Text::WattnTitle), {w.x, w.y + sink, w.w, w.h - 3}, col::white,
                           stubn::gfx::Align::Center, 2);
    const std::string language = str(lang, Text::LanguageLabel) + ": " + str(lang, Text::LanguageName);
    stubn::ui::drawButton(canvas, rects[kLanguage], language, stubn::ui::ButtonVariant::Secondary,
                          {menu_.focused() == kLanguage, menu_.pressed() == kLanguage});
    stubn::ui::drawButton(canvas, rects[kAppearance], tr(lang, Text::Appearance), stubn::ui::ButtonVariant::Secondary,
                          {menu_.focused() == kAppearance, menu_.pressed() == kAppearance});
    drawMenuHints(canvas, ctx, true, false);
}

// ---------------------------------------------------------------------------
// WattnMenuScreen

WattnMenuScreen::WattnMenuScreen() : menu_(kItemCount) {}

void WattnMenuScreen::enter(std::optional<Text> notice) {
    notice_ = notice;
    menu_.setFocused(0);
}

std::array<Rect, WattnMenuScreen::kItemCount> WattnMenuScreen::itemRects() { return stackedButtons<kItemCount>(6, 24, 4); }

MenuOutcome WattnMenuScreen::update(const InputFrame& input, Context& ctx) {
    MenuOutcome out;
    FocusList::Result r = menu_.update(input, itemRects());
    out.redraw.bottom = r.changed;
    if (r.activated >= 0) {
        playSfx(Sfx::Click);
        if (notice_) {
            notice_.reset();
            out.redraw.top = true;
        }
    }
    switch (r.activated) {
        case kNew: out.nav = Nav::NewGame; break;
        case kContinue:
            if (ctx.hasSave) out.nav = Nav::Continue;
            break;
        case kMultiplayer: out.nav = Nav::Multiplayer; break;
        case kLearn: out.nav = Nav::Tutorial; break;
        case kSettings: out.nav = Nav::GameDefaults; break;
        case kBack: out.nav = Nav::Title; break;
        default: break;
    }
    if (!input.touching && input.isPressed(stubn::ui::kButtonB)) out.nav = Nav::Title;
    return out;
}

void WattnMenuScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    std::string body = str(lang, Text::WattnBlurb);
    if (notice_) body += "\n\n" + str(lang, *notice_);
    const Settings& s = ctx.settings;
    if (s.matchesPlayed > 0) {
        body += "\n\n" + str(lang, Text::Matches) + ": " + std::to_string(s.matchesPlayed) + ", " +
                std::to_string(s.matchesWon) + " " + str(lang, Text::Won);
    }
    drawInfoCard(canvas, tr(lang, Text::WattnTitle), body);
}

void WattnMenuScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    art::drawFelt(canvas);
    auto rects = itemRects();
    const Text labels[kItemCount] = {Text::NewGame, Text::ContinueGame, Text::Multiplayer,
                                     Text::LearnWattn, Text::GameSettings, Text::BackToCollection};
    for (int i = 0; i < kItemCount; ++i) {
        const auto variant = i == kNew ? stubn::ui::ButtonVariant::Primary : stubn::ui::ButtonVariant::Secondary;
        stubn::ui::drawButton(canvas, rects[static_cast<std::size_t>(i)], tr(lang, labels[i]), variant,
                              {menu_.focused() == i, menu_.pressed() == i});
    }
    if (!ctx.hasSave) canvas.tint(rects[kContinue].inset(-2), col::feltDark, 130);
    drawMenuHints(canvas, ctx, true, true);
}

// ---------------------------------------------------------------------------
// GameSetupScreen

GameSetupScreen::GameSetupScreen() : list_({4, 6, 248, 162}) {}

void GameSetupScreen::enter(Mode mode) {
    mode_ = mode;
    list_.setFocused(mode == Mode::NewGame ? static_cast<int>(rows().size()) - 1 : 0, static_cast<int>(rows().size()));
}

std::vector<GameSetupScreen::Row> GameSetupScreen::rows() const {
    if (mode_ == Mode::InGame) return {Row::Speed, Row::Confirm, Row::Assist, Row::Appearance, Row::Back};
    std::vector<Row> r{Row::Name,  Row::Difficulty, Row::Target, Row::GameMode, Row::Speed, Row::Confirm,
                       Row::Assist, Row::Obligation, Row::SchlagSwap, Row::BetterCards, Row::Guater, Row::WeliGuater,
                       Row::Limit, Row::Weli, Row::Appearance};
    r.push_back(mode_ == Mode::NewGame ? Row::Start : Row::Back);
    return r;
}

std::vector<OptionRow> GameSetupScreen::optionRows(const Context& ctx) const {
    const Language l = ctx.settings.language;
    const Settings& s = ctx.settings;
    std::vector<OptionRow> out;
    auto onOff = [&](bool v) { return str(l, v ? Text::On : Text::Off); };
    for (Row row : rows()) {
        switch (row) {
            case Row::Name: {
                const std::string name = ctx.playerName();
                out.push_back({str(l, Text::PlayerName), name.empty() ? std::string("-") : name});
                break;
            }
            case Row::Difficulty: {
                const Text t[] = {Text::Easy, Text::NormalLevel, Text::Hard};
                out.push_back({str(l, Text::Difficulty), str(l, t[static_cast<int>(s.difficulty)])});
                break;
            }
            case Row::Target: out.push_back({str(l, Text::PlayTo), std::to_string(s.targetScore)}); break;
            case Row::GameMode: out.push_back({str(l, Text::GameMode), str(l, s.blind ? Text::ModeBlind : Text::ModeOpen)}); break;
            case Row::Speed: {
                const Text t[] = {Text::Slow, Text::NormalSpeed, Text::Fast, Text::Instant};
                out.push_back({str(l, Text::Speed), str(l, t[static_cast<int>(s.speed)])});
                break;
            }
            case Row::Confirm: out.push_back({str(l, Text::TrickConfirm), str(l, s.manualTricks ? Text::Manual : Text::Auto)}); break;
            case Row::Assist: out.push_back({str(l, Text::Assistance), onOff(s.assist)}); break;
            case Row::Obligation: {
                // Blindwatten: only the announcers can be bound.
                const Text t[] = {Text::ObligationAll, Text::ObligationAnnouncers, Text::ObligationNone};
                const Text value = s.blind && s.trumpObligation != wattn::TrumpObligation::None ? Text::ObligationAnnouncers
                                                                                                 : t[static_cast<int>(s.trumpObligation)];
                out.push_back({str(l, Text::TrumpRule), str(l, value), !s.blind});
                break;
            }
            case Row::Guater: out.push_back({str(l, Text::Guater), str(l, s.guater ? Text::Yes : Text::No)}); break;
            case Row::SchlagSwap: out.push_back({str(l, Text::SchlagSwap), str(l, s.schlagSwap ? Text::Yes : Text::No)}); break;
            case Row::BetterCards: out.push_back({str(l, Text::BetterCards), str(l, s.betterCards ? Text::Yes : Text::No)}); break;
            case Row::WeliGuater: {
                const bool none = !s.guater || s.weliGuater == cards::Rank::Six;
                out.push_back({str(l, Text::WeliGuaterLabel),
                               none ? str(l, Text::NoGuater) : str(l, Text::Trump) + " " + std::string(rankName(l, s.weliGuater)),
                               s.guater});
                break;
            }
            case Row::Limit:
                out.push_back({str(l, Text::LimitLabel), str(l, s.limitRule == wattn::LimitRule::Vier ? Text::LimitVier : Text::LimitNoRaise)});
                break;
            case Row::Weli: out.push_back({str(l, Text::WeliLabel), str(l, s.weliAlwaysTrump ? Text::WeliTrump : Text::WeliSchell)}); break;
            case Row::Appearance: out.push_back({str(l, Text::Appearance), ""}); break;
            case Row::Start: out.push_back({str(l, Text::StartGame), "", true, true}); break;
            case Row::Back: out.push_back({str(l, mode_ == Mode::InGame ? Text::Resume : Text::Back), "", true, mode_ == Mode::InGame}); break;
        }
    }
    return out;
}

MenuOutcome GameSetupScreen::update(const InputFrame& input, Context& ctx) {
    MenuOutcome out;
    const auto rowList = rows();
    const auto options = optionRows(ctx);
    auto e = list_.update(input, options);
    if (e.changed) out.redraw = {true, true};
    if (!input.touching && input.isPressed(stubn::ui::kButtonB)) {
        out.nav = Nav::Back;
        return out;
    }
    if (e.row < 0) return out;
    playSfx(Sfx::Click);
    Settings& s = ctx.settings;
    const int d = e.delta == 0 ? 1 : e.delta;
    switch (rowList[static_cast<std::size_t>(e.row)]) {
        case Row::Name: out.nav = Nav::Name; return out;
        case Row::Difficulty: s.difficulty = cycle(s.difficulty, d, 3); break;
        case Row::Target: {
            std::size_t i = 0;
            while (i < kTargetScores.size() && kTargetScores[i] != s.targetScore) ++i;
            s.targetScore = kTargetScores[(i + kTargetScores.size() + static_cast<std::size_t>(d + 3)) % kTargetScores.size()];
            break;
        }
        case Row::GameMode: s.blind = !s.blind; break;
        case Row::Speed: s.speed = cycle(s.speed, d, 4); break;
        case Row::Confirm: s.manualTricks = !s.manualTricks; break;
        case Row::Assist: s.assist = !s.assist; break;
        case Row::Obligation: s.trumpObligation = cycle(s.trumpObligation, d, 3); break;
        case Row::Guater: s.guater = !s.guater; break;
        case Row::SchlagSwap: s.schlagSwap = !s.schlagSwap; break;
        case Row::BetterCards: s.betterCards = !s.betterCards; break;
        case Row::WeliGuater: s.weliGuater = cycle(s.weliGuater, d, cards::kRankCount); break;
        case Row::Limit: s.limitRule = cycle(s.limitRule, d, 2); break;
        case Row::Weli: s.weliAlwaysTrump = !s.weliAlwaysTrump; break;
        case Row::Appearance: out.nav = Nav::Appearance; return out;
        case Row::Start: out.nav = Nav::StartGame; return out;
        case Row::Back: out.nav = Nav::Back; return out;
    }
    out.settingsChanged = true;
    out.redraw = {true, true};
    return out;
}

void GameSetupScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Language l = ctx.settings.language;
    const auto rowList = rows();
    const Row row = rowList[static_cast<std::size_t>(std::min<int>(list_.focused(), static_cast<int>(rowList.size()) - 1))];
    Text title = Text::NewGame, body = Text::HelpStart;
    switch (row) {
        case Row::Name: title = Text::PlayerName; body = Text::HelpName; break;
        case Row::Difficulty: title = Text::Difficulty; body = Text::HelpDifficulty; break;
        case Row::Target: title = Text::PlayTo; body = Text::HelpTarget; break;
        case Row::GameMode: title = Text::GameMode; body = Text::HelpMode; break;
        case Row::Speed: title = Text::Speed; body = Text::HelpSpeed; break;
        case Row::Confirm: title = Text::TrickConfirm; body = Text::HelpConfirm; break;
        case Row::Assist: title = Text::Assistance; body = Text::HelpAssist; break;
        case Row::Obligation: title = Text::TrumpRule; body = Text::HelpTrumpRule; break;
        case Row::Guater: title = Text::Guater; body = Text::HelpGuater; break;
        case Row::SchlagSwap: title = Text::SchlagSwap; body = Text::HelpSchlagSwap; break;
        case Row::BetterCards: title = Text::BetterCards; body = Text::HelpBetterCards; break;
        case Row::WeliGuater: title = Text::WeliGuaterLabel; body = Text::HelpWeliGuater; break;
        case Row::Limit: title = Text::LimitLabel; body = Text::HelpLimit; break;
        case Row::Weli: title = Text::WeliLabel; body = Text::HelpWeli; break;
        case Row::Appearance: title = Text::Appearance; body = Text::HelpAppearance; break;
        case Row::Start: title = Text::StartGame; body = Text::HelpStart; break;
        case Row::Back: title = mode_ == Mode::InGame ? Text::Resume : Text::GameSettings; body = Text::HelpStart; break;
    }
    drawInfoCard(canvas, tr(l, title), tr(l, body));
}

void GameSetupScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    art::drawFelt(canvas);
    list_.draw(canvas, optionRows(ctx));
    drawMenuHints(canvas, ctx, true, true);
}

// ---------------------------------------------------------------------------
// NameScreen

NameScreen::NameScreen() : keyboard_({8, 76, 242, 96}, kMaxNameBytes) {}

void NameScreen::enter(const Context& ctx) { keyboard_.setText(ctx.playerName()); }

MenuOutcome NameScreen::update(const InputFrame& input, Context& ctx) {
    MenuOutcome out;
    auto r = keyboard_.update(input);
    if (r.changed) out.redraw = {true, true};
    if (r.done) {
        playSfx(Sfx::Click);
        ctx.settings.playerName = keyboard_.text() == ctx.firmwareName ? std::string() : keyboard_.text();
        out.settingsChanged = true;
        out.nav = Nav::Back;
    }
    return out;
}

void NameScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Language l = ctx.settings.language;
    drawInfoCard(canvas, tr(l, Text::PlayerName), "");
    Rect field{44, 70, 168, 26};
    canvas.fillRoundRect(field, tok::radius::sm, col::ink);
    canvas.fillRoundRect(field.inset(1), tok::radius::sm - 1, col::paper);
    const std::string shown = keyboard_.text() + "_";
    stubn::gfx::drawTextIn(canvas, font(), shown, field, col::ink, stubn::gfx::Align::Center, 2);
}

void NameScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    art::drawFelt(canvas);
    canvas.fillRect({0, 0, canvas.width(), 70}, col::feltDark);
    stubn::gfx::drawTextIn(canvas, font(), stubn::gfx::wrapText(font(), tr(ctx.settings.language, Text::HelpName), 240),
                           {4, 8, 248, 56}, col::paper);
    keyboard_.draw(canvas, tr(ctx.settings.language, Text::HintConfirm));
}

// ---------------------------------------------------------------------------
// AppearanceScreen

AppearanceScreen::AppearanceScreen() : list_({4, 6, 248, 162}) {}

std::vector<OptionRow> AppearanceScreen::optionRows(const Context& ctx) const {
    const Language l = ctx.settings.language;
    const Settings& s = ctx.settings;
    auto onOff = [&](bool v) { return str(l, v ? Text::On : Text::Off); };
    // Volume: "aus" or "7 / 10".
    auto volume = [&](int v) {
        if (v <= 0) return str(l, Text::Off);
        return std::to_string(v) + " / 10";
    };
    return {
        {str(l, Text::LanguageLabel), str(l, Text::LanguageName)},
        {str(l, Text::CardDeck), std::string(themes::deckName(s.deckTheme, l))},
        {str(l, Text::CardBack), std::string(themes::backName(s.backTheme, l))},
        {str(l, Text::TableTheme), std::string(themes::tableName(s.tableTheme, l))},
        {str(l, Text::Music), volume(s.music)},
        {str(l, Text::Sound), volume(s.sound)},
        {str(l, Text::Animations), onOff(s.animations)},
        {str(l, Text::CardFigures), onOff(s.cardFigures)},
        {str(l, Text::Back), ""},
    };
}

MenuOutcome AppearanceScreen::update(const InputFrame& input, Context& ctx) {
    MenuOutcome out;
    auto e = list_.update(input, optionRows(ctx));
    if (e.changed) out.redraw = {true, true};
    if (!input.touching && input.isPressed(stubn::ui::kButtonB)) {
        out.nav = Nav::Back;
        return out;
    }
    if (e.row < 0) return out;
    Settings& s = ctx.settings;
    const int d = e.delta == 0 ? 1 : e.delta;
    auto wrap = [](int v, int d2, int n) { return ((v + d2) % n + n) % n; };
    switch (static_cast<Row>(e.row)) {
        case Row::Language: s.language = cycle(s.language, d, static_cast<int>(Language::Count)); break;
        case Row::Deck: s.deckTheme = wrap(s.deckTheme, d, themes::deckCount()); break;
        case Row::Back: s.backTheme = wrap(s.backTheme, d, themes::backCount()); break;
        case Row::Table: s.tableTheme = wrap(s.tableTheme, d, themes::tableCount()); break;
        // Volumes 0 (off) .. 10; one step per press, wrapping (10 -> off).
        case Row::Music: s.music = wrap(s.music, d, 11); break;
        case Row::Sound: s.sound = wrap(s.sound, d, 11); break;
        case Row::Animations: s.animations = !s.animations; break;
        case Row::CardFigures: s.cardFigures = !s.cardFigures; break;
        case Row::Done:
            playSfx(Sfx::Click);
            out.nav = Nav::Back;
            return out;
    }
    themes::select(s.deckTheme, s.backTheme, s.tableTheme);
    art::setCardFigures(s.cardFigures);
    stubn::audio::setMusicVolume(s.music);
    stubn::audio::setEffectsVolume(s.sound);
    playSfx(Sfx::Click);
    out.settingsChanged = true;
    out.redraw = {true, true};
    return out;
}

void AppearanceScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    // Live preview: a few cards of the chosen deck and the back on the table.
    art::drawFelt(canvas);
    canvas.fillRect({0, 0, canvas.width(), 18}, tok::evening::night);
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.settings.language, Text::Appearance), {0, 1, canvas.width(), 16},
                           col::paper);
    using cards::Card;
    using cards::Rank;
    using cards::Suit;
    const Card hand[] = {{Suit::Herz, Rank::Koenig}, {Suit::Schelln, Rank::Ober}, {Suit::Laab, Rank::Unter},
                         {Suit::Oachl, Rank::Ass}, Card::weli()};
    const int w = art::kHandCardW, gap = 5;
    int x = (canvas.width() - (5 * w + 4 * gap)) / 2;
    for (const Card& c : hand) {
        art::drawCard(canvas, c, {x, 34, w, art::kHandCardH});
        x += w + gap;
    }
    art::drawCardBack(canvas, {70, 110, art::kTableCardW, art::kTableCardH});
    art::drawCardBack(canvas, {74, 106, art::kTableCardW, art::kTableCardH});
    art::drawCard(canvas, {Suit::Laab, Rank::Ten}, {130, 108, art::kTableCardW, art::kTableCardH});
    art::drawCard(canvas, {Suit::Herz, Rank::Seven}, {170, 112, art::kTableCardW, art::kTableCardH});
}

void AppearanceScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    art::drawFelt(canvas);
    list_.draw(canvas, optionRows(ctx));
    drawMenuHints(canvas, ctx, true, true);
}

}  // namespace kortnen
