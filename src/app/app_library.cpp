// Bibliothèque : toutes les tuiles (presets, favoris, albums des comptes) en grille, avec des filtres par sorte de
// tuile ; filtre Qobuz / Deezer : les morceaux favoris du compte au-dessus des albums (pas une tuile). Les tuiles
// notées d'abord (plus d'étoiles d'abord), puis l'ordre de la bande (épinglées, dernières lancées). Appuis et appui
// long : main.cpp
// (activateLibrary, serviceLibraryTouch), qui partagent playPreset() et le menu de la tuile avec la bande.

#include "app/app_internal.h"
#include "app/log.h"
#include "i18n.h"
#include "storage/favorites.h"

namespace app {

// Filtre Qobuz : la liste gardée tout de suite ; relue par le WiiM seulement si cela n'arrête aucune musique
// (wr::autoReadFavTracks), ou par « Mettre à jour » (LibFavUpdate). Sans accès direct, la lecture passe par une file
// que le WiiM lance : la musique d'une autre source (Spotify, AirPlay, une radio…) ne pourrait pas revenir.
static void qobuzSection(Ui::LibFavSection& sec) {
    if (g_lib.favReload) {
        g_lib.favReload = false;
        maybeReadQobuzFavorites();
    }
    const bool reading = g_jobs.search && g_search.jobKind == SearchKind::QobuzFavorites;
    sec.update = true;
    sec.updating = reading;
    sec.title = wr::L("Favorite tracks", "Morceaux favoris");
    if (!g_lib.qobuzTracks.empty()) {  // la liste gardée reste montrée pendant sa mise à jour
        sec.tracks = &g_lib.qobuzTracks;
        if (reading) sec.title = wr::L("Updating\xE2\x80\xA6", "Mise \xC3\xA0 jour\xE2\x80\xA6");
        return;
    }
    if (reading) sec.note = wr::L("Loading your Qobuz favorites\xE2\x80\xA6", "Chargement de tes favoris Qobuz\xE2\x80\xA6");
    else if (g_lib.qobuzNote.length()) sec.note = g_lib.qobuzNote;
    else if (g_lib.qobuzSaved) sec.note = wr::L("No favorite track on Qobuz", "Aucun morceau favori sur Qobuz");
    else if (!g_state.online) sec.note = wr::L("The WiiM is not connected", "Le WiiM n'est pas connect\xC3\xA9");
    else if (g_jobs.search) sec.note = wr::L("Search in progress, touch Update in a moment",
                                             "Recherche en cours, touche Mettre \xC3\xA0 jour dans un instant");
    else sec.note = wr::L("Touch Update to read them. The music stops for a moment.",
                          "Touche Mettre \xC3\xA0 jour pour les lire. La musique s'arr\xC3\xAAte un moment.");
}

void renderLibrary(int pressed) {
    // Filtres proposés : « Tout », puis chaque sorte présente (pas de pastille vide)
    bool present[(int)wr::TileKind::Count] = {};
    for (auto& p : g_tiles.list) present[(int)wr::tileKind(p)] = true;
    // Listes des morceaux favoris des comptes : pas des tuiles, la section du filtre Qobuz / Deezer (le filtre existe
    // même sans album favori)
    const int kQ = (int)wr::TileKind::Qobuz, kD = (int)wr::TileKind::Deezer;
    const bool qList = g_tiles.favOk && (fav::hasQobuzModel() || g_lib.qobuzSaved);  // liste gardée : filtre montré
    const bool dList = g_tiles.favOk && g_settings.deezerUser.length() && fav::hasDeezerModel();
    present[kQ] |= qList;
    present[kD] |= dList;
    std::vector<int> filters = {-1};
    for (int k = 0; k < (int)wr::TileKind::Count; ++k)
        if (present[k]) filters.push_back(k);
    if (g_lib.filter >= 0 && !present[g_lib.filter]) g_lib.filter = -1;  // sorte disparue (favori retiré…)
    std::vector<int> picked;
    for (size_t i = 0; i < g_tiles.list.size(); ++i)
        if (g_lib.filter < 0 || (int)wr::tileKind(g_tiles.list[i]) == g_lib.filter) picked.push_back((int)i);
    // Notées d'abord (plus d'étoiles d'abord), puis les autres dans l'ordre de la bande
    std::vector<std::string> keys;
    for (int i : picked) keys.push_back(wr::tileKey(g_tiles.list[i]));
    std::vector<int> shown;
    for (size_t k : wr::ratingOrder(keys, g_tiles.stats)) shown.push_back(picked[k]);
    std::vector<int> stars(g_tiles.list.size());
    for (size_t i = 0; i < g_tiles.list.size(); ++i) stars[i] = g_tiles.stats.rating(wr::tileKey(g_tiles.list[i]));
    g_ui.setLibraryStars(std::move(stars));
    Ui::LibFavSection sec;
    const bool withList = (g_lib.filter == kQ && qList) || (g_lib.filter == kD && dList);
    if (withList && g_lib.filter == kQ) {
        qobuzSection(sec);
    } else if (withList) {
        const SearchKind kind = SearchKind::DeezerFavorites;
        sec.title = wr::L("Favorite tracks", "Morceaux favoris");
        // Deezer : lue à chaque appui sur le filtre (API publique, la musique continue), jamais à l'ouverture de la
        // Bibliothèque ni à un rafraîchissement (image arrivée…)
        if (g_lib.favReload) {
            g_lib.favReload = false;
            if (!g_jobs.search) loadFavoriteList(true, false);
        }
        if (g_search.resultsKind == kind && g_jobs.search)
            sec.note = wr::L("Loading your Deezer favorites\xE2\x80\xA6", "Chargement de tes favoris Deezer\xE2\x80\xA6");
        else if (g_search.resultsKind != kind)
            sec.note = g_jobs.search ? wr::L("Search in progress, touch the filter again in a moment",
                                             "Recherche en cours, retouche le filtre dans un instant")
                                     : wr::L("Touch the filter to show your favorite tracks",
                                             "Touche le filtre pour voir tes morceaux favoris");
        else if (!g_search.results.empty())
            sec.tracks = &g_search.results;
        else if (g_search.status.length())
            sec.note = g_search.status;
        else
            sec.note = wr::L("No favorite track on Deezer", "Aucun morceau favori sur Deezer");
    }
    g_lib.page = g_ui.renderLibrary(shown, filters, g_lib.filter, g_lib.page, pressed, g_lib.follow,
                                    withList ? &sec : nullptr);
    g_lib.follow = -1;
}

void openLibrary() {
    logEvent("Biblioth\xC3\xA8que : %u tuile(s)", (unsigned)g_tiles.list.size());
    g_view.screen = Screen::Library;
    g_lib.touch = -1;
    g_focus.spot[(int)Screen::Library] = wr::FocusSpot{};
    renderLibrary();
}

}  // namespace app
