// Écrans plein page : Réglages, Journal, test tactile, choix du WiiM, mise à jour, information, configuration.
#include "ui/ui_internal.h"

// -------------------------------------------------------------- plein écran

// Gros bouton de menu : titre et sous-titre, sur carte
static void menuButton(M5Canvas& C, const wr::Rect& r, const char* title, const char* sub, uint32_t dot, int sc16) {
    C.fillRoundRect(r.x, r.y, r.w, r.h, sc16, kCard);
    C.fillCircle(r.x + sc16 * 2, r.y + r.h / 2, sc16 * 2 / 3, dot);
    // Titre et sous-titre centrés ensemble dans la rangée (le titre débordait au-dessus du bord, vu au simulateur)
    C.setTextDatum(textdatum_t::top_left);
    useFont(C, kSmall);
    const int subH = C.fontHeight();
    useFont(C, kMid);
    const int titleH = C.fontHeight(), gap = sc16 / 4;
    const int top = r.y + (r.h - titleH - gap - subH) / 2;
    C.setTextColor(kText);
    const int tx = r.x + sc16 * 4, tw = r.right() - sc16 - tx;  // textes coupés (…) à la largeur de la rangée
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    C.drawString(wr::wrapText(title, tw, 1, measure)[0].c_str(), tx, top);
    useFont(C, kSmall);
    C.setTextColor(kText2);
    C.drawString(wr::wrapText(sub, tw, 1, measure)[0].c_str(), tx, top + titleH + gap);
}

void Ui::renderMenu(const char* version, bool guest) {
    beginScreen(View::Other);
    auto& C = canvas_;
    background();
    navRail(1);
    const wr::Rect& A = layout_.content;
    const int W = A.w, H = C.height();
    // Hauteur des rangées : celle des deux lignes de texte (marges comprises dans la police), au moins sc(58)
    useFont(C, kMid);
    const int titleH = C.fontHeight();
    useFont(C, kSmall);
    const int textH = titleH + sc(4) + C.fontHeight();
    const int bw = std::min(W - 2 * sc(40), sc(560)), bh = std::max(sc(58), textH + sc(2)), gap = sc(8);
    // Titre « Réglages », 5 rangées, Fermer, version : le tout tient dans la hauteur (rangées remontées si besoin)
    const int below = sc(14) + sc(44) + sc(40);
    const int y0 = std::min(A.y + sc(92), A.bottom() - below - 5 * bh - 4 * gap);
    const int x = A.x + (W - bw) / 2;
    C.setTextDatum(textdatum_t::bottom_center);
    useFont(C, kBig);
    C.setTextColor(kText);
    C.drawString(wr::L("Settings", "R\xC3\xA9glages"), A.x + W / 2, y0 - sc(20));
    wr::Rect menuRects[7];
    menuRects[MenuConfig] = wr::Rect{x, y0, bw, bh};
    menuRects[MenuUpdate] = wr::Rect{x, y0 + bh + gap, bw, bh};
    menuRects[MenuTouch] = wr::Rect{x, y0 + 2 * (bh + gap), bw, bh};
    menuRects[MenuLog] = wr::Rect{x, y0 + 3 * (bh + gap), bw, bh};
    menuButton(C, menuRects[MenuConfig], wr::L("Setup", "Configuration"),
               wr::L("Wi-Fi, WiiM, presets, voice", "Wi-Fi, WiiM, presets, voix"),
               accent_, sc(16));
    menuButton(C, menuRects[MenuUpdate], wr::L("Update", "Mise \xC3\xA0 jour"),
               wr::L("Install new firmware over Wi-Fi", "Installer un nouveau firmware par le Wi-Fi"), kText2,
               sc(16));
    menuButton(C, menuRects[MenuTouch], wr::L("Touch test", "Test tactile"),
               wr::L("See where the screen detects your finger", "Voir o\xC3\xB9 l'\xC3\xA9" "cran d\xC3\xA9tecte ton doigt"),
               kText2, sc(16));
    menuButton(C, menuRects[MenuLog], wr::L("Log", "Journal"),
               wr::L("Recent events, for troubleshooting", "Derniers \xC3\xA9v\xC3\xA9nements, pour le diagnostic"), kText2,
               sc(16));
    menuRects[MenuSleep] = wr::Rect{x, y0 + 4 * (bh + gap), bw, bh};
    menuButton(C, menuRects[MenuSleep], wr::L("Sleep", "Mise en veille"),
               wr::L("Power off; the power button turns it back on", "\xC3\x89teindre ; le bouton d'alimentation rallume"),
               kText2,
               sc(16));
    // Fermer centré ; interrupteur du mode invité à sa gauche. Sans la place (portrait étroit) : les deux côte à côte,
    // centrés ensemble
    const int cw = sc(150), ch = sc(44), between = sc(16);
    useFont(C, kSmall);
    const char* guestText = wr::L("Guest mode", "Mode invit\xC3\xA9");
    const int sw = sc(52), sh = sc(28), pad = sc(18);
    const int gw = (int)C.textWidth(guestText) + sw + 2 * pad + sc(14);
    const int cy = menuRects[MenuSleep].bottom() + sc(14);
    int cx = A.x + (W - cw) / 2, gx = cx - between - gw;
    if (gx < A.x + sc(10)) {
        gx = A.x + (W - (gw + between + cw)) / 2;
        cx = gx + gw + between;
    }
    menuRects[MenuClose] = wr::Rect{cx, cy, cw, ch};
    menuRects[MenuGuest] = wr::Rect{gx, cy, gw, ch};
    const wr::Rect& c = menuRects[MenuClose];
    C.fillRoundRect(c.x, c.y, c.w, c.h, c.h / 2, kCard);
    C.setTextDatum(textdatum_t::middle_center);
    C.setTextColor(kText);
    C.drawString(wr::L("Close", "Fermer"), c.x + c.w / 2, c.y + c.h / 2 + 1);
    {
        const wr::Rect& g = menuRects[MenuGuest];
        C.fillRoundRect(g.x, g.y, g.w, g.h, g.h / 2, kCard);
        C.setTextDatum(textdatum_t::middle_left);
        C.setTextColor(guest ? kText : kText2);
        C.drawString(guestText, g.x + pad, g.y + g.h / 2 + 1);
        const int sx = g.right() - pad - sw, sy = g.y + (g.h - sh) / 2;
        C.fillRoundRect(sx, sy, sw, sh, sh / 2, guest ? accent_ : kTrack);
        C.fillCircle(guest ? sx + sw - sh / 2 : sx + sh / 2, sy + sh / 2, sh / 2 - sc(4), guest ? kBg : kText2);
    }
    C.setTextDatum(textdatum_t::bottom_right);
    C.setTextColor(kText2);
    C.drawString((String("Version ") + version).c_str(), C.width() - sc(20), H - sc(14));
    // Touchables (la barre est inscrite par navRail) : les sept choix, dans l'ordre de MenuChoice
    for (int i = 0; i < 7; ++i)
        targets_.add(wr::Act::MenuChoice, i, menuRects[i], i == MenuConfig ? wr::kTargetDefault : 0);
    present();
}

// ----------------------------------------------------------------------------------------------- mode invité

// Illustration du guide : un téléphone, l'app de musique avec le bouton Cast entouré, et la liste « Diffuser sur »
// ouverte, le WiiM choisi
void Ui::guidePhone(const wr::Rect& area, const String& wiim) {
    auto& C = canvas_;
    const int ph = std::min(area.h, area.w * 2), pw = ph / 2;
    const int px = area.x + (area.w - pw) / 2, py = area.y + (area.h - ph) / 2, rad = pw / 7, bez = std::max(3, pw / 22);
    C.fillRoundRect(px, py, pw, ph, rad, 0x2A2D35u);  // boîtier
    const wr::Rect scr{px + bez, py + bez * 2, pw - 2 * bez, ph - bez * 4};
    C.fillRoundRect(scr.x, scr.y, scr.w, scr.h, std::max(2, rad - bez), 0x15171Cu);
    C.fillRoundRect(px + pw / 2 - pw / 10, py + bez / 2 + 1, pw / 5, std::max(2, bez), bez / 2, 0x15171Cu);  // haut-parleur
    // App de musique : pochette, deux lignes de texte, barre de lecture
    const int m = scr.w / 10;
    const int bar = scr.y + m, iconR = std::max(sc(14), scr.w / 9);
    const int icx = scr.right() - m - iconR, icy = bar + iconR;
    C.fillCircle(icx, icy, iconR + sc(5), mix(accent_, kBg, 0.55f));  // halo : c'est là qu'on touche
    C.fillCircle(icx, icy, iconR, accent_);
    castIcon(icx, icy + sc(1), iconR * 3 / 5, kBg, accent_);
    const int cov = scr.w - 2 * m, cy0 = icy + iconR + m;
    C.fillRoundRect(scr.x + m, cy0, cov, cov * 3 / 4, sc(8), mix(accent_, 0x15171Cu, 0.35f));
    const int ly = cy0 + cov * 3 / 4 + m;
    C.fillRoundRect(scr.x + m, ly, cov * 3 / 4, sc(10), sc(5), kTrack);
    C.fillRoundRect(scr.x + m, ly + sc(20), cov / 2, sc(10), sc(5), 0x26282Fu);
    // Liste « Diffuser sur » : carte claire en bas de l'écran du téléphone, le WiiM en surbrillance
    const int sh = std::min(scr.h / 2, sc(190)), sy = scr.bottom() - sh;
    C.fillRoundRect(scr.x, sy, scr.w, sh, sc(16), 0xF1F2F4u);
    C.fillRect(scr.x, scr.bottom() - sc(16), scr.w, sc(16), 0xF1F2F4u);
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    useFont(C, kTiny);
    C.setTextDatum(textdatum_t::top_left);
    C.setTextColor(0x5A5D66u);
    const int tx = scr.x + m;
    C.drawString(wr::wrapText(wr::L("Cast to", "Diffuser sur"), scr.w - 2 * m, 1, measure)[0].c_str(), tx, sy + sc(14));
    const int rowY = sy + sc(14) + C.fontHeight() + sc(10), rowH = std::max(sc(44), (int)C.fontHeight() + sc(18));
    if (rowY + rowH <= scr.bottom() - sc(4)) {
        C.fillRoundRect(scr.x + m / 2, rowY, scr.w - m, rowH, rowH / 2, mix(accent_, 0xF1F2F4u, 0.25f));
        const int sR = rowH / 4;  // enceinte : un petit rond dans un rectangle arrondi
        const int sx = scr.x + m / 2 + rowH / 2;
        C.fillRoundRect(sx - sR, rowY + rowH / 2 - sR * 3 / 2, sR * 2, sR * 3, sR / 2, 0x1F2128u);
        C.fillCircle(sx, rowY + rowH / 2 + sR / 3, sR / 2, mix(accent_, 0xF1F2F4u, 0.25f));
        C.setTextDatum(textdatum_t::middle_left);
        C.setTextColor(0x1F2128u);
        const String name = wiim.length() ? wiim : String("WiiM");
        const int nx = sx + sR + sc(10);
        C.drawString(wr::wrapText(name.c_str(), scr.right() - m - nx, 1, measure)[0].c_str(), nx, rowY + rowH / 2 + 1);
    }
    const int row2 = rowY + rowH + sc(10);
    if (row2 + sc(10) <= scr.bottom() - sc(10)) C.fillRoundRect(scr.x + m, row2 + sc(6), scr.w / 2, sc(10), sc(5), 0xC9CBD1u);
}

// Guide du mode invité : l'illustration à gauche (en haut en portrait), les trois étapes à droite. Les polices ne
// suivent pas la taille de l'écran : la plus grande série de polices qui tient (titre sur une ligne, tout en hauteur)
// est choisie, d'abord avec les sous-lignes des étapes, puis sans.
void Ui::renderGuestGuide(const GuestGuide& g) {
    beginScreen(View::Other);
    auto& C = canvas_;
    background();
    const int W = C.width(), H = C.height(), m = sc(36);
    const bool tall = H > W;
    wr::Rect pic, area;
    if (tall) {
        pic = wr::Rect{m, m, W - 2 * m, H * 2 / 5 - m};
        area = wr::Rect{m, H * 2 / 5 + sc(24), W - 2 * m, H - H * 2 / 5 - sc(24) - m};
    } else {
        const int split = W / 3;
        pic = wr::Rect{m, m, split - m - sc(10), H - 2 * m};
        area = wr::Rect{split + sc(24), m, W - split - sc(24) - m, H - 2 * m};
    }
    guidePhone(pic, g.wiim);
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    const String name = g.wiim.length() ? g.wiim : String(wr::L("the WiiM", "le WiiM"));
    const char* oq = wr::L("\xE2\x80\x9C", "\xC2\xAB\xC2\xA0");
    const char* cq = wr::L("\xE2\x80\x9D", "\xC2\xA0\xC2\xBB");
    const String mains[3] = {
        g.ssid.length() ? String(wr::L("Join the Wi-Fi ", "Connecte-toi au Wi-Fi ")) + oq + g.ssid + cq
                        : String(wr::L("Join the Wi-Fi of this screen", "Connecte-toi au Wi-Fi de cet \xC3\xA9" "cran")),
        wr::L("Open your music app", "Ouvre ton app de musique"),
        String(wr::L("Touch Cast and choose ", "Touche Cast et choisis ")) + oq + name + cq,
    };
    const char* subs[3] = {
        wr::L("Your phone and this screen on the same network", "Ton t\xC3\xA9l\xC3\xA9phone et cet \xC3\xA9" "cran sur le m\xC3\xAA" "me r\xC3\xA9seau"),
        "YouTube Music, Spotify, Deezer, Qobuz, TuneIn\xE2\x80\xA6",
        wr::L("The Cast button is at the top of the player", "Le bouton Cast est en haut du lecteur"),
    };
    const char* title = wr::L("Play your music here", "Mets ta musique ici");
    const char* lead = wr::L("With Google Cast, from your phone", "Avec Google Cast, depuis ton t\xC3\xA9l\xC3\xA9phone");
    const char* foot = wr::L("Your music then shows here.", "Ta musique s'affiche alors ici.");
    const char* backText = wr::L("Back to the player", "Revenir au lecteur");
    const char* hintText = wr::L("Settings: hold the title for 5 s (owner)", "R\xC3\xA9glages : titre tenu 5 s (propri\xC3\xA9taire)");
    // Séries de polices (titre, étapes, petites lignes), de la plus grande à la plus petite
    const uint8_t* const sets[2][3] = {{kBig, kMid, kSmall}, {kMid, kSmall, kTiny}};
    const int btnH = sc(56), gap = sc(14);
    struct Plan {
        int set = 1;
        bool subs = false;
        int titleH = 0, midH = 0, smallH = 0, num = 0, tx = 0, tw = 0, lines[3] = {1, 1, 1}, height = 0;
    } plan;
    bool found = false;
    for (int set = 0; set < 2 && !found; ++set)
        for (int withSubs = 1; withSubs >= 0 && !found; --withSubs) {
            Plan p;
            p.set = set;
            p.subs = withSubs == 1;
            useFont(C, sets[set][0]);
            p.titleH = C.fontHeight();
            const bool titleFits = (int)C.textWidth(title) <= area.w;
            useFont(C, sets[set][1]);
            p.midH = C.fontHeight();
            useFont(C, sets[set][2]);
            p.smallH = C.fontHeight();
            p.num = std::max(sc(34), p.midH + sc(4));
            p.tx = area.x + p.num + sc(16);
            p.tw = area.right() - p.tx;
            useFont(C, sets[set][1]);
            int h = p.titleH + sc(6) + p.smallH + sc(22);
            for (int i = 0; i < 3; ++i) {
                p.lines[i] = (int)wr::wrapText(mains[i].c_str(), p.tw, 2, measure).size();
                h += std::max(p.num, p.lines[i] * p.midH + (p.subs ? sc(2) + p.smallH : 0)) + gap;
            }
            h += sc(8) + p.smallH + (g.player ? sc(14) + btnH : 0) + (g.hint ? sc(10) + p.smallH : 0);
            p.height = h;
            if ((titleFits && h <= area.h) || (set == 1 && withSubs == 0)) {
                plan = p;
                found = true;
            }
        }
    const uint8_t* fTitle = sets[plan.set][0];
    const uint8_t* fMid = sets[plan.set][1];
    const uint8_t* fSmall = sets[plan.set][2];
    int y = area.y + std::max(0, (area.h - plan.height) / 2);
    // Titre (tenu 5 s : Réglages, pour le propriétaire)
    useFont(C, fTitle);
    C.setTextDatum(textdatum_t::top_left);
    C.setTextColor(kText);
    C.drawString(wr::wrapText(title, area.w, 1, measure)[0].c_str(), area.x, y);
    const wr::Rect titleR{area.x, y, std::min(area.w, (int)C.textWidth(title)), plan.titleH};
    y += plan.titleH + sc(6);
    useFont(C, fSmall);
    C.setTextColor(kText2);
    C.drawString(wr::wrapText(lead, area.w, 1, measure)[0].c_str(), area.x, y);
    y += plan.smallH + sc(22);
    for (int i = 0; i < 3; ++i) {
        const int h = std::max(plan.num, plan.lines[i] * plan.midH + (plan.subs ? sc(2) + plan.smallH : 0));
        C.fillCircle(area.x + plan.num / 2, y + plan.num / 2, plan.num / 2, accent_);
        useFont(C, fMid);
        C.setTextDatum(textdatum_t::middle_center);
        C.setTextColor(kBg);
        C.drawString(String(i + 1).c_str(), area.x + plan.num / 2, y + plan.num / 2 + 1);
        C.setTextDatum(textdatum_t::top_left);
        C.setTextColor(kText);
        int ly = y + (plan.lines[i] == 1 && !plan.subs ? (plan.num - plan.midH) / 2 : 0);
        for (auto& l : wr::wrapText(mains[i].c_str(), plan.tw, 2, measure)) {
            C.drawString(l.c_str(), plan.tx, ly);
            ly += plan.midH;
        }
        if (plan.subs) {
            useFont(C, fSmall);
            C.setTextColor(kText2);
            C.drawString(wr::wrapText(subs[i], plan.tw, 1, measure)[0].c_str(), plan.tx, ly + sc(2));
        }
        y += h + gap;
    }
    useFont(C, fSmall);
    C.setTextColor(kText2);
    y += sc(8);
    C.drawString(wr::wrapText(foot, area.w, 1, measure)[0].c_str(), area.x, y);
    y += plan.smallH;
    wr::Rect back;
    if (g.player) {
        y += sc(14);
        const int bw = std::min(area.w, (int)C.textWidth(backText) + 2 * sc(32));
        back = wr::Rect{area.x, y, bw, btnH};
        C.fillRoundRect(back.x, back.y, back.w, back.h, btnH / 2, accent_);
        C.setTextDatum(textdatum_t::middle_center);
        C.setTextColor(kBg);
        C.drawString(backText, back.x + bw / 2, back.y + btnH / 2 + 1);
        C.setTextDatum(textdatum_t::top_left);
        y += btnH;
    }
    if (g.hint) {
        y += sc(10);
        C.setTextColor(kText2);
        C.drawString(wr::wrapText(hintText, area.w, 1, measure)[0].c_str(), area.x, y);
    }
    if (back.w > 0) targets_.add(wr::Act::GuestPlayer, 0, back, wr::kTargetDefault);
    targets_.add(wr::Act::GuestTitle, 0, titleR, wr::Rect{titleR.x - sc(16), titleR.y - sc(16), titleR.w + sc(32), titleR.h + sc(32)},
                 wr::kTargetNoFocus);
    present();
}

// Menu d'une tuile : en-tête (image, nom, artiste), puis les choix, puis Fermer. Ouvert par un appui long sur la tuile
// Carte des étoiles du menu d'une tuile (tileStars_), `rating` pleines : la même au dessin complet et partiel
void Ui::drawTileStars(int rating) {
    const wr::Rect& b = tileStars_;
    canvas_.fillRoundRect(b.x, b.y, b.w, b.h, sc(16), kCard);
    const int cellW = b.w / wr::TileStats::kMaxRating, r = std::min(sc(22), b.h / 2 - sc(8));
    for (int k = 0; k < wr::TileStats::kMaxRating; ++k)
        starIcon(b.x + k * cellW + cellW / 2, b.y + b.h / 2 + sc(2), r, k < rating ? kStar : kStarOff);
}

void Ui::updateTileStars(int rating) {
    if (tileStars_.w <= 0) return;
    drawTileStars(rating);
    presentRect(tileStars_);
}

void Ui::renderTileMenu(int index, bool pinned, bool removable, int rating) {
    beginScreen(View::Other);
    auto& C = canvas_;
    background();
    navRail(0);
    const wr::Rect& A = layout_.content;
    const int W = A.w;
    if (index < 0 || index >= (int)presets_.size()) {
        present();
        return;
    }
    const wr::Preset& p = presets_[index];
    useFont(C, kMid);
    const int titleH = C.fontHeight();
    useFont(C, kSmall);
    const int textH = titleH + sc(4) + C.fontHeight();
    const int bw = std::min(W - 2 * sc(40), sc(560)), bh = std::max(sc(58), textH + sc(2)), gap = sc(8);
    const int side = thumbSide(), pad = sc(12);
    const int headH = side + 2 * pad;
    const int rows = removable ? 2 : 1;
    const int cw = sc(150), ch = sc(44), starH = sc(64);
    // En-tête, étoiles, rangées et Fermer centrés ensemble dans la hauteur
    const int total = headH + sc(12) + starH + sc(12) + rows * bh + (rows - 1) * gap + sc(14) + ch;
    const int x = A.x + (W - bw) / 2;
    const int y0 = A.y + std::max(sc(16), (A.h - total) / 2);
    // En-tête : image de la tuile et ses deux lignes
    C.fillRoundRect(x, y0, bw, headH, sc(16), kCard);
    tileArt(index, x + pad, y0 + pad, kCard);
    const int tx = x + pad + side + sc(16), tw = x + bw - pad - tx;
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    useFont(C, kMid);
    const int lh = C.fontHeight();
    useFont(C, kSmall);
    const int sh = p.sub.empty() ? 0 : C.fontHeight() + sc(4);
    const int ty = y0 + (headH - lh - sh) / 2;
    C.setTextDatum(textdatum_t::top_left);
    useFont(C, kMid);
    C.setTextColor(kText);
    C.drawString(wr::wrapText(p.label, tw, 1, measure)[0].c_str(), tx, ty);
    if (!p.sub.empty()) {
        useFont(C, kSmall);
        C.setTextColor(kText2);
        C.drawString(wr::wrapText(p.sub, tw, 1, measure)[0].c_str(), tx, ty + lh + sc(4));
    }
    // Note : cinq étoiles sur toute la largeur (une case touchable chacune) ; la même étoile retouchée l'efface
    wr::Rect starRects[wr::TileStats::kMaxRating];
    const int sy = y0 + headH + sc(12);
    tileStars_ = wr::Rect{x, sy, bw, starH};
    drawTileStars(rating);
    const int cellW = bw / wr::TileStats::kMaxRating;
    for (int k = 0; k < wr::TileStats::kMaxRating; ++k) starRects[k] = wr::Rect{x + k * cellW, sy, cellW, starH};
    wr::Rect rects[3];
    int y = sy + starH + sc(12);
    rects[TilePin] = wr::Rect{x, y, bw, bh};
    menuButton(C, rects[TilePin], pinned ? wr::L("Unpin", "D\xC3\xA9s\xC3\xA9pingler") : wr::L("Pin to the front", "\xC3\x89pingler en t\xC3\xAAte"),
               pinned ? wr::L("Back to its usual place", "Retour \xC3\xA0 sa place habituelle")
                      : wr::L("Stays at the front", "Reste en t\xC3\xAAte"),
               accent_, sc(16));
    y += bh + gap;
    if (removable) {
        rects[TileRemove] = wr::Rect{x, y, bw, bh};
        menuButton(C, rects[TileRemove], wr::L("Remove from favorites", "Retirer des favoris"),
                   wr::L("The tile goes away", "La tuile dispara\xC3\xAEt"), kRed, sc(16));
        y += bh + gap;
    }
    rects[TileClose] = wr::Rect{A.x + (W - cw) / 2, y - gap + sc(14), cw, ch};
    const wr::Rect& c = rects[TileClose];
    C.fillRoundRect(c.x, c.y, c.w, c.h, c.h / 2, kCard);
    useFont(C, kSmall);
    C.setTextDatum(textdatum_t::middle_center);
    C.setTextColor(kText);
    C.drawString(wr::L("Close", "Fermer"), c.x + c.w / 2, c.y + c.h / 2 + 1);
    // Touchables (la barre est inscrite par navRail) : les étoiles, puis les choix dans l'ordre de TileChoice
    for (int k = 0; k < wr::TileStats::kMaxRating; ++k) targets_.add(wr::Act::TileRate, k + 1, starRects[k]);
    targets_.add(wr::Act::TileChoice, TilePin, rects[TilePin], wr::kTargetDefault);
    if (removable) targets_.add(wr::Act::TileChoice, TileRemove, rects[TileRemove]);
    targets_.add(wr::Act::TileChoice, TileClose, rects[TileClose]);
    present();
}

// Bibliothèque : filtres en haut (pastilles), toutes les tuiles en grille (même taille et même ordre que la bande),
// pages en bas si besoin. Un appui joue la tuile, un appui long ouvre son menu (main.cpp)
int Ui::renderLibrary(const std::vector<int>& shown, const std::vector<int>& filters, int filter, int page, int pressed,
                      int follow, const LibFavSection* fav) {
    beginScreen(View::Other);
    auto& C = canvas_;
    background();
    navRail(3);
    const wr::Rect& A = layout_.content;
    const int m = sc(18), X = A.x + m, W = A.w - 2 * m;
    // Grille : tuiles de la taille de celles de la bande (colonnes d'abord : les filtres s'alignent dessus)
    const int chipH = sc(48), cg = sc(10);
    const wr::Rect t0 = layout_.presets.empty() ? wr::Rect{0, 0, sc(150), sc(150)} : layout_.presets[0];
    const int tw = t0.w, th = t0.h, g = sc(12), navH = sc(56);
    const int cols = std::max(1, (W + g) / (tw + g));
    const int gx = X + (W - (cols * tw + (cols - 1) * g)) / 2;
    // Pastilles des filtres, à la largeur de leur texte. Toutes se voient (sinon un filtre choisi ne pourrait plus se
    // voir ni se rechoisir) : marges réduites si la ligne est trop courte, puis une seconde ligne (portrait étroit ;
    // les polices ne suivent pas la taille de l'écran)
    static const char* const kEn[] = {"Presets", "Favorites", "Qobuz", "Deezer"};
    static const char* const kFr[] = {"Presets", "Favoris", "Qobuz", "Deezer"};
    auto chipText = [&](int f) { return f < 0 ? wr::L("All", "Tout") : (f < 4 ? wr::L(kEn[f], kFr[f]) : "?"); };
    useFont(C, kSmall);
    C.setTextDatum(textdatum_t::middle_center);
    const int n = (int)filters.size();
    int text = 0;
    for (int f : filters) text += (int)C.textWidth(chipText(f));
    const int pad = n > 0 ? std::max(sc(12), std::min(sc(20), (W - text - (n - 1) * cg) / (2 * n))) : sc(20);
    const int total = text + n * 2 * pad + std::max(0, n - 1) * cg;
    const int x0 = gx + total <= X + W ? gx : X;  // alignées sur la grille, sinon depuis la marge
    std::vector<std::pair<int, wr::Rect>> chips;
    {
        int cx = x0, cy = A.y + m;
        for (int f : filters) {
            const int w = (int)C.textWidth(chipText(f)) + 2 * pad;
            if (cx > x0 && cx + w > X + W) cx = x0, cy += chipH + cg;  // ligne suivante
            chips.push_back({f, wr::Rect{cx, cy, w, chipH}});
            cx += w + cg;
        }
    }
    for (auto& c : chips) {
        const wr::Rect& r = c.second;
        const bool on = c.first == filter;
        C.fillRoundRect(r.x, r.y, r.w, r.h, r.h / 2, on ? accent_ : kCard);
        C.setTextColor(on ? kBg : kText);
        C.drawString(chipText(c.first), r.x + r.w / 2, r.y + r.h / 2 + 1);
    }
    int above = chips.empty() ? A.y + m + chipH : chips.back().second.bottom();
    // Section des morceaux favoris (filtre Qobuz / Deezer) : en-tête (titre, Tout voir, Tout lire, Aléatoire), puis
    // les premières lignes ; la place d'une rangée de tuiles reste en dessous s'il y a des albums
    std::vector<std::pair<int, wr::Rect>> favRows;
    wr::Rect favAll, favPlay, favMix, favUpd;
    if (fav) {
        auto measure = [&](const std::string& s) { return (int)C.textWidth(s.c_str()); };
        const int n = fav->tracks ? (int)fav->tracks->size() : 0;
        const int hy = above + sc(16), bh = sc(48), bg2 = sc(10), rowH = sc(64), rg = sc(8);
        // Boutons de même largeur (un tiers au plus de la ligne) : places fixes, les scripts du simulateur les touchent
        const int bw = std::min(sc(170), (W - 2 * bg2) / 3);
        useFont(C, kSmall);
        C.setTextDatum(textdatum_t::middle_center);
        int left = X + W;
        if (n > 0) {
            const char* mixText = wr::L("Shuffle", "Al\xC3\xA9" "atoire");
            const char* playText = wr::L("Play all", "Tout lire");
            const String allText = String(wr::L("All ", "Les ")) + String(n) + " \xE2\x80\xBA";
            const int mw = bw, pw = bw, aw = bw;
            favMix = wr::Rect{left - mw, hy, mw, bh};
            favPlay = wr::Rect{favMix.x - bg2 - pw, hy, pw, bh};
            favAll = wr::Rect{favPlay.x - bg2 - aw, hy, aw, bh};
            left = favAll.x;
            C.fillRoundRect(favPlay.x, favPlay.y, pw, bh, bh / 2, accent_);
            C.setTextColor(kBg);
            C.drawString(playText, favPlay.x + pw / 2, hy + bh / 2 + 1);
            C.fillRoundRect(favMix.x, favMix.y, mw, bh, bh / 2, kCard);
            C.fillRoundRect(favAll.x, favAll.y, aw, bh, bh / 2, kCard);
            C.setTextColor(kText);
            C.drawString(mixText, favMix.x + mw / 2, hy + bh / 2 + 1);
            C.drawString(allText.c_str(), favAll.x + aw / 2, hy + bh / 2 + 1);
        }
        // Mettre à jour : rond à flèche à gauche des boutons ; sans morceau, un bouton à texte à leur place
        const uint32_t updFg = fav->updating ? mix(kText2, kCard, 0.5f) : kText;
        if (fav->update && n > 0) {
            favUpd = wr::Rect{left - bg2 - bh, hy, bh, bh};
            C.fillCircle(favUpd.x + bh / 2, hy + bh / 2, bh / 2, kCard);
            refreshIcon(favUpd.x + bh / 2, hy + bh / 2, bh * 3 / 10, updFg);
            left = favUpd.x;
        } else if (fav->update) {
            const char* updText = wr::L("Update", "Mettre \xC3\xA0 jour");
            const int uw = std::max(bw, (int)C.textWidth(updText) + 2 * sc(20));
            favUpd = wr::Rect{left - uw, hy, uw, bh};
            C.fillRoundRect(favUpd.x, hy, uw, bh, bh / 2, kCard);
            C.setTextColor(updFg);
            C.drawString(updText, favUpd.x + uw / 2, hy + bh / 2 + 1);
            left = favUpd.x;
        }
        C.setTextDatum(textdatum_t::middle_left);
        C.setTextColor(kText);
        if (left - X - sc(12) >= sc(60))
            C.drawString(wr::wrapText(fav->title, left - X - sc(12), 1, measure)[0].c_str(), X, hy + bh / 2 + 1);
        above = hy + bh;
        if (n == 0) {  // note : deux lignes au plus
            C.setTextDatum(textdatum_t::top_left);
            C.setTextColor(kText2);
            above += sc(10);
            for (const std::string& line : wr::wrapText(fav->note.c_str(), W, 2, measure)) {
                C.drawString(line.c_str(), X, above);
                above += C.fontHeight();
            }
        } else {
            // Lignes montrées : la place restante, moins une rangée de tuiles s'il y a des albums (3 au plus, 8 sans)
            // Une rangée de tuiles, et la barre des pages si les albums n'y tiennent pas (sinon elle couvrirait la rangée)
            const int tilesNeed = shown.empty() ? 0 : th + sc(16) + ((int)shown.size() > cols ? navH + sc(10) : 0);
            const int avail = A.bottom() - m - above - sc(10) - tilesNeed;
            const int k = std::min(n, std::max(1, std::min(shown.empty() ? 8 : 3, (avail + rg) / (rowH + rg))));
            for (int i = 0; i < k; ++i) {
                const wr::Rect r{X, above + sc(10) + i * (rowH + rg), W, rowH};
                const wr::QueueTrack& t = (*fav->tracks)[i];
                C.fillRoundRect(r.x, r.y, r.w, r.h, sc(12), kCard);
                const int tx = r.x + sc(18), rw = r.w - sc(36);
                C.setTextDatum(textdatum_t::top_left);
                useFont(C, kSmall);
                C.setTextColor(kText);
                C.drawString(wr::wrapText(t.title.empty() ? "?" : t.title, rw, 1, measure)[0].c_str(), tx, r.y + sc(6));
                std::string under = t.artist;
                if (!t.album.empty()) under += (under.empty() ? "" : " \xC2\xB7 ") + t.album;
                useFont(C, kTiny);
                C.setTextColor(kText2);
                if (!under.empty()) C.drawString(wr::wrapText(under, rw, 1, measure)[0].c_str(), tx, r.y + r.h / 2 + sc(2));
                favRows.push_back({i, r});
            }
            above = favRows.back().second.bottom();
        }
        useFont(C, kSmall);
    }
    const int top = above + sc(16);
    auto rowsFor = [&](int bottom) { return std::max(1, (bottom - top + g) / (th + g)); };
    int rows = rowsFor(A.bottom() - m);
    if ((int)shown.size() > cols * rows) rows = rowsFor(A.bottom() - m - navH - sc(10));  // place des pages
    const int per = cols * rows;
    const int pages = std::max(1, ((int)shown.size() + per - 1) / per);
    for (size_t k = 0; follow >= 0 && k < shown.size(); ++k)
        if (shown[k] == follow) page = (int)k / per;
    page = std::max(0, std::min(pages - 1, page));
    std::vector<std::pair<int, wr::Rect>> tiles;
    for (int k = 0; k < per && page * per + k < (int)shown.size(); ++k) {
        const int i = shown[page * per + k];
        if (i < 0 || i >= (int)presets_.size()) continue;
        const wr::Rect r{gx + (k % cols) * (tw + g), top + (k / cols) * (th + g), tw, th};
        tileAt(r, i, i == pressed, libStars(i));
        tiles.push_back({i, r});
    }
    libTiles_ = tiles;
    if (shown.empty() && !fav) {
        C.setTextDatum(textdatum_t::middle_center);
        C.setTextColor(kText2);
        C.drawString(wr::L("No tile here yet", "Aucune tuile ici pour l'instant"), A.x + A.w / 2, top + sc(80));
    }
    // Pages
    wr::Rect prev, next;
    if (pages > 1) {
        const int ny = A.bottom() - m - navH, nw = sc(200);
        C.setTextDatum(textdatum_t::middle_center);
        if (page > 0) {
            prev = wr::Rect{X, ny, nw, navH};
            C.fillRoundRect(prev.x, prev.y, prev.w, prev.h, navH / 2, kCard);
            C.setTextColor(kText);
            C.drawString(wr::L("Previous", "Pr\xC3\xA9" "c\xC3\xA9" "dents"), prev.x + nw / 2, ny + navH / 2 + 1);
        }
        if (page < pages - 1) {
            next = wr::Rect{X + W - nw, ny, nw, navH};
            C.fillRoundRect(next.x, next.y, next.w, next.h, navH / 2, kCard);
            C.setTextColor(kText);
            C.drawString(wr::L("Next", "Suivants"), next.x + nw / 2, ny + navH / 2 + 1);
        }
        C.setTextColor(kText2);
        C.drawString((String(page + 1) + " / " + String(pages)).c_str(), X + W / 2, ny + navH / 2 + 1);
    }
    // Touchables (la barre est inscrite par navRail) : filtres, tuiles (la première par défaut), pages
    for (auto& c : chips) targets_.add(wr::Act::LibFilter, c.first, c.second);
    if (favAll.w > 0) {
        targets_.add(wr::Act::LibFavAll, 0, favAll);
        targets_.add(wr::Act::LibFavPlay, 0, favPlay);
        targets_.add(wr::Act::LibFavPlay, 1, favMix);
    }
    if (favUpd.w > 0) targets_.add(wr::Act::LibFavUpdate, 0, favUpd);
    for (size_t k = 0; k < favRows.size(); ++k)
        targets_.add(wr::Act::LibFavRow, favRows[k].first, favRows[k].second, k == 0 ? wr::kTargetDefault : 0);
    for (size_t k = 0; k < tiles.size(); ++k)
        targets_.add(wr::Act::LibTile, tiles[k].first, tiles[k].second, k == 0 && favRows.empty() ? wr::kTargetDefault : 0);
    if (prev.w > 0) targets_.add(wr::Act::LibPage, -1, prev);
    if (next.w > 0) targets_.add(wr::Act::LibPage, 1, next);
    present();
    return page;
}

bool Ui::updateLibraryTile(int index, bool pressed) {
    for (auto& t : libTiles_) {
        if (t.first != index || index < 0 || index >= (int)presets_.size()) continue;
        const wr::Rect& r = t.second;
        auto& C = canvas_;
        C.setClipRect(r.x, r.y, r.w, r.h);
        bg_.pushSprite(&C, 0, 0);
        tileAt(r, index, pressed, libStars(index));
        C.clearClipRect();
        presentRect(r);
        return true;
    }
    return false;
}

// Journal : les lignes les plus récentes en bas, sur deux colonnes si besoin
void Ui::renderLog(const std::vector<String>& lines, const char* version) {
    beginScreen(View::Other);
    auto& C = canvas_;
    C.fillScreen(kBg);
    navRail(1);
    const wr::Rect& A = layout_.content;
    const int W = C.width(), H = C.height(), m = sc(20), X = A.x + m, Y = A.y + m;
    useFont(C, kMid);
    C.setTextDatum(textdatum_t::top_left);
    C.setTextColor(kText);
    C.drawString(wr::L("Log", "Journal"), X, Y);
    const int bw = sc(150), bh = sc(44), qw = sc(170);
    useFont(C, kSmall);
    C.setTextColor(kText2);
    const String ver = String("Version ") + version;
    if (X + sc(150) + C.textWidth(ver.c_str()) < W - m - bw - sc(24) - qw)  // sinon : version dans Réglages
        C.drawString(ver.c_str(), X + sc(150), Y + sc(6));
    const wr::Rect logClose = wr::Rect{W - bw - m, Y, bw, bh};
    C.fillRoundRect(logClose.x, logClose.y, bw, bh, bh / 2, kCardHi);
    C.setTextDatum(textdatum_t::middle_center);
    C.setTextColor(kText);
    C.drawString(wr::L("Close", "Fermer"), logClose.x + bw / 2, logClose.y + bh / 2 + 1);
    // Diagnostic de la file de lecture du WiiM (service UPnP PlayQueue)
    const wr::Rect logQueue = wr::Rect{logClose.x - sc(12) - qw, Y, qw, bh};
    C.fillRoundRect(logQueue.x, logQueue.y, qw, bh, bh / 2, kCard);
    C.drawRoundRect(logQueue.x, logQueue.y, qw, bh, bh / 2, accent_);
    C.drawString(wr::L("WiiM queue", "File du WiiM"), logQueue.x + qw / 2, logQueue.y + bh / 2 + 1);
    targets_.add(wr::Act::LogClose, 0, logClose, wr::kTargetDefault);
    targets_.add(wr::Act::LogQueue, 0, logQueue);
    // Lignes : police fine, pleine largeur ; une ligne longue passe sur 3 lignes au plus.
    // On part de la plus récente (en bas) et on remonte tant qu'il y a de la place.
    useFont(C, kTiny);
    C.setTextDatum(textdatum_t::top_left);
    const int top = Y + bh + sc(14), lh = C.fontHeight() + sc(2);
    const int rowsFit = std::max(1, (H - top - m) / lh), textW = W - X - m;
    auto measure = [&](const std::string& s) { return (int)C.textWidth(s.c_str()); };
    std::vector<std::pair<std::string, bool>> rows;  // texte, dernière entrée
    for (int i = (int)lines.size() - 1; i >= 0 && (int)rows.size() < rowsFit; --i) {
        auto wrapped = wr::wrapText(lines[i].c_str(), textW, 3, measure);
        for (int k = (int)wrapped.size() - 1; k >= 0 && (int)rows.size() < rowsFit; --k)
            rows.emplace_back((k ? "    " : "") + wrapped[k], i == (int)lines.size() - 1);
    }
    for (int r = 0; r < (int)rows.size(); ++r) {
        const auto& row = rows[rows.size() - 1 - r];
        C.setTextColor(row.second ? kText : kText2);
        C.drawString(row.first.c_str(), X, top + r * lh);
    }
    present();
}

// Test tactile : quadrillage, rond sous le doigt, coordonnées, nombre d'appuis
void Ui::renderTouchTest(int x, int y, int count) {
    beginScreen(View::Other);
    auto& C = canvas_;
    C.fillScreen(kBg);
    const int W = C.width(), H = C.height();
    for (int gx = 0; gx <= W; gx += W / 8) C.drawFastVLine(std::min(gx, W - 1), 0, H, kCard);
    for (int gy = 0; gy <= H; gy += H / 6) C.drawFastHLine(0, std::min(gy, H - 1), W, kCard);
    C.drawRect(0, 0, W, H, kText2);
    useFont(C, kMid);
    C.setTextDatum(textdatum_t::top_left);
    C.setTextColor(kText);
    C.drawString(wr::L("Touch test", "Test tactile"), sc(24), sc(20));
    useFont(C, kSmall);
    C.setTextColor(kText2);
    C.drawString(wr::L("Touch the screen: a circle should appear under your finger.",
                       "Touche l'\xC3\xA9" "cran : un rond doit appara\xC3\xAEtre sous ton doigt."),
                 sc(24), sc(76));
    String info = String(wr::L("Screen ", "\xC3\x89" "cran ")) + String(W) + " x " + String(H) + wr::L("   Taps: ", "   Appuis : ") +
                  String(count);
    if (x >= 0) info += String(wr::L("   Last: x ", "   Dernier : x ")) + String(x) + ", y " + String(y);
    C.drawString(info.c_str(), sc(24), sc(110));
    if (x >= 0) {
        C.fillCircle(x, y, sc(34), accent_);
        C.drawFastHLine(0, y, W, accent_);
        C.drawFastVLine(x, 0, H, accent_);
        C.fillCircle(x, y, sc(6), kText);
    }
    const int bw = sc(150), bh = sc(48);
    const wr::Rect touchClose = wr::Rect{W - bw - sc(20), sc(20), bw, bh};
    C.fillRoundRect(touchClose.x, touchClose.y, bw, bh, bh / 2, kCardHi);
    C.setTextDatum(textdatum_t::middle_center);
    C.setTextColor(kText);
    C.drawString(wr::L("Close", "Fermer"), touchClose.x + bw / 2, touchClose.y + bh / 2 + 1);
    targets_.add(wr::Act::TouchClose, 0, touchClose, wr::kTargetDefault);
    present();
}

void Ui::renderPicker(const std::vector<std::pair<std::string, std::string>>& devices) {
    beginScreen(View::Other);
    auto& C = canvas_;
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    background();
    const int W = C.width(), H = C.height(), m = sc(40);
    C.setTextDatum(textdatum_t::top_left);
    useFont(C, kBig);
    C.setTextColor(kText);
    C.drawString(devices.empty() ? wr::L("No WiiM found", "Aucun WiiM trouv\xC3\xA9")
                 : devices.size() == 1 ? wr::L("Use this WiiM?", "Utiliser ce WiiM ?") : wr::L("Which WiiM?", "Quel WiiM ?"), m, m);
    int y = m + C.fontHeight() + sc(16);
    useFont(C, kSmall);
    C.setTextColor(kText2);
    if (devices.empty()) {
        for (auto& l : wr::wrapText(wr::L("Check that the WiiM is on and connected to the same Wi-Fi as the Tab5, then retry. "
                                          "You can also enter its IP address in the setup.",
                                          "V\xC3\xA9rifie que le WiiM est allum\xC3\xA9 et branch\xC3\xA9 sur le m\xC3\xAA" "me "
                                          "Wi-Fi que le Tab5, puis r\xC3\xA9" "essaie. Tu peux aussi saisir son adresse IP "
                                          "dans la configuration."),
                                    W - 2 * m, 4, measure)) {
            C.drawString(l.c_str(), m, y);
            y += C.fontHeight() + sc(6);
        }
    } else {
        C.drawString(devices.size() == 1
                         ? wr::L("One player is on your Wi-Fi: check its name, then tap it.",
                                 "Un lecteur est sur ton Wi-Fi : v\xC3\xA9rifie son nom, puis touche-le.")
                         : wr::L("Several players are on your Wi-Fi: tap the one to control.",
                                 "Plusieurs lecteurs sont sur ton Wi-Fi : touche celui \xC3\xA0 commander."),
                     m, y);
        y += C.fontHeight() + sc(20);
        const int cols = W > H ? 2 : 1, gap = sc(16);
        const int cw = (W - 2 * m - (cols - 1) * gap) / cols, ch = sc(84);
        for (size_t i = 0; i < devices.size() && i < 6; ++i) {
            wr::Rect r{m + (int)(i % cols) * (cw + gap), y + (int)(i / cols) * (ch + gap), cw, ch};
            targets_.add(wr::Act::PickDevice, (int)i, r, i == 0 ? wr::kTargetDefault : 0);
            C.fillRoundRect(r.x, r.y, r.w, r.h, sc(16), kCard);
            C.fillCircle(r.x + sc(34), r.y + r.h / 2, sc(14), accent_);
            useFont(C, kMid);
            C.setTextColor(kText);
            C.setTextDatum(textdatum_t::top_left);
            auto name = wr::wrapText(devices[i].first, r.w - sc(80), 1, measure);
            C.drawString(name.empty() ? "WiiM" : name[0].c_str(), r.x + sc(64), r.y + sc(10));
            useFont(C, kSmall);
            C.setTextColor(kText2);
            C.drawString(devices[i].second.c_str(), r.x + sc(64), r.y + r.h - sc(10) - C.fontHeight());
        }
    }
    // Réessayer / Configuration
    const int bw = sc(190), bh = sc(48), gap = sc(16);
    const wr::Rect pickRetry = wr::Rect{W / 2 - gap / 2 - bw, H - m - bh, bw, bh};
    const wr::Rect pickConfig = wr::Rect{W / 2 + gap / 2, H - m - bh, bw, bh};
    useFont(C, kSmall);
    C.setTextDatum(textdatum_t::middle_center);
    for (auto* b : {&pickRetry, &pickConfig}) {
        C.fillRoundRect(b->x, b->y, b->w, b->h, b->h / 2, b == &pickRetry && devices.empty() ? accent_ : kCard);
        C.setTextColor(b == &pickRetry && devices.empty() ? kBg : kText);
        C.drawString(b == &pickRetry ? wr::L("Retry", "R\xC3\xA9" "essayer") : wr::L("Setup", "Configuration"), b->x + b->w / 2, b->y + b->h / 2 + 1);
    }
    // Les lecteurs (inscrits plus haut), puis Réessayer et Configuration ; focus de départ : le premier lecteur,
    // sinon Réessayer
    targets_.add(wr::Act::PickRetry, 0, pickRetry, devices.empty() ? wr::kTargetDefault : 0);
    targets_.add(wr::Act::PickSetup, 0, pickConfig);
    present();
}

void Ui::showUpdate(const String& url, const String& code, const char* version, int percent, const String& status,
                    const GithubOffer& github) {
    beginScreen(View::Other);
    auto& C = canvas_;
    background();
    const int W = C.width(), H = C.height(), m = sc(40);
    const bool landscape = W > H;
    // Lignes du bas : version installée et, au-dessus, la recherche sur GitHub (cachée pendant un envoi ou un
    // message). Chaque ligne a une forme courte, prise quand la longue ne tient pas (petits écrans, polices fixes).
    String ghLong, ghShort;
    const String tag = github.tag;
    switch (github.state) {
        case GithubOffer::Hidden: break;
        case GithubOffer::Checking:
            ghLong = wr::L("Looking for a new version on GitHub\xE2\x80\xA6", "Recherche d'une nouvelle version sur GitHub\xE2\x80\xA6");
            ghShort = wr::L("GitHub\xE2\x80\xA6", "GitHub\xE2\x80\xA6");
            break;
        case GithubOffer::Available:
            ghLong = String(github.newer ? wr::L("New version: ", "Nouvelle version : ")
                                         : wr::L("Latest version: ", "Derni\xC3\xA8re version : ")) + tag;
            ghShort = String(github.newer ? wr::L("New: ", "Nouvelle : ") : wr::L("Latest: ", "Derni\xC3\xA8re : ")) + tag;
            break;
        case GithubOffer::UpToDate: ghLong = ghShort = wr::L("Up to date", "\xC3\x80 jour"); break;
        case GithubOffer::Failed:
            ghLong = String(wr::L("GitHub not reachable (", "GitHub injoignable (")) + github.note + ")";
            ghShort = wr::L("GitHub not reachable", "GitHub injoignable");
            break;
    }
    if (percent >= 0 || status.length()) ghLong = ghShort = "";
    const String verLong = String(wr::L("Installed version: ", "Version install\xC3\xA9" "e : ")) + version;
    const String verShort = String(wr::L("Installed: ", "Install\xC3\xA9" "e : ")) + version;
    useFont(C, kSmall);
    const int lineH = C.fontHeight() + sc(8), lines = ghLong.length() ? 2 : 1;
    const int bw = sc(150), bh = sc(44), rowY = H - sc(24) - bh;  // rangée des boutons
    // Paysage : lignes à gauche des boutons ; portrait : au-dessus d'eux, sur toute la largeur
    const int linesBottom = landscape ? H - sc(24) : rowY - sc(12);
    const int linesTop = landscape ? rowY : linesBottom - lines * lineH;

    // QR code de l'adresse : le téléphone ouvre la page sans rien taper (et sans « https:// » ajouté par le
    // navigateur). Paysage : à droite, en haut ; portrait : sous les textes, à la taille de la place libre.
    const int pad = sc(14);
    auto drawQr = [&](int qx, int qy, int qr) {
        C.fillRoundRect(qx - pad, qy - pad, qr + 2 * pad, qr + 2 * pad, sc(16), kText);
        C.qrcode(url.c_str(), qx, qy, qr);
    };
    const int qrSide = landscape ? std::min(H - 2 * m - sc(150), W * 3 / 10) : W / 2;
    const int qrX = landscape ? W - m - pad - qrSide : (W - qrSide) / 2;
    if (landscape) drawQr(qrX, m + sc(20) + pad, qrSide);

    C.setTextDatum(textdatum_t::top_left);
    useFont(C, kBig);
    C.setTextColor(kText);
    C.drawString(wr::L("Update", "Mise \xC3\xA0 jour"), m, m);
    int y = m + C.fontHeight() + sc(24);
    useFont(C, kSmall);
    C.setTextColor(kText2);
    C.drawString(wr::L("1. On the same Wi-Fi, scan the QR code or open:",
                       "1. Sur le m\xC3\xAAme Wi-Fi, scanne le QR code ou ouvre :"),
                 m, y);
    y += C.fontHeight() + sc(8);
    useFont(C, kBig);
    C.setTextColor(accent_);
    C.drawString(url.c_str(), m + sc(24), y);
    y += C.fontHeight() + sc(18);
    useFont(C, kSmall);
    C.setTextColor(kText2);
    C.drawString(wr::L("2. Enter this code, then choose the .bin file:", "2. Saisis ce code, puis choisis le fichier .bin :"), m,
                 y);
    y += C.fontHeight() + sc(8);
    // Code en gros, chiffres espacés
    useFont(C, kBig);
    std::string spaced;
    for (const char* c = code.c_str(); *c; ++c) {
        if (c != code.c_str()) spaced += ' ';
        spaced += *c;
    }
    const int cw = (int)C.textWidth(spaced.c_str()) + sc(48), ch = C.fontHeight() + sc(20);
    C.fillRoundRect(m + sc(24), y, cw, ch, sc(14), kCard);
    C.setTextColor(kText);
    C.setTextDatum(textdatum_t::middle_center);
    C.drawString(spaced.c_str(), m + sc(24) + cw / 2, y + ch / 2 + 2);
    y += ch + sc(30);

    // Progression ou état
    useFont(C, kSmall);
    C.setTextDatum(textdatum_t::top_left);
    if (percent >= 0) {
        const int pw = landscape ? qrX - pad - sc(30) - m : W - 2 * m, ph = sc(14);
        C.fillRoundRect(m, y, pw, ph, ph / 2, kTrack);
        C.fillRoundRect(m, y, std::max(ph, pw * std::min(100, percent) / 100), ph, ph / 2, accent_);
        y += ph + sc(12);
    }
    if (status.length()) {
        C.setTextColor(kText);
        C.drawString(status.c_str(), m, y);
        y += C.fontHeight();
    }
    if (!landscape) {
        // Entre les textes du haut et les lignes du bas, au plus la moitié de la largeur, centré dans la place
        const int top = y + sc(16) + pad, bottom = linesTop - sc(16) - pad;
        const int qr = std::min(qrSide, bottom - top);
        if (qr >= sc(80)) drawQr((W - qr) / 2, top + (bottom - top - qr) / 2, qr);
    }

    // Boutons Annuler et (version trouvée sur GitHub) Installer, en bas à droite
    const wr::Rect cancelRect = wr::Rect{W - m - bw, rowY, bw, bh};
    C.fillRoundRect(cancelRect.x, cancelRect.y, bw, bh, bh / 2, kCard);
    C.setTextDatum(textdatum_t::middle_center);
    C.setTextColor(kText);
    C.drawString(wr::L("Cancel", "Annuler"), cancelRect.x + bw / 2, cancelRect.y + bh / 2 + 1);
    wr::Rect installRect{};
    if (github.state == GithubOffer::Available) {
        const char* label = wr::L("Install", "Installer");
        const int iw = std::max(bw, (int)C.textWidth(label) + sc(48));
        installRect = wr::Rect{cancelRect.x - sc(16) - iw, rowY, iw, bh};
        C.fillRoundRect(installRect.x, installRect.y, iw, bh, bh / 2, accent_);
        C.setTextColor(kBg);
        C.drawString(label, installRect.x + iw / 2, installRect.y + bh / 2 + 1);
    }
    const int textW = std::max(sc(40), (landscape ? (installRect.w ? installRect.x : cancelRect.x) - sc(16) : W - m) - m);
    auto measure = [&](const std::string& t) { return (int)C.textWidth(t.c_str()); };
    auto line = [&](const String& longText, const String& shortText, int bottom, uint32_t color) {
        const String& t = (int)C.textWidth(longText.c_str()) <= textW ? longText : shortText;
        C.setTextColor(color);
        C.drawString(wr::wrapText(t.c_str(), textW, 1, measure)[0].c_str(), m, bottom);
    };
    C.setTextDatum(textdatum_t::bottom_left);
    line(verLong, verShort, linesBottom, kText2);
    if (ghLong.length())
        line(ghLong, ghShort, linesBottom - lineH, github.state == GithubOffer::Available ? kText : kText2);
    targets_.add(wr::Act::UpdateCancel, 0, cancelRect, wr::kTargetDefault);
    if (installRect.w) targets_.add(wr::Act::UpdateInstall, 0, installRect);
    present();
}


void Ui::showInfo(const char* title, const String& body, const char* footer) {
    beginScreen(View::Other);
    auto& C = canvas_;
    auto measure = [&](const std::string& s) { return (int)C.textWidth(s.c_str()); };
    accent_ = kAccent;
    background();
    const int m = sc(40), w = C.width() - 2 * m;
    useFont(C, kBig);
    C.setTextDatum(textdatum_t::top_left);
    C.setTextColor(kText);
    C.drawString(title, m, m);
    useFont(C, kSmall);
    int y = m + C.fontHeight() + sc(60);
    for (auto& l : wr::wrapText(body.c_str(), w, 12, measure)) {
        C.drawString(l.c_str(), m, y);
        y += C.fontHeight() + sc(8);
    }
    if (footer) {
        C.setTextColor(kText2);
        C.setTextDatum(textdatum_t::bottom_left);
        C.drawString(footer, m, C.height() - m);
    }
    present();
}

void Ui::showPortal(const String& apName, const String& apPass, const String& url, const String& reason) {
    beginScreen(View::Other);
    auto& C = canvas_;
    auto measure = [&](const std::string& s) { return (int)C.textWidth(s.c_str()); };
    accent_ = kAccent;
    background();
    const int m = sc(32);
    const bool landscape = C.width() > C.height();
    const int qr = landscape ? C.height() - 2 * m - sc(40) : C.width() - 2 * m - sc(80);

    // QR code pour rejoindre le réseau de configuration avec un téléphone :
    // modules noirs sur carte blanche, lisibles par tous les appareils photo
    String wifiQr = "WIFI:T:WPA;S:" + apName + ";P:" + apPass + ";;";
    int qx = landscape ? C.width() - m - qr : (C.width() - qr) / 2;
    int qy = landscape ? (C.height() - qr) / 2 : C.height() - m - qr;
    const int pad = sc(16);
    C.fillRoundRect(qx - pad, qy - pad, qr + 2 * pad, qr + 2 * pad, sc(16), kText);
    C.qrcode(wifiQr.c_str(), qx, qy, qr);

    const int textW = landscape ? qx - pad - 2 * m : C.width() - 2 * m;
    int y = m;
    C.setTextDatum(textdatum_t::top_left);
    useFont(C, kBig);
    C.setTextColor(kText);
    C.drawString(wr::L("Setup", "Configuration"), m, y);
    y += C.fontHeight() + sc(12);

    // Paragraphe avec retrait (sous le numéro d'étape)
    const int indent = sc(46);
    auto para = [&](const String& s, const uint8_t* font, uint32_t color, int x) {
        useFont(C, font);
        C.setTextColor(color);
        const int lh = C.fontHeight() + sc(6);
        for (auto& l : wr::wrapText(s.c_str(), textW - (x - m), 3, measure)) {
            C.drawString(l.c_str(), x, y);
            y += lh;
        }
    };
    // Numéro d'étape dans une pastille de la couleur d'accent
    auto step = [&](int n) {
        const int rad = sc(15);
        C.fillCircle(m + rad, y + rad + sc(2), rad, accent_);
        useFont(C, kSmall);
        C.setTextDatum(textdatum_t::middle_center);
        C.setTextColor(kBg);
        C.drawString(String(n).c_str(), m + rad, y + rad + sc(3));
        C.setTextDatum(textdatum_t::top_left);
    };

    if (reason.length()) para(reason, kSmall, kText2, m);
    y += sc(14);
    step(1);
    para(wr::L("Scan the QR code with your phone, or join the Wi-Fi:",
               "Scanne le QR code avec ton téléphone, ou rejoins le Wi-Fi :"),
         kSmall, kText, m + indent);
    para(apName, kMid, kText, m + indent);
    para(String(wr::L("password: ", "mot de passe : ")) + apPass, kMid, kText, m + indent);
    y += sc(14);
    step(2);
    para(String(wr::L("If the page does not open, go to ", "Si la page ne s'ouvre pas, va sur ")) + url, kSmall, kText, m + indent);
    y += sc(14);
    step(3);
    para(wr::L("Choose your Wi-Fi and type its password: the Tab5 finds your WiiM by itself.",
               "Choisis ton Wi-Fi et tape son mot de passe : le Tab5 trouve ton WiiM tout seul."),
         kSmall, kText,
         m + indent);
    present();
}
