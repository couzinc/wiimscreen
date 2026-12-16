// Mode invité (réglage, menu Réglages) : le guide Google Cast quand rien ne joue, le lecteur sinon. Le passage de
// l'un à l'autre et l'appui de 5 s qui ouvre les Réglages sont dans main.cpp (serviceGuest) ; ici, le guide.

#include "app/app_internal.h"
#include "appstate.h"

namespace app {

bool guestLocked() {
    return g_settings.guest && (g_view.screen == Screen::Controls || g_view.screen == Screen::Guest);
}

void renderGuestGuide() {
    Ui::GuestGuide g;
    g.wiim = g_settings.wiimName;
    g.ssid = g_settings.ssid;  // jamais le mot de passe
    const uint32_t now = millis();
    const uint32_t quiet = (int32_t)(now - g_idle.lastPlayingAt) > 0 ? now - g_idle.lastPlayingAt : 0;
    g.player = wr::guestShowsPlayer(g_state.online, g_state.player.playing || g_state.player.loading,
                                    !g_state.player.title.empty(), quiet);
    g.hint = g_guest.hintUntil && (int32_t)(now - g_guest.hintUntil) < 0;
    g_guest.drawnPlayer = g.player;
    g_guest.drawnHint = g.hint;
    g_ui.renderGuestGuide(g);
}

}  // namespace app
