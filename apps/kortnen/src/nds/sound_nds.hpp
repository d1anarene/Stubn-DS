#pragma once

namespace kortnen {

/// Starts Maxmod with the embedded sound bank (effects and music) and
/// installs it as the stubn::audio backend. Call before creating the App.
void initNdsSound();

}  // namespace kortnen
