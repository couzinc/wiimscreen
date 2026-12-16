#include "qobuz.h"

#include "core.h"
#include "upnp.h"

#include <cctype>
#include <cstdlib>

namespace wr {

namespace {

bool headerSafe(const std::string& v) {
    if (v.empty() || v.size() > 512) return false;
    for (unsigned char c : v)
        if (c <= 0x20 || c >= 0x7f) return false;
    return true;
}

}  // namespace

std::vector<QobuzTrack> parseQobuzTracks(const std::string& json) {
    std::vector<QobuzTrack> out;
    for (const std::string& it : jsonArray(jsonTop(jsonTop(json, "tracks"), "items"))) {
        QobuzTrack t;
        t.id = jsonText(jsonTop(it, "id"));
        t.title = jsonText(jsonTop(it, "title"));
        const std::string version = jsonText(jsonTop(it, "version"));
        if (!version.empty()) t.title += " (" + version + ")";
        t.artist = jsonText(jsonTop(jsonTop(it, "performer"), "name"));
        const std::string album = jsonTop(it, "album");
        t.albumId = jsonText(jsonTop(album, "id"));
        t.album = jsonText(jsonTop(album, "title"));
        if (t.artist.empty()) t.artist = jsonText(jsonTop(jsonTop(album, "artist"), "name"));
        t.image = jsonText(jsonTop(jsonTop(album, "image"), "small"));
        if (!t.id.empty() && !t.title.empty()) out.push_back(t);
        if (out.size() >= 100) break;
    }
    return out;
}

std::vector<QobuzAlbum> parseQobuzAlbums(const std::string& json) {
    std::vector<QobuzAlbum> out;
    for (const std::string& it : jsonArray(jsonTop(jsonTop(json, "albums"), "items"))) {
        QobuzAlbum a;
        a.id = jsonText(jsonTop(it, "id"));
        a.title = jsonText(jsonTop(it, "title"));
        a.artist = jsonText(jsonTop(jsonTop(it, "artist"), "name"));
        const std::string img = jsonTop(it, "image");
        a.image = jsonText(jsonTop(img, "small"));
        if (a.image.empty()) a.image = jsonText(jsonTop(img, "thumbnail"));
        a.tracks = std::atoi(jsonText(jsonTop(it, "tracks_count")).c_str());
        if (!a.id.empty() && !a.title.empty()) out.push_back(a);
        if (out.size() >= 100) break;
    }
    return out;
}

bool parseQobuzAccess(const std::string& json, QobuzAccess& out) {
    QobuzAccess a;
    a.appId = jsonText(jsonTop(json, "clientId"));
    a.token = jsonText(jsonTop(json, "accessToken"));
    a.user = jsonText(jsonTop(json, "userName"));
    if (!headerSafe(a.appId) || !headerSafe(a.token)) return false;
    out = a;
    return true;
}

std::string qobuzQueueModel(const std::string& user) {
    if (user.empty()) return "";
    return "<?xml version=\"1.0\"?><PlayList><ListName>Qobuz</ListName><ListInfo><SourceName>Qobuz</SourceName>"
           "<SearchUrl></SearchUrl><Login_username>" +
           xmlEscape(user) +
           "</Login_username><MarkSearch>0</MarkSearch><TrackNumber>0</TrackNumber><TotalNumber>0</TotalNumber>"
           "<Quality>0</Quality><UpdateTime>0</UpdateTime><LastPlayIndex>1</LastPlayIndex><UserId>0</UserId>"
           "<StationBackup>0</StationBackup></ListInfo><Tracks></Tracks></PlayList>";
}

std::string qobuzAlbumUrl(const std::string& albumId) {
    return "https://www.qobuz.com/api.json/0.2/album/get?album_id=" + urlQueryEncode(albumId) + "&offset=0&limit=50";
}

std::string qobuzAlbumKey(const std::string& albumId) {
    QueueInfo q;
    q.searchUrl = qobuzAlbumUrl(albumId);
    return queueKey(q);
}

// Champ d'une ligne du fichier : tabulations et retours à la ligne remplacés par des espaces (séparateurs du format)
static std::string savedField(const std::string& s) {
    std::string o = s;
    for (char& c : o)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return o;
}

static const char* const kSavedTracksHeader = "tracks\t1";

std::string savedTracksToText(const std::vector<QueueTrack>& tracks) {
    std::string out = std::string(kSavedTracksHeader) + "\n";
    size_t n = 0;
    for (const QueueTrack& t : tracks) {
        if (n >= kSavedTracksMax) break;
        if (savedField(t.title).find_first_not_of(' ') == std::string::npos) continue;  // sans titre : pas jouable
        out += savedField(t.title) + "\t" + savedField(t.artist) + "\t" + savedField(t.album) + "\t" + savedField(t.art) +
               "\t" + savedField(t.albumId) + "\n";
        ++n;
    }
    return out;
}

bool savedTracksFromText(const std::string& text, std::vector<QueueTrack>& out) {
    out.clear();
    bool header = false;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        start = end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!header) {
            if (line != kSavedTracksHeader) return false;  // autre format (ou fichier abîmé) : rien de gardé
            header = true;
            continue;
        }
        std::vector<std::string> f;
        size_t a = 0;
        for (;;) {
            const size_t tab = line.find('\t', a);
            f.push_back(line.substr(a, tab == std::string::npos ? std::string::npos : tab - a));
            if (tab == std::string::npos) break;
            a = tab + 1;
        }
        if (f.size() != 5 || f[0].find_first_not_of(' ') == std::string::npos) continue;  // ligne abîmée
        if (out.size() >= kSavedTracksMax) break;
        QueueTrack t;
        t.title = f[0];
        t.artist = f[1];
        t.album = f[2];
        t.art = f[3];
        t.albumId = f[4];
        out.push_back(std::move(t));
    }
    return header;
}

}  // namespace wr
