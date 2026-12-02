#include "app.hpp"

#include <string>

#include "art.hpp"
#include "sound.hpp"
#include "stubn/gfx/font.hpp"
#include "stubn/ui/theme.hpp"
#include "stubn/ui/widgets.hpp"

#ifndef KORTNEN_VERSION
#define KORTNEN_VERSION "dev"
#endif

namespace kortnen {

using stubn::gfx::Canvas;
using stubn::gfx::Rect;
using stubn::ui::FocusList;
using stubn::ui::InputFrame;
namespace tok = stubn::ui::tokens;
namespace col = stubn::ui::tokens::color;

namespace {

constexpr int kFooterHeight = 18;
constexpr int kButtonWidth = 184;

const stubn::gfx::Font& font() { return stubn::gfx::fonts::stubnSans(); }

void drawHints(Canvas& canvas, const Context& ctx, bool withMove, bool withBack) {
    Rect footer = art::drawFooter(canvas, kFooterHeight);
    int y = footer.y + 4;
    int x = tok::space::md;
    if (withMove) {
        x = stubn::ui::drawDpadHint(canvas, x, y, tr(ctx.settings.language, Text::HintMove), col::paper);
        x += tok::space::lg;
    }
    x = stubn::ui::drawButtonHint(canvas, x, y, "A", tr(ctx.settings.language, Text::HintConfirm), col::paper,
                                  col::paper, col::woodDeep);
    if (withBack) {
        x += tok::space::lg;
        stubn::ui::drawButtonHint(canvas, x, y, "B", tr(ctx.settings.language, Text::Back), col::paper,
                                  col::paper, col::woodDeep);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// TitleScreen

TitleScreen::TitleScreen() : menu_(kItemCount) {}

std::array<Rect, TitleScreen::kItemCount> TitleScreen::itemRects() {
    constexpr int x = (stubn::gfx::kScreenWidth - kButtonWidth) / 2;
    constexpr int h = 26;
    constexpr int step = h + 6;
    constexpr int top = 10;
    std::array<Rect, kItemCount> r{};
    for (int i = 0; i < kItemCount; ++i) r[static_cast<std::size_t>(i)] = {x, top + i * step, kButtonWidth, h};
    return r;
}

TitleScreen::Outcome TitleScreen::update(const InputFrame& input, Context& ctx) {
    Outcome out;
    auto rects = itemRects();
    FocusList::Result r = menu_.update(input, rects);
    if (r.activated >= 0) playSfx(Sfx::Click);
    out.redraw.bottom = r.changed;
    switch (r.activated) {
        case kPlay:
            out.navigate = ScreenId::Wattn;
            break;
        case kLearn:
            out.navigate = ScreenId::Wattn;
            out.launch = Launch::Tutorial;
            break;
        case kMultiplayer:
            out.navigate = ScreenId::Multiplayer;
            break;
        case kLanguage:
            ctx.settings.language = nextLanguage(ctx.settings.language);
            out.redraw = {true, true};
            break;
        case kSettings:
            out.navigate = ScreenId::Settings;
            break;
        default:
            break;
    }
    return out;
}

void TitleScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    constexpr int kPanelTop = 124;
    art::drawStubeWall(canvas, kPanelTop);

    // Suit row, logo, tagline.
    constexpr int kSuitScale = 2;
    constexpr int kSuitSize = 11 * kSuitScale;
    constexpr int kSuitGap = 14;
    constexpr int kSuitsW = 4 * kSuitSize + 3 * kSuitGap;
    int sx = (canvas.width() - kSuitsW) / 2;
    const art::Suit suits[] = {art::Suit::Herz, art::Suit::Schelln, art::Suit::Laab, art::Suit::Oachl};
    for (art::Suit s : suits) {
        art::drawSuit(canvas, s, sx, 12, kSuitScale);
        sx += kSuitSize + kSuitGap;
    }
    art::drawLogo(canvas, 48);
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.settings.language, Text::Tagline), {0, 80, canvas.width(), 34},
                           col::inkSoft);

    // Brass plaque on the panelling.
    std::string plaque = std::string("Stubn DS · v") + KORTNEN_VERSION;
    int pw = stubn::gfx::measureText(font(), plaque) + 2 * tok::space::md;
    Rect p{(canvas.width() - pw) / 2, 160, pw, 15};
    canvas.fillRoundRect(p.translated(0, 1), tok::radius::sm, col::woodDeep);
    canvas.fillRoundRect(p, tok::radius::sm, col::brassDark);
    canvas.fillRoundRect(p.inset(1), tok::radius::sm - 1, col::brass);
    stubn::gfx::drawTextIn(canvas, font(), plaque, p, col::woodDeep);
}

void TitleScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    art::drawFelt(canvas);
    auto rects = itemRects();
    std::string language =
        std::string(tr(ctx.settings.language, Text::LanguageLabel)) + ": " + std::string(tr(ctx.settings.language, Text::LanguageName));
    const std::string_view labels[kItemCount] = {
        tr(ctx.settings.language, Text::PlayWattn), tr(ctx.settings.language, Text::LearnWattn),
        tr(ctx.settings.language, Text::Multiplayer), language, tr(ctx.settings.language, Text::SettingsTitle)};
    for (int i = 0; i < kItemCount; ++i) {
        stubn::ui::drawButton(canvas, rects[static_cast<std::size_t>(i)], labels[i],
                              i == kPlay || i == kLearn ? stubn::ui::ButtonVariant::Primary
                                         : stubn::ui::ButtonVariant::Secondary,
                              {menu_.focused() == i, menu_.pressed() == i});
    }
    drawHints(canvas, ctx, true, false);
}

// ---------------------------------------------------------------------------
// SettingsScreen

SettingsScreen::SettingsScreen() : list_(kItemCount) {}

std::array<Rect, SettingsScreen::kItemCount> SettingsScreen::itemRects() {
    // Six options: compact buttons that still meet the 24 px touch target.
    constexpr int x = (stubn::gfx::kScreenWidth - kButtonWidth) / 2;
    constexpr int h = tok::size::touchTarget;
    constexpr int step = h + 2;
    constexpr int top = 12;
    std::array<Rect, kItemCount> r{};
    for (int i = 0; i < kItemCount; ++i) r[static_cast<std::size_t>(i)] = {x, top + i * step, kButtonWidth, h};
    return r;
}

SettingsScreen::Outcome SettingsScreen::update(const InputFrame& input, Context& ctx) {
    Outcome out;
    auto rects = itemRects();
    const int before = list_.focused();
    FocusList::Result r = list_.update(input, rects);
    if (r.activated >= 0) playSfx(Sfx::Click);
    out.redraw.bottom = r.changed;
    if (list_.focused() != before) out.redraw.top = true;  // help text follows focus
    Settings& s = ctx.settings;
    switch (r.activated) {
        case kTarget: {
            std::size_t i = 0;
            while (i < kTargetScores.size() && kTargetScores[i] != s.targetScore) ++i;
            s.targetScore = kTargetScores[(i + 1) % kTargetScores.size()];
            out.changed = true;
            break;
        }
        case kTrumpRule:
            s.trumpObligation = static_cast<wattn::TrumpObligation>((static_cast<int>(s.trumpObligation) + 1) % 3);
            out.changed = true;
            break;
        case kGuater:
            s.guater = !s.guater;
            out.changed = true;
            break;
        case kLimit:
            s.limitRule = s.limitRule == wattn::LimitRule::Vier ? wattn::LimitRule::NoRaise : wattn::LimitRule::Vier;
            out.changed = true;
            break;
        case kWeli:
            s.weliAlwaysTrump = !s.weliAlwaysTrump;
            out.changed = true;
            break;
        case kBack:
            out.back = true;
            break;
        default:
            break;
    }
    if (!input.touching && input.isPressed(stubn::ui::kButtonB)) out.back = true;
    if (out.changed) out.redraw = {true, true};
    return out;
}

void SettingsScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    art::drawStubeWall(canvas, 160);
    Rect card{20, 14, canvas.width() - 40, 136};
    canvas.fillRoundRect(card.translated(0, 2), tok::radius::md, col::paperShade);
    canvas.fillRoundRect(card, tok::radius::md, col::ink);
    canvas.fillRoundRect(card.inset(1), tok::radius::md - 1, col::white);
    Text title = Text::SettingsTitle, body = Text::AboutBody;
    switch (list_.focused()) {
        case kTarget: title = Text::PlayTo; body = Text::HelpTarget; break;
        case kTrumpRule: title = Text::TrumpRule; body = Text::HelpTrumpRule; break;
        case kGuater: title = Text::Guater; body = Text::HelpGuater; break;
        case kLimit: title = Text::LimitLabel; body = Text::HelpLimit; break;
        case kWeli: title = Text::WeliLabel; body = Text::HelpWeli; break;
        default: title = Text::AboutTitle; break;
    }
    stubn::gfx::drawTextIn(canvas, font(), tr(lang, title), {card.x, card.y + 8, card.w, 20}, col::red);
    canvas.hline(card.x + 24, card.y + 32, card.w - 48, col::paperShade);
    stubn::gfx::drawTextIn(canvas, font(), tr(lang, body), {card.x + 8, card.y + 38, card.w - 16, card.h - 46},
                           col::ink);
    if (list_.focused() == kBack) {
        const Settings& s = ctx.settings;
        std::string version = std::string("v") + KORTNEN_VERSION + "  \u00B7  " + std::string(tr(lang, Text::Matches)) +
                              ": " + std::to_string(s.matchesPlayed) + ", " + std::to_string(s.matchesWon) + " " +
                              std::string(tr(lang, Text::Won));
        stubn::gfx::drawTextIn(canvas, font(), version, {card.x, card.bottom() - 16, card.w, 12}, col::inkSoft);
    }
}

void SettingsScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    const Language lang = ctx.settings.language;
    const Settings& s = ctx.settings;
    art::drawFelt(canvas);
    auto rects = itemRects();
    const Text rule = s.trumpObligation == wattn::TrumpObligation::AllPlayers       ? Text::ObligationAll
                      : s.trumpObligation == wattn::TrumpObligation::AnnouncersOnly ? Text::ObligationAnnouncers
                                                                                    : Text::ObligationNone;
    auto item = [&](Text label, std::string_view value) {
        return std::string(tr(lang, label)) + ": " + std::string(value);
    };
    const std::string labels[kItemCount] = {
        item(Text::PlayTo, std::to_string(s.targetScore)),
        item(Text::TrumpRule, tr(lang, rule)),
        item(Text::Guater, tr(lang, s.guater ? Text::Yes : Text::No)),
        item(Text::LimitLabel, tr(lang, s.limitRule == wattn::LimitRule::Vier ? Text::LimitVier : Text::LimitNoRaise)),
        item(Text::WeliLabel, tr(lang, s.weliAlwaysTrump ? Text::WeliTrump : Text::WeliSchell)),
        std::string(tr(lang, Text::Back)),
    };
    for (int i = 0; i < kItemCount; ++i) {
        stubn::ui::drawButton(canvas, rects[static_cast<std::size_t>(i)], labels[i], stubn::ui::ButtonVariant::Secondary,
                              {list_.focused() == i, list_.pressed() == i});
    }
    drawHints(canvas, ctx, true, true);
}

// ---------------------------------------------------------------------------
// App

App::App(Radio* radio, const SettingsFile* settings)
    : settingsFile_(settings),
      radio_(radio ? *radio : noRadio_),
      multiplayer_(radio_) {
    if (settingsFile_) {
        if (auto s = settingsFile_->load()) ctx_.settings = *s;
    }
}

void App::saveSettings() const {
    if (settingsFile_) settingsFile_->save(ctx_.settings);
}

Redraw App::update(const InputFrame& input) {
    ++frames_;
    switch (screen_) {
        case ScreenId::Title: {
            const Language before = ctx_.settings.language;
            TitleScreen::Outcome o = title_.update(input, ctx_);
            if (ctx_.settings.language != before) saveSettings();
            if (o.navigate) {
                screen_ = *o.navigate;
                // The frame count when the player starts varies from game to
                // game, which makes a good shuffle seed without a clock.
                if (screen_ == ScreenId::Wattn) {
                    networkGame_ = false;
                    if (o.launch == Launch::Tutorial) {
                        tutorial_.start();
                        wattn_.start(&tutorial_, &tutorial_);
                    } else {
                        wattn_.startLocal(0x5747A77Eull ^ (frames_ * 0x9E3779B97F4A7C15ull), ctx_.settings.rules());
                    }
                }
                if (screen_ == ScreenId::Multiplayer) multiplayer_.enter();
                if (screen_ == ScreenId::Settings) settings_.enter();
                return {true, true};
            }
            return o.redraw;
        }
        case ScreenId::Wattn: {
            WattnScreen::Outcome o = wattn_.update(input, ctx_);
            if (o.settingsChanged) saveSettings();
            if (o.matchEnded) {
                ++ctx_.settings.matchesPlayed;
                if (o.matchWon) ++ctx_.settings.matchesWon;
                saveSettings();
            }
            if (o.exitToMenu) {
                screen_ = ScreenId::Title;
                if (networkGame_) {
                    multiplayer_.stop();
                    networkGame_ = false;
                    if (o.connectionLost) {
                        multiplayer_.showMessage(Text::ConnectionLost);
                        screen_ = ScreenId::Multiplayer;
                    }
                }
                return {true, true};
            }
            return o.redraw;
        }
        case ScreenId::Multiplayer: {
            MultiplayerScreen::Outcome o =
                multiplayer_.update(input, frames_ * 0x9E3779B97F4A7C15ull, ctx_.settings.rules());
            if (o.startMatch) {
                networkGame_ = true;
                wattn_.start(o.startMatch);
                screen_ = ScreenId::Wattn;
                return {true, true};
            }
            if (o.back) {
                screen_ = ScreenId::Title;
                return {true, true};
            }
            return o.redraw;
        }
        case ScreenId::Settings: {
            SettingsScreen::Outcome o = settings_.update(input, ctx_);
            if (o.changed) saveSettings();
            if (o.back) {
                screen_ = ScreenId::Title;
                return {true, true};
            }
            return o.redraw;
        }
    }
    return {};
}

void App::draw(Canvas& top, Canvas& bottom, Redraw which) const {
    switch (screen_) {
        case ScreenId::Title:
            if (which.top) title_.drawTop(top, ctx_);
            if (which.bottom) title_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Wattn:
            if (which.top) wattn_.drawTop(top, ctx_);
            if (which.bottom) wattn_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Multiplayer:
            if (which.top) multiplayer_.drawTop(top, ctx_);
            if (which.bottom) multiplayer_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Settings:
            if (which.top) settings_.drawTop(top, ctx_);
            if (which.bottom) settings_.drawBottom(bottom, ctx_);
            break;
    }
}

}  // namespace kortnen
