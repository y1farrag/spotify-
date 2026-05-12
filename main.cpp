#include <iostream>
#include <string>
#include <fstream>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <vector>

using namespace std;

// ================== BASIC CONSTANTS ==================

const int MAX_SONGS = 100;
const int MAX_PLAYLISTS = 10;

// ================== SONG STRUCT AND LIBRARY (ARRAY) ==================

struct Song
{
    int id;        // Song ID (1..songCount)
    string title;  // Song name
    string artist; // Artist name
    int playCount; // How many times the song was played
};

Song songs[MAX_SONGS];
int songCount = 0;

// ================== PLAYLIST (CIRCULAR DOUBLY LINKED LIST) ==================

struct PlaylistNode
{
    int songId; // Song ID in songs[] array
    PlaylistNode *next;
    PlaylistNode *prev;
};

struct Playlist
{
    string name;
    PlaylistNode *head; // NULL if empty
};

Playlist playlists[MAX_PLAYLISTS];
int playlistCount = 0;

// ================== STACK FOR SEARCH HISTORY ==================

struct SearchNode
{
    string keyword; // Search text
    SearchNode *next;
};

struct SearchStack
{
    SearchNode *top;
};

SearchStack searchHistory = {NULL};

// ================== QUEUE FOR RECENTLY PLAYED SONGS ==================

struct PlayedNode
{
    int songId;
    PlayedNode *next;
};

struct PlayedQueue
{
    PlayedNode *front;
    PlayedNode *rear;
};

PlayedQueue recentlyPlayed = {NULL, NULL};

// ================== BINARY TREE FOR SHUFFLE TRAVERSALS ==================

struct TreeNode
{
    int songId;
    TreeNode *left;
    TreeNode *right;
};

// ================== OTHER GLOBALS ==================

int lastPlayedSongId = -1; // -1 means nothing played yet

// ================== UTILITY FUNCTIONS ==================

void swapInt(int &a, int &b)
{
    int temp = a;
    a = b;
    b = temp;
}

// Forward declarations for additional features
bool login();
void delete_file();
void play();

// Find or create default songs if file not found
void initDefaultSongs()
{
    songCount = 0;

    songs[songCount].id = songCount + 1;
    songs[songCount].title = "Blinding Lights";
    songs[songCount].artist = "The Weeknd";
    songs[songCount].playCount = 0;
    songCount++;

    songs[songCount].id = songCount + 1;
    songs[songCount].title = "Shape of You";
    songs[songCount].artist = "Ed Sheeran";
    songs[songCount].playCount = 0;
    songCount++;

    songs[songCount].id = songCount + 1;
    songs[songCount].title = "Levitating";
    songs[songCount].artist = "Dua Lipa";
    songs[songCount].playCount = 0;
    songCount++;

    songs[songCount].id = songCount + 1;
    songs[songCount].title = "Faded";
    songs[songCount].artist = "Alan Walker";
    songs[songCount].playCount = 0;
    songCount++;

    songs[songCount].id = songCount + 1;
    songs[songCount].title = "Believer";
    songs[songCount].artist = "Imagine Dragons";
    songs[songCount].playCount = 0;
    songCount++;
}

// Try to load songs from MUSIC folder first, then from musics.txt (Bonus). Format per line: Title,Artist
void initSongsFromMusicFolder()
{
    namespace fs = std::filesystem;

    songCount = 0;

    try
    {
        fs::path musicDir("MUSIC");
        if (!fs::exists(musicDir) || !fs::is_directory(musicDir))
        {
            return;
        }

        for (const auto &entry : fs::directory_iterator(musicDir))
        {
            if (!entry.is_regular_file())
                continue;

            std::string filename = entry.path().filename().string();
            if (filename.size() < 5)
                continue;

            // Check extension .mp3/.MP3 or .mp4/.MP4
            std::string ext = filename.substr(filename.size() - 4);
            for (size_t i = 0; i < ext.size(); ++i)
                ext[i] = tolower(static_cast<unsigned char>(ext[i]));

            if (ext != ".mp3" && ext != ".mp4")
                continue;

            // Base name without extension, expected format: Artist - SongTitle
            std::string base = filename.substr(0, filename.size() - 4);

            std::string artist;
            std::string title;

            size_t dashPos = base.find('-');
            if (dashPos == std::string::npos)
            {
                // No dash: treat whole base as title only
                title = base;
                artist = "";
            }
            else
            {
                artist = base.substr(0, dashPos);
                title = base.substr(dashPos + 1);

                // Trim spaces around artist and title
                auto trim = [](std::string &s) {
                    size_t start = 0;
                    while (start < s.size() && isspace(static_cast<unsigned char>(s[start])))
                        ++start;
                    size_t end = s.size();
                    while (end > start && isspace(static_cast<unsigned char>(s[end - 1])))
                        --end;
                    s = s.substr(start, end - start);
                };

                trim(artist);
                trim(title);
            }

            if (songCount >= MAX_SONGS)
                break;

            songs[songCount].id = songCount + 1;
            songs[songCount].title = title;
            songs[songCount].artist = artist;
            songs[songCount].playCount = 0;
            ++songCount;
        }
    }
    catch (...)
    {
        songCount = 0;
    }
}

// Try to load from musics.txt (Bonus). Format per line: Title,Artist
void initSongsFromFile()
{
    // First try to build the library from actual MP3 files in MUSIC folder
    initSongsFromMusicFolder();
    if (songCount > 0)
    {
        return;
    }

    ifstream fin("musics.txt");
    if (!fin)
    {
        initDefaultSongs();
        return;
    }

    songCount = 0;
    string line;
    while (getline(fin, line) && songCount < MAX_SONGS)
    {
        if (line.size() == 0)
            continue;

        size_t commaPos = line.find(',');
        if (commaPos == string::npos)
        {
            continue; // bad line, skip
        }

        string title = line.substr(0, commaPos);
        string artist = line.substr(commaPos + 1);

        songs[songCount].id = songCount + 1;
        songs[songCount].title = title;
        songs[songCount].artist = artist;
        songs[songCount].playCount = 0;
        songCount++;
    }
    fin.close();

    if (songCount == 0)
    {
        initDefaultSongs();
    }
}

void printAllSongs()
{
    cout << "\n===== All Available Songs =====\n";
    for (int i = 0; i < songCount; ++i)
    {
        cout << songs[i].id << ". " << songs[i].title << " - " << songs[i].artist
             << " (Plays: " << songs[i].playCount << ")" << endl;
    }
    cout << "================================\n";
}

// ================== STACK FUNCTIONS (SEARCH HISTORY) ==================

void pushSearchHistory(const string &text)
{
    SearchNode *node = new SearchNode;
    node->keyword = text;
    node->next = searchHistory.top;
    searchHistory.top = node;
}

void printSearchHistory()
{
    if (searchHistory.top == NULL)
    {
        cout << "\nNo search history yet.\n";
        return;
    }

    cout << "\n===== Search History (Recent to Oldest) =====\n";
    SearchNode *curr = searchHistory.top;
    int index = 1;
    while (curr != NULL)
    {
        cout << index << ". " << curr->keyword << endl;
        curr = curr->next;
        index++;
    }
    cout << "==========================================\n";
}

// ================== QUEUE FUNCTIONS (RECENTLY PLAYED) ==================

void enqueuePlayed(int songId)
{
    PlayedNode *node = new PlayedNode;
    node->songId = songId;
    node->next = NULL;

    if (recentlyPlayed.front == NULL)
    {
        recentlyPlayed.front = node;
        recentlyPlayed.rear = node;
    }
    else
    {
        recentlyPlayed.rear->next = node;
        recentlyPlayed.rear = node;
    }
}

void printFromLast(PlayedNode *node)
{
    if (node == NULL)
        return;
    printFromLast(node->next);

    Song &s = songs[node->songId - 1];
    cout << s.title << " - " << s.artist << " (Plays: " << s.playCount << ")" << endl;
}

void printRecentlyPlayed()
{
    if (recentlyPlayed.front == NULL)
    {
        cout << "\nNo songs played yet.\n";
        return;
    }

    cout << "\n===== Recently Played Songs (Most recent first) =====\n";
    printFromLast(recentlyPlayed.front);
    cout << "===================================================\n";
}

// ================== PLAY SONG FUNCTION ==================

void playSong(int songId)
{
    if (songId < 1 || songId > songCount)
    {
        cout << "Invalid song ID.\n";
        return;
    }

    Song &s = songs[songId - 1];
    cout << "\nNow playing: " << s.title << " - " << s.artist << endl;

    // Attempt to open the corresponding MP3 file from the MUSIC folder
    // Expected filename pattern: MUSIC\\<Artist> - <Title>.mp3 when artist is known,
    // otherwise MUSIC\\<Title>.mp3
    std::string baseName;
    if (!s.artist.empty())
    {
        baseName = s.artist + " - " + s.title;
    }
    else
    {
        baseName = s.title;
    }

    // Try .mp3 first, then fall back to .mp4 if .mp3 does not exist
    string pathMp3 = "MUSIC\\" + baseName + ".mp3";
    string pathMp4 = "MUSIC\\" + baseName + ".mp4";

    string pathToOpen;
    if (std::filesystem::exists(pathMp3))
    {
        pathToOpen = pathMp3;
    }
    else if (std::filesystem::exists(pathMp4))
    {
        pathToOpen = pathMp4;
    }
    else
    {
        pathToOpen = pathMp3; // default to .mp3 even if missing, to preserve old behavior
    }

    string cmd = "start \"\" \"" + pathToOpen + "\"";
    system(cmd.c_str());

    s.playCount++;
    lastPlayedSongId = songId;
    enqueuePlayed(songId);
}

// ================== PLAYLIST FUNCTIONS (CIRCULAR DOUBLY LINKED LIST) ==================

Playlist *findPlaylistByName(const string &name)
{
    for (int i = 0; i < playlistCount; ++i)
    {
        if (playlists[i].name == name)
        {
            return &playlists[i];
        }
    }
    return NULL;
}

void createPlaylist()
{
    if (playlistCount >= MAX_PLAYLISTS)
    {
        cout << "\nCannot create more playlists (limit reached).\n";
        return;
    }

    string name;
    cout << "\nEnter playlist name: ";
    getline(cin, name);

    if (name.size() == 0)
    {
        cout << "Playlist name cannot be empty.\n";
        return;
    }

    if (findPlaylistByName(name) != NULL)
    {
        cout << "Playlist with this name already exists.\n";
        return;
    }

    playlists[playlistCount].name = name;
    playlists[playlistCount].head = NULL;
    playlistCount++;

    cout << "Playlist '" << name << "' created successfully.\n";
}

void addSongToPlaylist(Playlist &pl, int songId)
{
    if (songId < 1 || songId > songCount)
    {
        cout << "Invalid song ID.\n";
        return;
    }

    PlaylistNode *node = new PlaylistNode;
    node->songId = songId;

    if (pl.head == NULL)
    {
        pl.head = node;
        node->next = node;
        node->prev = node;
    }
    else
    {
        PlaylistNode *last = pl.head->prev;
        last->next = node;
        node->prev = last;
        node->next = pl.head;
        pl.head->prev = node;
    }
}

int choosePlaylistIndex()
{
    if (playlistCount == 0)
    {
        cout << "\nNo playlists created yet.\n";
        return -1;
    }

    cout << "\n===== Playlists =====\n";
    for (int i = 0; i < playlistCount; ++i)
    {
        cout << (i + 1) << ". " << playlists[i].name << endl;
    }
    cout << "Choose playlist number: ";

    int choice;
    cin >> choice;
    cin.ignore();

    if (choice < 1 || choice > playlistCount)
    {
        cout << "Invalid playlist choice.\n";
        return -1;
    }

    return choice - 1;
}

void addSongsToPlaylistMenu()
{
    int idx = choosePlaylistIndex();
    if (idx == -1)
        return;

    Playlist &pl = playlists[idx];

    char ch = 'a';
    while (ch == 'a' || ch == 'A')
    {
        printAllSongs();
        cout << "Enter ID of song to add to playlist: ";
        int songId;
        cin >> songId;
        cin.ignore();

        if (songId < 1 || songId > songCount)
        {
            cout << "Invalid song ID.\n";
        }
        else
        {
            addSongToPlaylist(pl, songId);
            cout << "Song successfully added.\n";
        }

        cout << "Type 'a' to add another song, any other key to stop: ";
        cin >> ch;
        cin.ignore();
    }
}

void deleteSongFromPlaylistMenu()
{
    int idx = choosePlaylistIndex();
    if (idx == -1)
        return;

    Playlist &pl = playlists[idx];

    if (pl.head == NULL)
    {
        cout << "\nPlaylist is empty.\n";
        return;
    }

    cout << "Enter ID of song to delete from playlist: ";
    int songId;
    cin >> songId;
    cin.ignore();

    PlaylistNode *curr = pl.head;
    PlaylistNode *toDelete = NULL;

    do
    {
        if (curr->songId == songId)
        {
            toDelete = curr;
            break;
        }
        curr = curr->next;
    } while (curr != pl.head);

    if (toDelete == NULL)
    {
        cout << "Song doesn't exist.\n";
        return;
    }

    if (toDelete->next == toDelete)
    {
        pl.head = NULL;
    }
    else
    {
        if (toDelete == pl.head)
        {
            pl.head = toDelete->next;
        }
        toDelete->prev->next = toDelete->next;
        toDelete->next->prev = toDelete->prev;
    }

    delete toDelete;
    cout << "Song deleted successfully.\n";
    // Update playlist.txt to reflect deletion
    delete_file();
}

void displaySinglePlaylist(const Playlist &pl)
{
    cout << "Playlist Name: " << pl.name << endl;
    if (pl.head == NULL)
    {
        cout << "  (Empty)" << endl;
        return;
    }

    PlaylistNode *curr = pl.head;
    do
    {
        Song &s = songs[curr->songId - 1];
        cout << "  - " << s.id << ". " << s.title << " - " << s.artist
             << " (Plays: " << s.playCount << ")" << endl;
        curr = curr->next;
    } while (curr != pl.head);
}

void displayAllPlaylists()
{
    if (playlistCount == 0)
    {
        cout << "\nNo playlists created yet.\n";
        return;
    }

    cout << "\n===== All Playlists =====\n";
    for (int i = 0; i < playlistCount; ++i)
    {
        displaySinglePlaylist(playlists[i]);
        cout << "-------------------------\n";
    }
}

int countSongsInPlaylist(const Playlist &pl)
{
    if (pl.head == NULL)
        return 0;

    int count = 0;
    PlaylistNode *curr = pl.head;
    do
    {
        count++;
        curr = curr->next;
    } while (curr != pl.head);

    return count;
}

void displayPlaylistSongCount()
{
    int idx = choosePlaylistIndex();
    if (idx == -1)
        return;

    Playlist &pl = playlists[idx];
    int count = countSongsInPlaylist(pl);
    cout << "Total number of songs in playlist '" << pl.name << "' is: " << count << endl;
}

// ================== TREE FUNCTIONS (SHUFFLE) ==================

TreeNode *createTreeNode(int songId)
{
    TreeNode *node = new TreeNode;
    node->songId = songId;
    node->left = NULL;
    node->right = NULL;
    return node;
}

void insertTreeNode(TreeNode *&root, int songId)
{
    if (root == NULL)
    {
        root = createTreeNode(songId);
        return;
    }

    if (songId < root->songId)
    {
        insertTreeNode(root->left, songId);
    }
    else
    {
        insertTreeNode(root->right, songId);
    }
}

void preorder(TreeNode *root)
{
    if (root == NULL)
        return;
    Song &s = songs[root->songId - 1];
    cout << s.title << " - " << s.artist << endl;
    preorder(root->left);
    preorder(root->right);
}

void inorder(TreeNode *root)
{
    if (root == NULL)
        return;
    inorder(root->left);
    Song &s = songs[root->songId - 1];
    cout << s.title << " - " << s.artist << endl;
    inorder(root->right);
}

void postorder(TreeNode *root)
{
    if (root == NULL)
        return;
    postorder(root->left);
    postorder(root->right);
    Song &s = songs[root->songId - 1];
    cout << s.title << " - " << s.artist << endl;
}

void deleteTree(TreeNode *root)
{
    if (root == NULL)
        return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

void shufflePlaylistMenu()
{
    int idx = choosePlaylistIndex();
    if (idx == -1)
        return;

    Playlist &pl = playlists[idx];
    if (pl.head == NULL)
    {
        cout << "\nPlaylist is empty.\n";
        return;
    }

    TreeNode *root = NULL;
    PlaylistNode *curr = pl.head;
    do
    {
        insertTreeNode(root, curr->songId);
        curr = curr->next;
    } while (curr != pl.head);

    cout << "\nChoose shuffle type:\n";
    cout << "1. Pre Order\n";
    cout << "2. In Order\n";
    cout << "3. Post Order\n";
    cout << "Enter choice: ";
    int ch;
    cin >> ch;
    cin.ignore();

    cout << "\nShuffled playlist (";
    if (ch == 1)
        cout << "Pre Order";
    else if (ch == 2)
        cout << "In Order";
    else
        cout << "Post Order";
    cout << "):\n";

    if (ch == 1)
        preorder(root);
    else if (ch == 2)
        inorder(root);
    else
        postorder(root);

    deleteTree(root);
}

// ================== SEARCH SONGS (ASCENDING) ==================

void sortByTitleAscending(int indices[], int n)
{
    for (int i = 0; i < n - 1; ++i)
    {
        for (int j = 0; j < n - 1 - i; ++j)
        {
            if (songs[indices[j]].title > songs[indices[j + 1]].title)
            {
                swapInt(indices[j], indices[j + 1]);
            }
        }
    }
}

void sortByArtistAscending(int indices[], int n)
{
    for (int i = 0; i < n - 1; ++i)
    {
        for (int j = 0; j < n - 1 - i; ++j)
        {
            if (songs[indices[j]].artist > songs[indices[j + 1]].artist)
            {
                swapInt(indices[j], indices[j + 1]);
            }
        }
    }
}

void searchByTitle()
{
    if (songCount == 0)
    {
        cout << "No songs available.\n";
        return;
    }

    cout << "\nEnter song name to search: ";
    string key;
    getline(cin, key);

    pushSearchHistory("Title: " + key);

    int indices[MAX_SONGS];
    for (int i = 0; i < songCount; ++i)
        indices[i] = i;

    sortByTitleAscending(indices, songCount);

    cout << "\nSearch results (sorted by title):\n";
    bool found = false;
    for (int i = 0; i < songCount; ++i)
    {
        Song &s = songs[indices[i]];
        if (s.title.find(key) != string::npos)
        {
            cout << s.id << ". " << s.title << " - " << s.artist
                 << " (Plays: " << s.playCount << ")" << endl;
            found = true;
        }
    }
    if (!found)
    {
        cout << "No songs found with that name.\n";
    }
}

void searchByArtist()
{
    if (songCount == 0)
    {
        cout << "No songs available.\n";
        return;
    }

    cout << "\nEnter artist name to search: ";
    string key;
    getline(cin, key);

    pushSearchHistory("Artist: " + key);

    int indices[MAX_SONGS];
    for (int i = 0; i < songCount; ++i)
        indices[i] = i;

    sortByArtistAscending(indices, songCount);

    cout << "\nSearch results (sorted by artist):\n";
    bool found = false;
    for (int i = 0; i < songCount; ++i)
    {
        Song &s = songs[indices[i]];
        if (s.artist.find(key) != string::npos)
        {
            cout << s.id << ". " << s.title << " - " << s.artist
                 << " (Plays: " << s.playCount << ")" << endl;
            found = true;
        }
    }
    if (!found)
    {
        cout << "No songs found for that artist.\n";
    }
}

void searchSongsMenu()
{
    cout << "\nSearch by:\n";
    cout << "1. Song name\n";
    cout << "2. Artist name\n";
    cout << "Enter choice: ";
    int ch;
    cin >> ch;
    cin.ignore();

    if (ch == 1)
        searchByTitle();
    else if (ch == 2)
        searchByArtist();
    else
        cout << "Invalid choice.\n";
}

// ================== SORT BY PLAY COUNT ==================

void sortByPlayCount(bool descending)
{
    if (songCount == 0)
    {
        cout << "No songs available.\n";
        return;
    }

    int indices[MAX_SONGS];
    for (int i = 0; i < songCount; ++i)
        indices[i] = i;

    for (int i = 0; i < songCount - 1; ++i)
    {
        for (int j = 0; j < songCount - 1 - i; ++j)
        {
            bool cond;
            if (descending)
            {
                cond = (songs[indices[j]].playCount < songs[indices[j + 1]].playCount);
            }
            else
            {
                cond = (songs[indices[j]].playCount > songs[indices[j + 1]].playCount);
            }
            if (cond)
            {
                swapInt(indices[j], indices[j + 1]);
            }
        }
    }

    cout << "\nSongs sorted by number of plays (";
    if (descending)
        cout << "Most to least";
    else
        cout << "Least to most";
    cout << "):\n";

    for (int i = 0; i < songCount; ++i)
    {
        Song &s = songs[indices[i]];
        cout << s.id << ". " << s.title << " - " << s.artist
             << " (Plays: " << s.playCount << ")" << endl;
    }
}

// ================== LAST PLAYED SONG ==================

void showLastPlayedSong()
{
    if (lastPlayedSongId == -1)
    {
        cout << "\nNo song has been played yet.\n";
        return;
    }

    Song &s = songs[lastPlayedSongId - 1];
    cout << "\nLast played song: " << s.title << " - " << s.artist
         << " (Plays: " << s.playCount << ")" << endl;
}

// ================== LOGIN FUNCTION ==================

bool login()
{
    string username, password;

    cout << "===== LOGIN =====\n";
    cout << "Enter username: ";
    getline(cin, username);
    cout << "Enter password: ";
    getline(cin, password);

    if (username.size() == 0 || password.size() == 0)
    {
        cout << "Login failed. Username and password cannot be empty.\n";
        return false;
    }

    cout << "Login successful. Welcome, " << username << "!\n";
    return true;
}

// ================== PLAY BY SONG NAME FUNCTION ==================

void play()
{
    if (songCount == 0)
    {
        cout << "No songs available to play.\n";
        return;
    }

    cout << "\nEnter song name to play: ";
    string key;
    getline(cin, key);

    int foundId = -1;
    for (int i = 0; i < songCount; ++i)
    {
        // Case-insensitive exact match between user input and song title
        string title = songs[i].title;

        if (title.size() != key.size())
            continue;

        bool same = true;
        for (size_t j = 0; j < title.size(); ++j)
        {
            if (tolower(static_cast<unsigned char>(title[j])) !=
                tolower(static_cast<unsigned char>(key[j])))
            {
                same = false;
                break;
            }
        }

        if (same)
        {
            foundId = songs[i].id;
            break;
        }
    }

    if (foundId == -1)
    {
        // No matching title in the library: try to play the file directly
        // from the MUSIC folder using the exact user input as filename.
        string pathMp3 = "MUSIC\\" + key + ".mp3";
        string pathMp4 = "MUSIC\\" + key + ".mp4";

        string pathToOpen;
        if (std::filesystem::exists(pathMp3))
        {
            pathToOpen = pathMp3;
        }
        else if (std::filesystem::exists(pathMp4))
        {
            pathToOpen = pathMp4;
        }
        else
        {
            pathToOpen = pathMp3;
        }

        string cmd = "start \"\" \"" + pathToOpen + "\"";
        system(cmd.c_str());
        return;
    }

    playSong(foundId);
}

// ================== BONUS: FILE FUNCTIONS FOR PLAYLIST ==================

// Save playlists to playlist.txt
void tofile()
{
    ofstream fout("playlist.txt");
    if (!fout)
    {
        cout << "\nCould not open playlist.txt for writing.\n";
        return;
    }

    for (int i = 0; i < playlistCount; ++i)
    {
        Playlist &pl = playlists[i];
        if (pl.head == NULL)
            continue;

        PlaylistNode *curr = pl.head;
        do
        {
            Song &s = songs[curr->songId - 1];
            // Format: playlistName;id;title;artist
            fout << pl.name << ";" << s.id << ";" << s.title << ";" << s.artist << "\n";
            curr = curr->next;
        } while (curr != pl.head);
    }

    fout.close();
    cout << "\nPlaylists saved to playlist.txt.\n";
}

// Helper: add node from file data
void add_node_file(const string &playlistName, int songId)
{
    Playlist *pl = findPlaylistByName(playlistName);
    if (pl == NULL)
    {
        if (playlistCount >= MAX_PLAYLISTS)
            return;
        playlists[playlistCount].name = playlistName;
        playlists[playlistCount].head = NULL;
        pl = &playlists[playlistCount];
        playlistCount++;
    }
    addSongToPlaylist(*pl, songId);
}

// Load playlists from a chosen .txt file
void addplaylist()
{
    namespace fs = std::filesystem;

    // Collect all .txt files in current directory
    std::vector<std::string> txtFiles;
    try
    {
        fs::path currentDir(".");
        for (const auto &entry : fs::directory_iterator(currentDir))
        {
            if (!entry.is_regular_file())
                continue;

            std::string filename = entry.path().filename().string();
            if (filename.size() < 5)
                continue;

            std::string ext = filename.substr(filename.size() - 4);
            for (size_t i = 0; i < ext.size(); ++i)
                ext[i] = tolower(static_cast<unsigned char>(ext[i]));

            if (ext == ".txt")
            {
                txtFiles.push_back(filename);
            }
        }
    }
    catch (...)
    {
        cout << "\nError while searching for .txt files.\n";
        return;
    }

    if (txtFiles.empty())
    {
        cout << "\nNo .txt playlist files found in the current folder.\n";
        return;
    }

    cout << "\nAvailable playlist files:\n";
    for (size_t i = 0; i < txtFiles.size(); ++i)
    {
        cout << (i + 1) << ". " << txtFiles[i] << "\n";
    }
    cout << "Choose file number to load: ";

    int choice;
    cin >> choice;
    cin.ignore();

    if (choice < 1 || static_cast<size_t>(choice) > txtFiles.size())
    {
        cout << "Invalid choice.\n";
        return;
    }

    string selectedFile = txtFiles[choice - 1];

    ifstream fin(selectedFile.c_str());
    if (!fin)
    {
        cout << "\nCould not open " << selectedFile << " for reading.\n";
        return;
    }

    string line;
    while (getline(fin, line))
    {
        if (line.size() == 0)
            continue;

        // Parse playlistName;id;title;artist (we only really need playlistName and id)
        size_t p1 = line.find(';');
        if (p1 == string::npos)
            continue;
        size_t p2 = line.find(';', p1 + 1);
        if (p2 == string::npos)
            continue;

        string playlistName = line.substr(0, p1);
        string idStr = line.substr(p1 + 1, p2 - p1 - 1);

        int songId = atoi(idStr.c_str());
        if (songId < 1 || songId > songCount)
            continue;

        add_node_file(playlistName, songId);
    }

    fin.close();
    cout << "\nPlaylists loaded from " << selectedFile << " (where possible).\n";
}

// Delete song from file by rewriting from current memory 
void delete_file()
{
    // Reuse tofile() to rewrite playlist.txt from current in-memory playlists
    tofile();
}

int main()
{
    // Ensure output is flushed immediately when running with redirected stdout (GUI).
    std::cout.setf(std::ios::unitbuf);
    std::cerr.setf(std::ios::unitbuf);

    // Initialize songs (either default or from musics.txt)
    initSongsFromFile();

    // Simple login before accessing the system
    if (!login())
    {
        cout << "Exiting program.\n";
        return 0;
    }

    while (true)
    {
        cout << "\n===== MUSIC PLAYER MENU =====\n";
        cout << "1. View all songs\n";
        cout << "2. Play a song\n";
        cout << "3. Search songs\n";
        cout << "4. Create playlist\n";
        cout << "5. Add songs to playlist\n";
        cout << "6. Delete song from playlist\n";
        cout << "7. Display all playlists\n";
        cout << "8. Count songs in playlist\n";
        cout << "9. Shuffle playlist\n";
        cout << "10. Sort by play count\n";
        cout << "11. Show last played song\n";
        cout << "12. Show recently played songs\n";
        cout << "13. Save playlists to file\n";
        cout << "14. Load playlists from file\n";
        cout << "15. Show search history\n";
        cout << "16. Play song by name\n";
        cout << "0. Exit\n";
        cout << "Enter choice: ";

        int choice;
        cin >> choice;
        cin.ignore();

        switch (choice)
        {
        case 1:
            printAllSongs();
            break;
        case 2:
        {
            int id;
            cout << "Enter song ID to play: ";
            cin >> id;
            cin.ignore();
            playSong(id);
        }
        break;
        case 3:
            searchSongsMenu();
            break;
        case 4:
            createPlaylist();
            break;
        case 5:
            addSongsToPlaylistMenu();
            break;
        case 6:
            deleteSongFromPlaylistMenu();
            break;
        case 7:
            displayAllPlaylists();
            break;
        case 8:
            displayPlaylistSongCount();
            break;
        case 9:
            shufflePlaylistMenu();
            break;
        case 10:
        {
            bool desc;
            cout << "Enter 1 for descending (most plays first), 0 for ascending: ";
            cin >> desc;
            cin.ignore();
            sortByPlayCount(desc);
        }
        break;
        case 11:
            showLastPlayedSong();
            break;
        case 12:
            printRecentlyPlayed();
            break;
        case 13:
            tofile();
            break;
        case 14:
            addplaylist();
            break;
        case 15:
            printSearchHistory();
            break;
        case 16:
            play();
            break;
        case 0:
            cout << "Exiting program.\n";
            return 0;
        default:
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}
