#pragma once

// Decisions of the app that need no hardware or network, taken out of src/ so they are unit-tested
// (test/test_core). Each one used to be written inline in main.cpp or wiim_worker.cpp.

#include <cstddef>
#include <cstdint>
#include <string>

#include "core.h"
#include "upnp.h"

namespace wr {

// What a command waits for before its "waiting" ring stops (main loop)
enum class Awaited { None, Track, Playing, Music };
// True if this WiiM report confirms the pending command. An empty title (getMetaInfo missed this time) never counts
// as a new track.
//   Track: another title, or the same one back near the start (it was far in: previous = restart)
//   Playing: the play/pause state wanted
//   Music: something new plays (preset, favorite, result), loading finished
bool pendingConfirmed(Awaited what, const PlayerStatus& now, const std::string& titleBefore, uint32_t posBeforeMs,
                      bool wantPlaying);

// After a search done through a WiiM queue (the WiiM starts every queue it creates): what to do with the music.
enum class RestoreAction {
    Nothing,          // nothing changed
    StopSearchQueue,  // nothing played before, the WiiM stays paused on the search queue: stop it
    PutBack,          // put the previous queue back, same track and position (also when the search stopped it)
    PutBackPaused,    // a track was paused in a known queue: put it back (same track, position), paused
    Pause,            // something played outside a queue (AirPlay, Spotify…): pause what the search started
    Stop,             // nothing played before: stop what the search started
};
struct PlaybackBefore {
    bool playing = false;
    std::string title;
    uint32_t posMs = 0;
    bool inQueue = false;  // its queue and its place in it are known (can be put back)
};
RestoreAction restoreAction(const PlaybackBefore& before, const PlayerStatus& now);

// Loop mode ("loop" of getPlayerStatus, "setPlayerCmd:loopmode:n") with the same repeat but no shuffle, or -1 if
// shuffle is already off. 0 repeat all, 1 repeat one, 2 shuffle + repeat all, 3 shuffle, 4 no repeat, 5 shuffle +
// repeat one. A search through a WiiM queue turns shuffle off for its duration: else the WiiM shuffles the results.
int loopWithoutShuffle(int loop);
// The other way: same repeat with shuffle (0 → 2, 4 → 3, 1 → 5), or -1 if shuffle is already on (2, 3, 5). An
// unknown mode (-1 or another value) gives 3, shuffle without repeat ("Shuffle" of a favorites list).
int loopWithShuffle(int loop);

// Search through a WiiM queue: try the next way to write the query? `found`: the queue got tracks; `relevant`: they
// share a word with the query; `empties`: queues that stayed empty so far (this one included). An empty queue means no
// match or a WiiM that loads nothing: only a query of several words gets one more try (other spelling of the spaces).
bool searchTryNext(bool found, bool relevant, int empties, bool severalWords);

// What a search through a WiiM queue changed on the WiiM (sound muted, shuffle turned off), kept in storage while it
// runs: if the remote restarts in the middle, the next start puts it back. `loop` is the mode to set again, -1: none.
struct SearchUndo {
    bool unmute = false;
    int loop = -1;
};
std::string searchUndoText(const SearchUndo& u);
bool parseSearchUndo(const std::string& text, SearchUndo& out);  // false: nothing to undo (empty, unreadable)

// A queue filled by the WiiM (search, favorites, album) grows step by step (1-2 tracks after 1 s, 7 after 6 s):
// it is complete when a non-zero count has not changed for kQueueQuietMs and at least 3 s have passed. With
// `enough` > 0, it is also done as soon as it holds that many tracks (a search: the WiiM goes on adding pages up to
// 1000 tracks, the first ones are what a person looks at).
constexpr uint32_t kQueueQuietMs = 2000;
constexpr int kSearchEnough = 20;  // tracks read and shown for a Qobuz search through a WiiM queue
class QueueStability {
public:
    explicit QueueStability(int enough = 0) : enough_(enough) {}
    bool feed(int tracks, uint32_t elapsedMs);  // true when stable, or enough

private:
    int enough_;
    int last_ = -1;
    uint32_t changedAt_ = 0;
};

// 1-based place of `title` in the queue (as PlayQueueWithIndex counts), 0 if absent. loose: compare with
// normalizeText (case, accents, punctuation).
int queueIndexOf(const QueueInfo& q, const std::string& title, bool loose);

// Library, Qobuz filter: read the favorite tracks again by itself? Without direct access they are read through a
// queue that the WiiM starts at once: the music stops a moment, and music outside a queue (Spotify, AirPlay, a radio…)
// cannot be put back. So never while the WiiM plays (or loads), nor offline: the saved list stays shown and the person
// touches Update. Otherwise when no list is saved yet, on the first look since the start (`readSinceStart` false), or
// when the last read is kFavTracksStaleMs old.
constexpr uint32_t kFavTracksStaleMs = 10UL * 60 * 1000;
bool autoReadFavTracks(bool online, bool playing, bool saved, bool readSinceStart, uint32_t sinceReadMs);

// Heart: which queue of the WiiM to save. One candidate per queue read, in the order the WiiM lists them.
struct QueueCandidate {
    std::string name;         // its ListName (else the name it was read under)
    bool current = false;     // read as "CurrentQueue": what the WiiM plays now
    bool usable = false;      // read, with tracks or a SearchUrl
    bool holdsTrack = false;  // the track that plays is in it (whole queue, past the first kQueueItems titles)
};
// Queues that the remote makes for itself to read a list: search queues ("wiimscreen-recherche…") and the queue that
// reads the Qobuz favorite tracks ("Favoris Qobuz"). They stay on the WiiM after the music is put back: saving one
// gave a favorite that played something else (a 1000-track search).
bool ownQueue(const std::string& name);
// The current queue if it holds the track; else the first queue that holds it; else the current queue (radio, a
// track missing from the list it plays from…). Never a search queue; "Favoris Qobuz" only when it is the current
// queue (the person plays it). -1: none (nothing to save).
int favoriteQueueChoice(const std::vector<QueueCandidate>& queues);

// Text heard by the speech-to-text service, ready for the search field: quotes and final punctuation removed,
// at most maxLen bytes (cut on a UTF-8 character boundary).
std::string cleanTranscript(const std::string& text, size_t maxLen = 60);

}  // namespace wr
