#pragma once

#include <string_view>

#include "config.hpp"
#include "house.hpp"
#include "network.hpp"

namespace home {

/// UI languages, as in the games. Südtirolerisch is the dialect.
enum class Language { German, Italian, English, SouthTyrolean, Count };

enum class Text {
    Menu,
    Back,
    RefreshAll,
    Connection,
    Devices,
    Retry,
    LanguageLabel,
    LanguageName,
    On,
    Off,
    Run,
    Asking,
    Sending,
    Brightness,
    Page,
    Line,
    WifiOff,
    WifiConnecting,
    WifiConnected,
    WifiFailed,
    NoConfig,
    ConfigHelp,
    ConfigOk,
    ConfigProblems,
    NoDevices,
    HintSwitch,
    HintPage,
    KindSwitch,
    KindLight,
    KindAction,
    KindSensor,
    Count,
};

std::string_view tr(Language lang, Text text);
/// Advice for a Wi-Fi problem (empty for None).
std::string_view wifiAdvice(Language lang, Network::WifiProblem p);
/// What is wrong in a home.cfg line.
std::string_view configProblemText(Language lang, ConfigProblem p);
/// A device's trouble (empty for Unknown and Ok).
std::string_view statusText(Language lang, Status s);

}  // namespace home
