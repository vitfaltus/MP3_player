#ifndef FIRMWARE_INCLUDE_SONGPLAYER_HPP
#define FIRMWARE_INCLUDE_SONGPLAYER_HPP

#include "audio_settings.hpp"
#include "song.hpp"

#include <SD.h>

#include "config.hpp"

class C_SongPlayer
{
    static constexpr char mp3[] = ".mp3";

    char* RootPath;

    Song* RootSong;

    Song* CurrentSong;

    char currentSongName[config::SizeConstraints::maxStringLength];
    char currentArtistName[config::SizeConstraints::maxStringLength];
    bool songDataRefreshed = false;

    bool Paused;

    static char* addDirSlash(const char* s);
    static bool isMP3File(const char* s);

    void trimFileExtension(char* string) const ;

    void createSequentialPlaylist(const char* path);

public:
    explicit C_SongPlayer(const char* path);
    ~C_SongPlayer();

    void addSong(const char* path);
    void play(const C_AudioSettings* audio);
    void stop();
    [[nodiscard]] bool isPaused() const;
    bool playerLoop(const C_AudioSettings* audio);
    void playNextSong(const C_AudioSettings* audio);
    void playPreviousSong(const C_AudioSettings* audio);
    void createPlaylist(File& current_dir);

    void rollToSong(const char* song_path);

    // false -> data in names invalid
    bool getThreeSongNames(unsigned song_start_position, std::array<char*, 3>& DisplaySongArr) const;

    void parseCurrentSongPath(char songName[config::SizeConstraints::maxStringLength], char artistName[config::SizeConstraints::maxStringLength]) const;

    [[nodiscard]] char* getSongPath() const;

    char* getCurrentSongName() ;

    char* getCurrentSongArtist();

};


#endif
