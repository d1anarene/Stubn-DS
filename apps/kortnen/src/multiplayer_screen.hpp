#pragma once

#include <array>
#include <optional>

#include "net_ports.hpp"
#include "radio.hpp"
#include "screen.hpp"
#include "stubn/crypto/crypto.hpp"
#include "stubn/gfx/canvas.hpp"
#include "stubn/ui/focus_list.hpp"
#include "stubn/ui/input.hpp"

namespace kortnen {

/// Local wireless multiplayer: host a table or join one, then wait in the
/// lobby until the host starts the match.
class MultiplayerScreen {
public:
    enum class Page { Menu, ChooseMode, HostLobby, Scan, Joining, ClientLobby, Message };
    static constexpr int kMaxListedHosts = 4;

    explicit MultiplayerScreen(Radio& radio);

    void enter();
    /// Shows an error page (e.g. after a lost connection).
    void showMessage(Text text);
    /// Leaves any network session and powers the radio down.
    void stop();

    struct Outcome {
        Redraw redraw;
        bool back = false;
        MatchPort* startMatch = nullptr;  ///< Set when the match begins.
    };
    Outcome update(const stubn::ui::InputFrame& input, stubn::crypto::Entropy& entropy, const wattn::Rules& rules,
                   const std::string& playerName);
    void drawTop(stubn::gfx::Canvas& canvas, const Context& ctx) const;
    void drawBottom(stubn::gfx::Canvas& canvas, const Context& ctx) const;

    Page page() const { return page_; }
    int itemCount() const { return list_.count(); }
    static stubn::gfx::Rect itemRect(int index);

private:
    void go(Page page);
    int countItems() const;

    Radio& radio_;
    Page page_ = Page::Menu;
    stubn::ui::FocusList list_;
    Text message_ = Text::ConnectionLost;
    std::optional<wattn::net::HostSession> host_;
    std::optional<wattn::net::ClientSession> client_;
    std::optional<HostPort> hostPort_;
    std::optional<ClientPort> clientPort_;
    std::array<Radio::HostInfo, kMaxListedHosts> found_{};
    int foundCount_ = 0;
    int frames_ = 0;
};

}  // namespace kortnen
