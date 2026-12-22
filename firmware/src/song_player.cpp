#include "song_player.hpp"
#include <SD.h>
#include "audio_settings.hpp"

char* C_SongPlayer::addDirSlash(const char* s)
{
    const size_t len = strlen(s);

    const auto out = static_cast<char*>(malloc(len + 2));
    if (!out)
    {
        Serial.println("Path name not allocated");
        return nullptr;
    }

    out[0] = '/';
    memcpy(out + 1, s, len + 1);

    return out;
}
bool C_SongPlayer::isMP3File(const char* s)
{

    if (strlen(s) <= strlen(mp3))
    {
        return false;
    }

    // move the pointer to the end of the string
    const char* current_char = s;
    while (*current_char != '\0')
    {
        current_char++;
    }



    for (int i = strlen(mp3)-1; i >= 0 ; i--)
    {
        current_char--;
        if (mp3[i] != *current_char)
        {
            return false;
        }
    }
    return true;


}


void C_SongPlayer::trimFileExtension(char* string) const
{
    size_t len = strnlen(string, config::SizeConstraints::maxStringLength);

    if (len < 4) return;

    if (strncmp(&(string[len-5]),mp3,strlen(mp3)) != 0) return;

    string[len-5] = '\0';

}

void C_SongPlayer::createSequentialPlaylist(const char* path)
{
    RootPath = strdup(path);
    File root_path_file = SD.open(path);
    createPlaylist(root_path_file);
    RootSong = CurrentSong;
}

C_SongPlayer::C_SongPlayer(const char* path)
{
    CurrentSong = nullptr;
    RootPath = nullptr;
    RootSong = nullptr;
    this->createSequentialPlaylist(path);
    Paused = true;
}

C_SongPlayer::~C_SongPlayer()
{
    if (!CurrentSong)
    {
        return;
    }
    while (CurrentSong->getPreviousSong())
    {
        CurrentSong = CurrentSong->getNextSong();
    }
    Song* next_song = CurrentSong->getNextSong();
    while (CurrentSong)
    {
        CurrentSong->~Song();
        CurrentSong = next_song;
        next_song = CurrentSong->getNextSong();
    }
}

void C_SongPlayer::addSong(const char* path)
{
    const char* slash_name = addDirSlash(path);
    if (!slash_name)
    {
        return;
    }

    Song* new_song = new Song(slash_name);

    if (CurrentSong == nullptr)
    {
        CurrentSong = new_song;
    }

    else
    {

        Song* tmp = CurrentSong;

        while (tmp->getNextSong() != nullptr)
        {
            tmp = tmp->getNextSong();
        }

        tmp->setNextSong(new_song);
        new_song->setPreviousSong(tmp);
    }
}

void C_SongPlayer::play(const C_AudioSettings* audio)
{
    Paused = false;
    CurrentSong->play(audio->getAudioOutput());
}

void C_SongPlayer::stop()
{
    CurrentSong->stop();
    Paused = true;
}

bool C_SongPlayer::isPaused() const { return Paused; }

bool C_SongPlayer::playerLoop(const C_AudioSettings* audio)
{
    if (!Paused)
    {
        if (!CurrentSong->isPlaying())
        {
            playNextSong(audio);
            return true;
        }
    }
    return false;
}

void C_SongPlayer::playNextSong(const C_AudioSettings* audio)
{

    CurrentSong->freeBuffer();

    if (Song* next_song = CurrentSong->getNextSong())
    {
        CurrentSong = next_song;
    }
    else
    {
        CurrentSong = RootSong;
    }

    if (!Paused)
    {
        CurrentSong->play(audio->getAudioOutput());
    }

    Serial.print("Now playing ");
    Serial.println(CurrentSong->getSongPath());
    parseCurrentSongPath(currentSongName, currentArtistName);
}

void C_SongPlayer::playPreviousSong(const C_AudioSettings* audio)
{

    if (Song* previous_song = CurrentSong->getPreviousSong())
    {

        CurrentSong->freeBuffer();

        CurrentSong = previous_song;
        if (!Paused)
        {
            CurrentSong->play(audio->getAudioOutput());
        }

        Serial.print("Now playing ");
        Serial.println(CurrentSong->getSongPath());
        parseCurrentSongPath(currentSongName, currentArtistName);
    }
    else
    {
        Serial.println("No previous song");
    }
}

void C_SongPlayer::createPlaylist(File& current_dir)
{
    while (true)
    {
        File entry = current_dir.openNextFile();
        if (!entry)
        {
            break;
        }
        if (!entry.isDirectory() && isMP3File(entry.name()))
        {
            this->addSong(entry.name());
        }
    }
}

void C_SongPlayer::rollToSong(const char* song_path)
{
    if (!song_path)
    {
        Serial.println("No song path");
        return;
    }
    CurrentSong = RootSong;
    while (strcmp(CurrentSong->getSongPath(), song_path) != 0 &&  CurrentSong->getNextSong() != nullptr)
    {
        CurrentSong = CurrentSong->getNextSong();
    }
} 

bool C_SongPlayer::getThreeSongNames(unsigned song_start_position,std::array<char*, 3>& DisplaySongArr) const
{
    if (RootSong == nullptr){return false;}

    if (song_start_position == 0){song_start_position = 1;}

    unsigned counter = 1;

    Song* current_song = RootSong;
    if (current_song->getNextSong() == nullptr){return false;}
    current_song = current_song->getNextSong();

    while (counter < song_start_position-1 && current_song->getNextSong() != nullptr)
    {
        current_song = current_song->getNextSong();
        counter++;
    }

    if (current_song->getPreviousSong() == nullptr) { return false;}
    DisplaySongArr[0] = current_song->getPreviousSong()->getSongPath();

    DisplaySongArr[1] = current_song->getSongPath();

    if (current_song->getNextSong() == nullptr) { return false;}
    DisplaySongArr[2] = current_song->getNextSong()->getSongPath();

    return true;
}

void C_SongPlayer::parseCurrentSongPath( char songName[config::SizeConstraints::maxStringLength],
    char artistName[config::SizeConstraints::maxStringLength]) const
{

    const char* songPath = CurrentSong->getSongPath();
    if (!songPath) return;

    uint16_t pathCounter = 0;
    uint8_t nameCounter = 0;
    uint8_t artistCounter = 0;

    bool artistNameParsed = false;


    if (songPath[pathCounter] == '/') pathCounter++;


    while (songPath[pathCounter] != '\0')
    {
        if (artistNameParsed)
        {
            if (nameCounter >= config::SizeConstraints::maxStringLength-1)
            {
                songName[config::SizeConstraints::maxStringLength-1] = '\0';
                return;
            }
            songName[nameCounter] = songPath[pathCounter];
            nameCounter++;
        }

        else if (songPath[pathCounter] == '-')
        {
            artistNameParsed = true;
        }
        else
        {
            if (artistCounter >= config::SizeConstraints::maxStringLength-1)
            {
                artistName[config::SizeConstraints::maxStringLength-1] = '\0';
                songName[0] = '\0';
                return;
            }
            artistName[artistCounter] = songPath[pathCounter];
            artistCounter++;
        }
        pathCounter++;
    }

    songName[nameCounter < config::SizeConstraints::maxStringLength - 1 ?
        ++nameCounter : nameCounter] = '\0';

    if (artistCounter > config::SizeConstraints::maxStringLength -1)
    {
        artistCounter = config::SizeConstraints::maxStringLength -1;
    }

    artistName[artistCounter < config::SizeConstraints::maxStringLength -1 ?
        ++artistCounter : artistCounter] = '\0';

    if (nameCounter == 1)
    {
        strncpy(songName, artistName, artistCounter);
        songName[config::SizeConstraints::maxStringLength - 1] = '\0';
        artistName[0] = '\0';
    }

    trimFileExtension(songName);


}

char* C_SongPlayer::getSongPath() const
{
    return CurrentSong->getSongPath();
}

char* C_SongPlayer::getCurrentSongName()
{
    if (!songDataRefreshed) {
        songDataRefreshed = true;
        parseCurrentSongPath(currentSongName, currentArtistName);
    }

    return currentSongName;

}

char* C_SongPlayer::getCurrentSongArtist()
{
    if (!songDataRefreshed) {
        songDataRefreshed = true;
        parseCurrentSongPath(currentSongName, currentArtistName);
    }
    return currentArtistName;
}


