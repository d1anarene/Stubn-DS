#include "app.hpp"

#include "art.hpp"
#include "sound.hpp"
#include "stubn/audio/audio.hpp"
#include "themes.hpp"

namespace kortnen {

using stubn::gfx::Canvas;
using stubn::ui::InputFrame;

namespace {
constexpr int kFadeFrames = 8;
}

App::App(Services services) : services_(std::move(services)), radio_(services_.radio ? *services_.radio : noRadio_), multiplayer_(radio_) {
    if (services_.settings) {
        if (auto s = services_.settings->load()) ctx_.settings = *s;
    }
    ctx_.firmwareName = services_.firmwareName;
    ctx_.canSave = services_.save != nullptr;
    ctx_.hasSave = services_.save && services_.save->exists();
    installSoundCues();
    applyPersonalSettings();
    updateMusic();
}

void App::updateMusic() {
    // Menus have their own tune; every match brings the next table tune.
    if (screen_ == ScreenId::Wattn) {
        stubn::audio::playMusic(static_cast<int>(Music::Game1) + gameTrack_);
    } else {
        stubn::audio::playMusic(static_cast<int>(Music::Menu));
    }
}

void App::applyPersonalSettings() {
    themes::select(ctx_.settings.deckTheme, ctx_.settings.backTheme, ctx_.settings.tableTheme);
    stubn::audio::setMusicEnabled(ctx_.settings.music);
    stubn::audio::setEffectsEnabled(ctx_.settings.sound);
    art::setCardFigures(ctx_.settings.cardFigures);
}

void App::saveSettings() const {
    if (services_.settings) services_.settings->save(ctx_.settings);
}

int App::fadeLevel() const { return ctx_.settings.animations ? fade_ * 16 / kFadeFrames : 0; }

Redraw App::go(ScreenId next) {
    screen_ = next;
    updateMusic();
    fade_ = kFadeFrames;  // fade in the new screen
    return {true, true};
}

Redraw App::enterMatch() {
    gameTrack_ = (gameTrack_ + 1) % kGameTracks;  // every match brings the next table tune
    return go(ScreenId::Wattn);
}

Redraw App::startLocalGame() {
    wattn::MatchSetup setup;
    setup.rules = ctx_.settings.rules();
    setup.difficulty = ctx_.settings.difficulty;
    setup.seed = 0x5747A77Eull ^ (frames_ * 0x9E3779B97F4A7C15ull);
    local_.start(setup);
    networkGame_ = false;
    tutorialGame_ = false;
    wattn_.start(&local_);
    return enterMatch();
}

Redraw App::continueGame() {
    if (!services_.save) return {};
    SaveError error = SaveError::None;
    auto saved = services_.save->load(error);
    if (!saved) {
        // Unreadable saves are removed so the menu stops offering them.
        services_.save->remove();
        ctx_.hasSave = false;
        wattnMenu_.enter(error == SaveError::Incompatible ? Text::SaveIncompatible : Text::SaveCorrupt);
        return {true, true};
    }
    local_.restore(*saved);
    networkGame_ = false;
    tutorialGame_ = false;
    wattn_.start(&local_);
    return enterMatch();
}

Redraw App::handleNav(Nav nav) {
    switch (nav) {
        case Nav::None: return {};
        case Nav::Title: return go(ScreenId::Title);
        case Nav::WattnMenu:
            wattnMenu_.enter();
            return go(ScreenId::WattnMenu);
        case Nav::NewGame:
            setup_.enter(GameSetupScreen::Mode::NewGame);
            setupReturn_ = ScreenId::WattnMenu;
            return go(ScreenId::GameSetup);
        case Nav::GameDefaults:
            setup_.enter(GameSetupScreen::Mode::Defaults);
            setupReturn_ = ScreenId::WattnMenu;
            return go(ScreenId::GameSetup);
        case Nav::Name:
            name_.enter(ctx_);
            return go(ScreenId::Name);
        case Nav::Appearance:
            appearanceReturn_ = screen_;
            appearance_.enter();
            return go(ScreenId::Appearance);
        case Nav::StartGame: return startLocalGame();
        case Nav::Continue: return continueGame();
        case Nav::Tutorial:
            tutorial_.start();
            networkGame_ = false;
            tutorialGame_ = true;
            wattn_.start(&tutorial_, &tutorial_);
            return enterMatch();
        case Nav::Multiplayer:
            multiplayer_.enter();
            return go(ScreenId::Multiplayer);
        case Nav::Back:
            switch (screen_) {
                case ScreenId::GameSetup: return go(setupReturn_);
                case ScreenId::Name: return go(ScreenId::GameSetup);
                case ScreenId::Appearance: return go(appearanceReturn_);
                default: return go(ScreenId::Title);
            }
    }
    return {};
}

Redraw App::update(const InputFrame& input) {
    ++frames_;
    if (fade_ > 0) --fade_;
    // Input edges and their timing are the main source of randomness.
    if (input.pressed || input.released || input.touchPressed || input.touchReleased) {
        entropy_.mix(static_cast<std::uint32_t>(frames_));
        entropy_.mix(input.held ^ (input.pressed << 16));
        entropy_.mix(static_cast<std::uint32_t>(input.touch.x) | (static_cast<std::uint32_t>(input.touch.y) << 16));
    }
    // Ignore input while a screen fades in, so taps don't hit the new screen.
    const InputFrame in = fade_ > kFadeFrames / 2 ? InputFrame{} : input;

    auto menu = [&](MenuOutcome o) {
        if (o.settingsChanged) {
            applyPersonalSettings();
            saveSettings();
        }
        // Leaving a menu with B sounds like stepping back.
        if (o.nav != Nav::None && in.isPressed(stubn::ui::kButtonB)) stubn::audio::cue(stubn::audio::Cue::Back);
        Redraw r = handleNav(o.nav);
        r |= o.redraw;
        return r;
    };

    switch (screen_) {
        case ScreenId::Title: return menu(title_.update(in, ctx_));
        case ScreenId::WattnMenu: return menu(wattnMenu_.update(in, ctx_));
        case ScreenId::GameSetup: return menu(setup_.update(in, ctx_));
        case ScreenId::Name: return menu(name_.update(in, ctx_));
        case ScreenId::Appearance: return menu(appearance_.update(in, ctx_));
        case ScreenId::Multiplayer: {
            MultiplayerScreen::Outcome o =
                multiplayer_.update(in, entropy_, ctx_.settings.rules(), ctx_.playerName());
            if (o.startMatch) {
                networkGame_ = true;
                tutorialGame_ = false;
                wattn_.start(o.startMatch);
                return enterMatch();
            }
            if (o.back) {
                if (in.isPressed(stubn::ui::kButtonB)) stubn::audio::cue(stubn::audio::Cue::Back);
                return handleNav(Nav::WattnMenu);
            }
            return o.redraw;
        }
        case ScreenId::Wattn: {
            WattnScreen::Outcome o = wattn_.update(in, ctx_);
            if (o.settingsChanged) {
                applyPersonalSettings();
                saveSettings();
            }
            if (o.matchEnded) {
                if (!tutorialGame_) {
                    ++ctx_.settings.matchesPlayed;
                    if (o.matchWon) ++ctx_.settings.matchesWon;
                    saveSettings();
                }
                // A finished match can't be continued.
                if (!networkGame_ && !tutorialGame_ && services_.save) {
                    services_.save->remove();
                    ctx_.hasSave = false;
                }
            }
            if (o.openSettings) {
                setup_.enter(GameSetupScreen::Mode::InGame);
                setupReturn_ = ScreenId::Wattn;
                return go(ScreenId::GameSetup);
            }
            if (o.saveAndExit) {
                std::optional<Text> notice;
                if (services_.save && services_.save->save(local_.match())) {
                    ctx_.hasSave = true;
                    notice = Text::Saved;
                } else {
                    notice = Text::NoFilesystem;
                }
                wattnMenu_.enter(notice);
                return go(ScreenId::WattnMenu);
            }
            if (o.restart || o.rematch) {
                if (tutorialGame_) return handleNav(Nav::Tutorial);
                return startLocalGame();
            }
            if (o.changeSettings) return handleNav(Nav::NewGame);
            if (o.exitToMenu) {
                if (networkGame_) {
                    multiplayer_.stop();
                    networkGame_ = false;
                    if (o.connectionLost) {
                        multiplayer_.showMessage(Text::ConnectionLost);
                        return go(ScreenId::Multiplayer);
                    }
                }
                return handleNav(Nav::WattnMenu);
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
        case ScreenId::WattnMenu:
            if (which.top) wattnMenu_.drawTop(top, ctx_);
            if (which.bottom) wattnMenu_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::GameSetup:
            if (which.top) setup_.drawTop(top, ctx_);
            if (which.bottom) setup_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Name:
            if (which.top) name_.drawTop(top, ctx_);
            if (which.bottom) name_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Appearance:
            if (which.top) appearance_.drawTop(top, ctx_);
            if (which.bottom) appearance_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Wattn:
            if (which.top) wattn_.drawTop(top, ctx_);
            if (which.bottom) wattn_.drawBottom(bottom, ctx_);
            break;
        case ScreenId::Multiplayer:
            if (which.top) multiplayer_.drawTop(top, ctx_);
            if (which.bottom) multiplayer_.drawBottom(bottom, ctx_);
            break;
    }
}

}  // namespace kortnen
