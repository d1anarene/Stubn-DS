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
        x = stubn::ui::drawDpadHint(canvas, x, y, tr(ctx.language, Text::HintMove), col::paper);
        x += tok::space::lg;
    }
    x = stubn::ui::drawButtonHint(canvas, x, y, "A", tr(ctx.language, Text::HintConfirm), col::paper,
                                  col::paper, col::woodDeep);
    if (withBack) {
        x += tok::space::lg;
        stubn::ui::drawButtonHint(canvas, x, y, "B", tr(ctx.language, Text::Back), col::paper,
                                  col::paper, col::woodDeep);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// TitleScreen

TitleScreen::TitleScreen() : menu_(kItemCount) {}

std::array<Rect, TitleScreen::kItemCount> TitleScreen::itemRects() {
    constexpr int x = (stubn::gfx::kScreenWidth - kButtonWidth) / 2;
    constexpr int h = tok::size::button;
    constexpr int step = h + tok::space::md;
    constexpr int top = 26;
    return {{{x, top, kButtonWidth, h},
             {x, top + step, kButtonWidth, h},
             {x, top + 2 * step, kButtonWidth, h},
             {x, top + 3 * step, kButtonWidth, h}}};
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
        case kMultiplayer:
            out.navigate = ScreenId::Multiplayer;
            break;
        case kLanguage:
            ctx.language = nextLanguage(ctx.language);
            out.redraw = {true, true};
            break;
        case kAbout:
            out.navigate = ScreenId::About;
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
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.language, Text::Tagline), {0, 80, canvas.width(), 34},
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
        std::string(tr(ctx.language, Text::LanguageLabel)) + ": " + std::string(tr(ctx.language, Text::LanguageName));
    const std::string_view labels[kItemCount] = {tr(ctx.language, Text::PlayWattn),
                                                 tr(ctx.language, Text::Multiplayer), language,
                                                 tr(ctx.language, Text::About)};
    for (int i = 0; i < kItemCount; ++i) {
        stubn::ui::drawButton(canvas, rects[static_cast<std::size_t>(i)], labels[i],
                              i == kPlay ? stubn::ui::ButtonVariant::Primary
                                         : stubn::ui::ButtonVariant::Secondary,
                              {menu_.focused() == i, menu_.pressed() == i});
    }
    drawHints(canvas, ctx, true, false);
}

// ---------------------------------------------------------------------------
// MessageScreen

MessageScreen::MessageScreen(Text title, Text body) : title_(title), body_(body), buttons_(1) {}

Rect MessageScreen::backRect() {
    constexpr int w = 120;
    return {(stubn::gfx::kScreenWidth - w) / 2, 120, w, tok::size::button};
}

MessageScreen::Outcome MessageScreen::update(const InputFrame& input) {
    Outcome out;
    const Rect rects[] = {backRect()};
    FocusList::Result r = buttons_.update(input, rects);
    if (r.activated >= 0) playSfx(Sfx::Click);
    out.redraw.bottom = r.changed;
    out.back = r.activated == 0 || (!input.touching && input.isPressed(stubn::ui::kButtonB));
    return out;
}

void MessageScreen::drawTop(Canvas& canvas, const Context& ctx) const {
    constexpr int kPanelTop = 160;
    art::drawStubeWall(canvas, kPanelTop);
    Rect card{20, 18, canvas.width() - 40, 128};
    canvas.fillRoundRect(card.translated(0, 2), tok::radius::md, col::paperShade);
    canvas.fillRoundRect(card, tok::radius::md, col::ink);
    canvas.fillRoundRect(card.inset(1), tok::radius::md - 1, col::white);
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.language, title_), {card.x, card.y + 10, card.w, 20},
                           col::red, stubn::gfx::Align::Center);
    canvas.hline(card.x + 24, card.y + 34, card.w - 48, col::paperShade);
    stubn::gfx::drawTextIn(canvas, font(), tr(ctx.language, body_),
                           {card.x + 8, card.y + 40, card.w - 16, card.h - 48}, col::ink);
}

void MessageScreen::drawBottom(Canvas& canvas, const Context& ctx) const {
    art::drawFelt(canvas);
    stubn::ui::drawButton(canvas, backRect(), tr(ctx.language, Text::Back),
                          stubn::ui::ButtonVariant::Secondary,
                          {buttons_.focused() == 0, buttons_.pressed() == 0});
    drawHints(canvas, ctx, false, true);
}

// ---------------------------------------------------------------------------
// App

App::App(Radio* radio, const SettingsFile* settings)
    : settingsFile_(settings),
      radio_(radio ? *radio : noRadio_),
      multiplayer_(radio_),
      about_(Text::AboutTitle, Text::AboutBody) {
    if (settingsFile_) {
        if (auto s = settingsFile_->load()) ctx_.language = s->language;
    }
}

Redraw App::update(const InputFrame& input) {
    ++frames_;
    switch (screen_) {
        case ScreenId::Title: {
            const Language before = ctx_.language;
            TitleScreen::Outcome o = title_.update(input, ctx_);
            if (ctx_.language != before && settingsFile_) settingsFile_->save(Settings{ctx_.language});
            if (o.navigate) {
                screen_ = *o.navigate;
                // The frame count when the player starts varies from game to
                // game, which makes a good shuffle seed without a clock.
                if (screen_ == ScreenId::Wattn) {
                    networkGame_ = false;
                    wattn_.startLocal(0x5747A77Eull ^ (frames_ * 0x9E3779B97F4A7C15ull));
                }
                if (screen_ == ScreenId::Multiplayer) multiplayer_.enter();
                return {true, true};
            }
            return o.redraw;
        }
        case ScreenId::Wattn: {
            WattnScreen::Outcome o = wattn_.update(input);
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
            MultiplayerScreen::Outcome o = multiplayer_.update(input, frames_ * 0x9E3779B97F4A7C15ull);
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
        case ScreenId::About: {
            MessageScreen::Outcome o = about_.update(input);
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
        case ScreenId::About:
            if (which.top) about_.drawTop(top, ctx_);
            if (which.bottom) about_.drawBottom(bottom, ctx_);
            break;
    }
}

}  // namespace kortnen
