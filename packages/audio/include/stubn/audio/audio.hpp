#pragma once

// Sound for all Stubn DS games. Screens ask for music and effects by the
// app's own numbers; the platform installs a Backend that plays them (Maxmod
// on the DS). Without a backend (desktop, tests) every call is a no-op.
// Music and effects have separate volumes (player settings); 0 is off.

namespace stubn::audio {

class Backend {
public:
    virtual ~Backend() = default;
    virtual void playEffect(int id) = 0;
    /// Starts `track` from the beginning, looping forever or playing once.
    virtual void startMusic(int track, bool loop) = 0;
    virtual void stopMusic() = 0;
    /// False once a track started without looping has reached its end.
    virtual bool musicPlaying() const = 0;
    /// Volumes, 0..kMaxVolume each (0: the effects or music are off).
    virtual void setVolumes(int music, int effects) {
        (void)music;
        (void)effects;
    }
};

inline constexpr int kMaxVolume = 10;

/// Installs the platform's backend (null: silence). It must outlive its use.
void setBackend(Backend* backend);

/// Volume levels 0 (off) .. kMaxVolume.
void setMusicVolume(int level);
int musicVolume();
void setEffectsVolume(int level);
int effectsVolume();
inline bool musicEnabled() { return musicVolume() > 0; }
inline bool effectsEnabled() { return effectsVolume() > 0; }
/// Off, or back on at full volume.
inline void setMusicEnabled(bool on) { setMusicVolume(on ? kMaxVolume : 0); }
inline void setEffectsEnabled(bool on) { setEffectsVolume(on ? kMaxVolume : 0); }

void playEffect(int id);

/// Requests background music. Asking for the track already requested does
/// nothing, so screens may call this every frame. With music switched off
/// the request is remembered and starts when music is switched on again.
void playMusic(int track, bool loop = true);
void stopMusic();
/// The requested track, or -1.
int currentMusic();
/// True once a track requested without looping has played to its end.
bool musicFinished();

/// Interface sounds every game shares. The app maps them to its effects.
enum class Cue { Move, Confirm, Back };
void setCueEffects(int move, int confirm, int back);  ///< -1: no sound
void cue(Cue c);

}  // namespace stubn::audio
