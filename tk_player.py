import os
import sys
import tkinter as tk
from tkinter import ttk, messagebox, simpledialog, filedialog
from dataclasses import dataclass
from typing import Optional, List


# ================== DATA MODELS (PYTHON VERSION) ==================


@dataclass
class Song:
    id: int
    title: str
    artist: str
    play_count: int = 0


class PlaylistNode:
    def __init__(self, song_id: int) -> None:
        self.song_id = song_id
        self.next: "PlaylistNode" | None = None
        self.prev: "PlaylistNode" | None = None


class Playlist:
    def __init__(self, name: str) -> None:
        self.name = name
        self.head: Optional[PlaylistNode] = None


class SearchNode:
    def __init__(self, keyword: str) -> None:
        self.keyword = keyword
        self.next: "SearchNode" | None = None


class SearchStack:
    def __init__(self) -> None:
        self.top: Optional[SearchNode] = None

    def push(self, keyword: str) -> None:
        node = SearchNode(keyword)
        node.next = self.top
        self.top = node

    def to_list(self) -> List[str]:
        result: List[str] = []
        curr = self.top
        while curr is not None:
            result.append(curr.keyword)
            curr = curr.next
        return result


class PlayedNode:
    def __init__(self, song_id: int) -> None:
        self.song_id = song_id
        self.next: "PlayedNode" | None = None


class PlayedQueue:
    def __init__(self) -> None:
        self.front: Optional[PlayedNode] = None
        self.rear: Optional[PlayedNode] = None

    def enqueue(self, song_id: int) -> None:
        node = PlayedNode(song_id)
        if self.front is None:
            self.front = self.rear = node
        else:
            assert self.rear is not None
            self.rear.next = node
            self.rear = node

    def _collect_reverse(self, node: Optional[PlayedNode], songs: List[Song], acc: List[Song]) -> None:
        if node is None:
            return
        self._collect_reverse(node.next, songs, acc)
        acc.append(songs[node.song_id - 1])

    def recent_list(self, songs: List[Song]) -> List[Song]:
        result: List[Song] = []
        self._collect_reverse(self.front, songs, result)
        return result


class TreeNode:
    def __init__(self, song_id: int) -> None:
        self.song_id = song_id
        self.left: "TreeNode" | None = None
        self.right: "TreeNode" | None = None


def insert_tree(root: Optional[TreeNode], song_id: int) -> TreeNode:
    if root is None:
        return TreeNode(song_id)
    if song_id < root.song_id:
        root.left = insert_tree(root.left, song_id)
    else:
        root.right = insert_tree(root.right, song_id)
    return root


def preorder(root: Optional[TreeNode], out: List[int]) -> None:
    if root is None:
        return
    out.append(root.song_id)
    preorder(root.left, out)
    preorder(root.right, out)


def inorder(root: Optional[TreeNode], out: List[int]) -> None:
    if root is None:
        return
    inorder(root.left, out)
    out.append(root.song_id)
    inorder(root.right, out)


def postorder(root: Optional[TreeNode], out: List[int]) -> None:
    if root is None:
        return
    postorder(root.left, out)
    postorder(root.right, out)
    out.append(root.song_id)


# ================== APPLICATION LOGIC (PYTHON VERSION OF C++ FEATURES) ==================


class MusicPlayerLogic:
    def __init__(self) -> None:
        self.songs: List[Song] = []
        self.playlists: List[Playlist] = []
        self.search_history = SearchStack()
        self.recently_played = PlayedQueue()
        self.last_played_song_id: int | None = None
        self._init_songs()

    # ----- Song initialization -----
    def _init_default_songs(self) -> None:
        self.songs = [
            Song(1, "Blinding Lights", "The Weeknd"),
            Song(2, "Shape of You", "Ed Sheeran"),
            Song(3, "Levitating", "Dua Lipa"),
            Song(4, "Faded", "Alan Walker"),
            Song(5, "Believer", "Imagine Dragons"),
        ]

    def _init_from_music_folder(self) -> None:
        self.songs = []
        music_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "MUSIC")
        if not os.path.isdir(music_dir):
            return

        for fname in os.listdir(music_dir):
            lower = fname.lower()
            if not (lower.endswith(".mp3") or lower.endswith(".mp4")):
                continue
            base = fname[:-4]
            if "-" in base:
                artist, title = base.split("-", 1)
                artist = artist.strip()
                title = title.strip()
            else:
                artist = ""
                title = base
            self.songs.append(Song(len(self.songs) + 1, title, artist))

    def _init_from_file(self) -> None:
        # Try MUSIC folder first, then musics.txt, then defaults
        self._init_from_music_folder()
        if self.songs:
            return

        base_dir = os.path.dirname(os.path.abspath(__file__))
        path = os.path.join(base_dir, "musics.txt")
        if not os.path.isfile(path):
            self._init_default_songs()
            return

        self.songs = []
        with open(path, "r", encoding="utf-8", errors="ignore") as f:
            for line in f:
                line = line.strip()
                if not line:
                    continue
                if "," not in line:
                    continue
                title, artist = line.split(",", 1)
                self.songs.append(Song(len(self.songs) + 1, title, artist))
        if not self.songs:
            self._init_default_songs()

    def _init_songs(self) -> None:
        self._init_from_file()

    # ----- Helpers -----
    def get_song_by_id(self, song_id: int) -> Optional[Song]:
        if 1 <= song_id <= len(self.songs):
            return self.songs[song_id - 1]
        return None

    def all_songs(self) -> List[Song]:
        return list(self.songs)

    # ----- Playlists (circular doubly linked list) -----
    def find_playlist(self, name: str) -> Optional[Playlist]:
        for pl in self.playlists:
            if pl.name == name:
                return pl
        return None

    def create_playlist(self, name: str) -> bool:
        if not name:
            return False
        if self.find_playlist(name) is not None:
            return False
        self.playlists.append(Playlist(name))
        return True

    def add_song_to_playlist(self, playlist_name: str, song_id: int) -> bool:
        pl = self.find_playlist(playlist_name)
        if pl is None:
            return False
        if self.get_song_by_id(song_id) is None:
            return False

        node = PlaylistNode(song_id)
        if pl.head is None:
            pl.head = node
            node.next = node.prev = node
        else:
            last = pl.head.prev or pl.head
            last.next = node
            node.prev = last
            node.next = pl.head
            pl.head.prev = node
        return True

    def delete_song_from_playlist(self, playlist_name: str, song_id: int) -> str:
        pl = self.find_playlist(playlist_name)
        if pl is None:
            return "Playlist not found"
        if pl.head is None:
            return "Playlist is empty"

        curr = pl.head
        to_delete = None
        while True:
            if curr.song_id == song_id:
                to_delete = curr
                break
            curr = curr.next
            if curr is pl.head:
                break
        if to_delete is None:
            return "Song doesn't exist"

        if to_delete.next is to_delete:
            pl.head = None
        else:
            if to_delete is pl.head:
                pl.head = to_delete.next
            to_delete.prev.next = to_delete.next
            to_delete.next.prev = to_delete.prev
        return "Song deleted successfully"

    def playlist_songs(self, playlist_name: str) -> List[Song]:
        pl = self.find_playlist(playlist_name)
        result: List[Song] = []
        if pl is None or pl.head is None:
            return result
        curr = pl.head
        while True:
            song = self.get_song_by_id(curr.song_id)
            if song is not None:
                result.append(song)
            curr = curr.next
            if curr is pl.head:
                break
        return result

    def playlist_count(self, playlist_name: str) -> int:
        return len(self.playlist_songs(playlist_name))

    def all_playlists(self) -> List[Playlist]:
        return list(self.playlists)

    # ----- Play song / recently played / last played -----
    def play_song_by_id(self, song_id: int) -> Optional[Song]:
        song = self.get_song_by_id(song_id)
        if song is None:
            return None
        song.play_count += 1
        self.last_played_song_id = song_id
        self.recently_played.enqueue(song_id)

        # Try to open actual media file: prefer .mp3, then fall back to .mp4
        base_dir = os.path.dirname(os.path.abspath(__file__))
        music_dir = os.path.join(base_dir, "MUSIC")
        base_name = f"{song.artist} - {song.title}" if song.artist else song.title
        path_mp3 = os.path.join(music_dir, base_name + ".mp3")
        path_mp4 = os.path.join(music_dir, base_name + ".mp4")

        path: Optional[str] = None
        if os.path.isfile(path_mp3):
            path = path_mp3
        elif os.path.isfile(path_mp4):
            path = path_mp4

        if path is not None:
            try:
                os.startfile(path)  # type: ignore[attr-defined]
            except Exception:
                pass
        return song

    def play_song_by_name(self, title: str) -> Optional[Song]:
        key = title.strip().lower()
        for s in self.songs:
            if s.title.lower() == key:
                return self.play_song_by_id(s.id)
        return None

    def last_played_song(self) -> Optional[Song]:
        if self.last_played_song_id is None:
            return None
        return self.get_song_by_id(self.last_played_song_id)

    def recently_played_list(self) -> List[Song]:
        return self.recently_played.recent_list(self.songs)

    # ----- Search + history -----
    def search_by_title(self, key: str) -> List[Song]:
        self.search_history.push(f"Title: {key}")
        key_lower = key.lower()
        songs_sorted = sorted(self.songs, key=lambda s: s.title)
        return [s for s in songs_sorted if key_lower in s.title.lower()]

    def search_by_artist(self, key: str) -> List[Song]:
        self.search_history.push(f"Artist: {key}")
        key_lower = key.lower()
        songs_sorted = sorted(self.songs, key=lambda s: s.artist)
        return [s for s in songs_sorted if key_lower in s.artist.lower()]

    def search_history_list(self) -> List[str]:
        return self.search_history.to_list()

    # ----- Sort by plays -----
    def sort_by_play_count(self, descending: bool) -> List[Song]:
        return sorted(self.songs, key=lambda s: s.play_count, reverse=descending)

    # ----- Shuffle (tree traversals) -----
    def shuffle_playlist(self, playlist_name: str, order: str) -> List[Song]:
        songs = self.playlist_songs(playlist_name)
        if not songs:
            return []
        root: Optional[TreeNode] = None
        for s in songs:
            root = insert_tree(root, s.id)
        order_ids: List[int] = []
        if order == "pre":
            preorder(root, order_ids)
        elif order == "in":
            inorder(root, order_ids)
        else:
            postorder(root, order_ids)
        result: List[Song] = []
        for sid in order_ids:
            song = self.get_song_by_id(sid)
            if song is not None:
                result.append(song)
        return result

    # ----- File-based playlist functions (bonus: playlist.txt) -----
    def save_playlists_to_file(self, filename: Optional[str] = None) -> bool:
        """Save all playlists to a text file.

        Format per line: playlistName;id;title;artist
        If filename is None, defaults to 'playlist.txt' in the current folder.
        """
        if filename is None:
            base_dir = os.path.dirname(os.path.abspath(__file__))
            filename = os.path.join(base_dir, "playlist.txt")

        try:
            with open(filename, "w", encoding="utf-8") as f:
                for pl in self.playlists:
                    if pl.head is None:
                        continue
                    curr = pl.head
                    while True:
                        song = self.get_song_by_id(curr.song_id)
                        if song is not None:
                            line = f"{pl.name};{song.id};{song.title};{song.artist}\n"
                            f.write(line)
                        curr = curr.next
                        if curr is pl.head:
                            break
            return True
        except Exception:
            return False

    def _add_node_file(self, playlist_name: str, song_id: int) -> None:
        """Helper similar to C++ add_node_file: ensure playlist exists then add song."""
        pl = self.find_playlist(playlist_name)
        if pl is None:
            # Create playlist if there is room
            self.playlists.append(Playlist(playlist_name))
            pl = self.playlists[-1]
        # Reuse regular add_song_to_playlist logic
        self.add_song_to_playlist(playlist_name, song_id)

    def load_playlists_from_file(self, filename: Optional[str] = None) -> bool:
        """Load playlists from a text file using format playlistName;id;title;artist.

        This roughly mirrors the behavior of C++ addplaylist/add_node_file.
        """
        if filename is None:
            base_dir = os.path.dirname(os.path.abspath(__file__))
            filename = os.path.join(base_dir, "playlist.txt")

        if not os.path.isfile(filename):
            return False

        try:
            with open(filename, "r", encoding="utf-8", errors="ignore") as f:
                for line in f:
                    line = line.strip()
                    if not line:
                        continue
                    # Expect playlistName;id;title;artist
                    parts = line.split(";")
                    if len(parts) < 2:
                        continue
                    playlist_name = parts[0]
                    try:
                        song_id = int(parts[1])
                    except ValueError:
                        continue
                    if self.get_song_by_id(song_id) is None:
                        continue
                    self._add_node_file(playlist_name, song_id)
            return True
        except Exception:
            return False


# ================== TKINTER GUI (PAGES) ==================


class LoginPage(ttk.Frame):
    def __init__(self, master: tk.Tk, on_login_success) -> None:
        super().__init__(master)
        self.on_login_success = on_login_success

        self.columnconfigure(0, weight=1)

        # Colored background container
        bg = tk.Frame(self, bg="#1e1e2f")
        bg.grid(row=0, column=0, sticky="nsew")
        self.rowconfigure(0, weight=1)
        bg.columnconfigure(0, weight=1)

        title = ttk.Label(
            bg,
            text="MP3 Music Player",
            font=("Segoe UI", 20, "bold"),
            foreground="#ffffff",
            background="#1e1e2f",
        )
        title.grid(row=0, column=0, pady=(30, 10))

        subtitle = ttk.Label(
            bg,
            text="Sign in to start listening",
            font=("Segoe UI", 11),
            foreground="#c0c0d0",
            background="#1e1e2f",
        )
        subtitle.grid(row=1, column=0, pady=(0, 20))

        card = tk.Frame(bg, bg="#202032")
        card.grid(row=2, column=0, pady=10, padx=30, sticky="n")
        card.columnconfigure(1, weight=1)

        tk.Label(card, text="Username:", bg="#202032", fg="#ffffff").grid(row=0, column=0, sticky="w", pady=5)
        self.username_var = tk.StringVar()
        ttk.Entry(card, textvariable=self.username_var).grid(row=0, column=1, sticky="ew", pady=5)

        tk.Label(card, text="Password:", bg="#202032", fg="#ffffff").grid(row=1, column=0, sticky="w", pady=5)
        self.password_var = tk.StringVar()
        ttk.Entry(card, textvariable=self.password_var, show="*").grid(row=1, column=1, sticky="ew", pady=5)

        login_btn = ttk.Button(card, text="Login", command=self._login, style="Accent.TButton")
        login_btn.grid(row=2, column=0, columnspan=2, pady=(15, 5), sticky="ew")

    def _login(self) -> None:
        username = self.username_var.get().strip()
        password = self.password_var.get().strip()
        if not username or not password:
            messagebox.showerror("Login failed", "Username and password cannot be empty.")
            return
        messagebox.showinfo("Login successful", f"Welcome, {username}!")
        self.on_login_success()


class MainPage(ttk.Frame):
    def __init__(self, master: tk.Tk, logic: MusicPlayerLogic) -> None:
        super().__init__(master)
        self.logic = logic

        self.columnconfigure(0, weight=1)
        self.rowconfigure(1, weight=1)

        header = tk.Frame(self, bg="#181826")
        header.grid(row=0, column=0, sticky="ew")
        header.columnconfigure(0, weight=1)

        ttk.Label(
            header,
            text="MP3 Music Player",
            font=("Segoe UI", 16, "bold"),
            foreground="#ffffff",
            background="#181826",
        ).grid(row=0, column=0, sticky="w", padx=15, pady=(10, 0))

        ttk.Label(
            header,
            text="Choose an action",
            font=("Segoe UI", 10),
            foreground="#c0c0d0",
            background="#181826",
        ).grid(row=1, column=0, sticky="w", padx=15, pady=(0, 10))

        content = tk.Frame(self, bg="#202032")
        content.grid(row=1, column=0, sticky="nsew")
        content.columnconfigure(0, weight=1)

        btn_frame = tk.Frame(content, bg="#202032")
        btn_frame.grid(row=0, column=0, padx=10, pady=10, sticky="nsew")

        buttons = [
            ("View all songs", self.view_all_songs),
            ("Play song by ID", self.play_song_by_id),
            ("Play song by name", self.play_song_by_name),
            ("Search songs", self.search_songs),
            ("Create playlist", self.create_playlist),
            ("Add songs to playlist", self.add_songs_to_playlist),
            ("Delete song from playlist", self.delete_song_from_playlist),
            ("Display all playlists", self.display_all_playlists),
            ("Count songs in playlist", self.count_songs_in_playlist),
            ("Shuffle playlist", self.shuffle_playlist),
            ("Sort by play count", self.sort_by_play_count),
            ("Show last played song", self.show_last_played),
            ("Show recently played songs", self.show_recently_played),
            ("Show search history", self.show_search_history),
            ("Save playlists to file", self.save_playlists_to_file),
            ("Load playlists from file", self.load_playlists_from_file),
        ]

        for i, (text, cmd) in enumerate(buttons):
            style = "Accent.TButton" if i == 0 else "TButton"
            ttk.Button(btn_frame, text=text, command=cmd, style=style).grid(row=i // 2, column=i % 2, padx=6, pady=6, sticky="ew")

        for col in range(2):
            btn_frame.columnconfigure(col, weight=1)
    # ----- Dialog helpers -----
    def _choose_playlist_name(self, prompt: str) -> Optional[str]:
        if not self.logic.playlists:
            messagebox.showinfo("Playlists", "No playlists created yet.")
            return None
        names = [pl.name for pl in self.logic.playlists]
        name = simpledialog.askstring(prompt, f"Available: {', '.join(names)}\nEnter playlist name:")
        return name

    def _show_songs_list(self, title: str, songs: List[Song]) -> None:
        if not songs:
            messagebox.showinfo(title, "No songs to display.")
            return
        win = tk.Toplevel(self)
        win.title(title)
        win.geometry("600x400")

        cols = ("ID", "Title", "Artist", "Plays")
        tree = ttk.Treeview(win, columns=cols, show="headings")
        for c in cols:
            tree.heading(c, text=c)
            tree.column(c, width=120)
        for s in songs:
            tree.insert("", "end", values=(s.id, s.title, s.artist, s.play_count))
        tree.pack(fill="both", expand=True)

    # ----- Button actions (mirror console features) -----
    def view_all_songs(self) -> None:
        songs = self.logic.all_songs()
        self._show_songs_list("All Songs", songs)

    def play_song_by_id(self) -> None:
        if not self.logic.songs:
            messagebox.showinfo("Play", "No songs available.")
            return
        sid_str = simpledialog.askstring("Play by ID", "Enter song ID:")
        if not sid_str:
            return
        try:
            sid = int(sid_str)
        except ValueError:
            messagebox.showerror("Error", "Invalid ID.")
            return
        song = self.logic.play_song_by_id(sid)
        if song is None:
            messagebox.showerror("Error", "Invalid song ID.")
        else:
            messagebox.showinfo("Now playing", f"{song.title} - {song.artist}")

    def play_song_by_name(self) -> None:
        if not self.logic.songs:
            messagebox.showinfo("Play", "No songs available.")
            return
        name = simpledialog.askstring("Play by name", "Enter song name:")
        if not name:
            return
        song = self.logic.play_song_by_name(name)
        if song is None:
            messagebox.showerror("Error", "Song not found.")
        else:
            messagebox.showinfo("Now playing", f"{song.title} - {song.artist}")

    def search_songs(self) -> None:
        choice = messagebox.askquestion(
            "Search", "Search by song name? (No = artist)", icon="question"
        )
        if choice == "yes":
            key = simpledialog.askstring("Search by title", "Enter song name:")
            if not key:
                return
            songs = self.logic.search_by_title(key)
            self._show_songs_list("Search results (title)", songs)
        else:
            key = simpledialog.askstring("Search by artist", "Enter artist name:")
            if not key:
                return
            songs = self.logic.search_by_artist(key)
            self._show_songs_list("Search results (artist)", songs)

    def create_playlist(self) -> None:
        name = simpledialog.askstring("Create playlist", "Enter playlist name:")
        if not name:
            return
        if self.logic.create_playlist(name):
            messagebox.showinfo("Playlist", f"Playlist '{name}' created successfully.")
        else:
            messagebox.showerror("Playlist", "Invalid or duplicate playlist name.")

    def add_songs_to_playlist(self) -> None:
        name = self._choose_playlist_name("Add songs to playlist")
        if not name:
            return
        while True:
            sid_str = simpledialog.askstring(
                "Add song", "Enter song ID to add (Cancel to stop):"
            )
            if not sid_str:
                break
            try:
                sid = int(sid_str)
            except ValueError:
                messagebox.showerror("Error", "Invalid ID.")
                continue
            if self.logic.add_song_to_playlist(name, sid):
                messagebox.showinfo("Playlist", "Song successfully added.")
            else:
                messagebox.showerror("Playlist", "Failed to add song (check ID and playlist).")

    def delete_song_from_playlist(self) -> None:
        name = self._choose_playlist_name("Delete song from playlist")
        if not name:
            return
        sid_str = simpledialog.askstring("Delete song", "Enter song ID to delete:")
        if not sid_str:
            return
        try:
            sid = int(sid_str)
        except ValueError:
            messagebox.showerror("Error", "Invalid ID.")
            return
        msg = self.logic.delete_song_from_playlist(name, sid)
        if msg == "Song deleted successfully":
            messagebox.showinfo("Playlist", msg)
        else:
            messagebox.showerror("Playlist", msg)

    def display_all_playlists(self) -> None:
        playlists = self.logic.all_playlists()
        if not playlists:
            messagebox.showinfo("Playlists", "No playlists created yet.")
            return
        win = tk.Toplevel(self)
        win.title("All Playlists")
        win.geometry("650x400")

        nb = ttk.Notebook(win)
        nb.pack(fill="both", expand=True)

        for pl in playlists:
            frame = ttk.Frame(nb)
            nb.add(frame, text=pl.name)
            songs = self.logic.playlist_songs(pl.name)
            cols = ("ID", "Title", "Artist", "Plays")
            tree = ttk.Treeview(frame, columns=cols, show="headings")
            for c in cols:
                tree.heading(c, text=c)
                tree.column(c, width=120)
            for s in songs:
                tree.insert("", "end", values=(s.id, s.title, s.artist, s.play_count))
            tree.pack(fill="both", expand=True)

    def count_songs_in_playlist(self) -> None:
        name = self._choose_playlist_name("Count songs in playlist")
        if not name:
            return
        count = self.logic.playlist_count(name)
        messagebox.showinfo("Playlist", f"Total number of songs in '{name}' is: {count}")

    def shuffle_playlist(self) -> None:
        name = self._choose_playlist_name("Shuffle playlist")
        if not name:
            return
        order_choice = messagebox.askquestion(
            "Shuffle", "Use Pre-order? (No = choose In/ Post)", icon="question"
        )
        if order_choice == "yes":
            order = "pre"
        else:
            # Ask user: In or Post
            choice = messagebox.askquestion(
                "Shuffle", "Use In-order? (No = Post-order)", icon="question"
            )
            order = "in" if choice == "yes" else "post"
        songs = self.logic.shuffle_playlist(name, order)
        title = "Shuffled playlist (" + ("Pre" if order == "pre" else "In" if order == "in" else "Post") + ")"
        self._show_songs_list(title, songs)

    def sort_by_play_count(self) -> None:
        desc = messagebox.askyesno(
            "Sort by plays", "Descending (most played first)?", icon="question"
        )
        songs = self.logic.sort_by_play_count(desc)
        title = "Songs sorted by plays (" + ("Most->Least" if desc else "Least->Most") + ")"
        self._show_songs_list(title, songs)

    def show_last_played(self) -> None:
        song = self.logic.last_played_song()
        if song is None:
            messagebox.showinfo("Last played", "No song has been played yet.")
        else:
            messagebox.showinfo(
                "Last played",
                f"{song.title} - {song.artist} (Plays: {song.play_count})",
            )

    def show_recently_played(self) -> None:
        songs = self.logic.recently_played_list()
        self._show_songs_list("Recently played (most recent first)", songs)

    def show_search_history(self) -> None:
        hist = self.logic.search_history_list()
        if not hist:
            messagebox.showinfo("Search history", "No search history yet.")
            return
        win = tk.Toplevel(self)
        win.title("Search history")
        win.geometry("400x300")
        lb = tk.Listbox(win)
        for i, item in enumerate(hist, start=1):
            lb.insert("end", f"{i}. {item}")
        lb.pack(fill="both", expand=True)

    def save_playlists_to_file(self) -> None:
        # Default to playlist.txt, but allow user to choose a different file if they want
        base_dir = os.path.dirname(os.path.abspath(__file__))
        default_path = os.path.join(base_dir, "playlist.txt")
        filename = filedialog.asksaveasfilename(
            title="Save playlists to file",
            defaultextension=".txt",
            initialfile="playlist.txt",
            filetypes=[("Text files", "*.txt"), ("All files", "*.*")],
        )
        if not filename:
            return
        ok = self.logic.save_playlists_to_file(filename)
        if ok:
            messagebox.showinfo("Playlists", f"Playlists saved to {os.path.basename(filename)}.")
        else:
            messagebox.showerror("Playlists", "Failed to save playlists to file.")

    def load_playlists_from_file(self) -> None:
        base_dir = os.path.dirname(os.path.abspath(__file__))
        filename = filedialog.askopenfilename(
            title="Load playlists from file",
            initialdir=base_dir,
            filetypes=[("Text files", "*.txt"), ("All files", "*.*")],
        )
        if not filename:
            return
        ok = self.logic.load_playlists_from_file(filename)
        if ok:
            messagebox.showinfo("Playlists", f"Playlists loaded from {os.path.basename(filename)} where possible.")
        else:
            messagebox.showerror("Playlists", "Failed to load playlists from file.")


class App(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("MP3 Music Player - Tkinter")
        self.geometry("750x450")

        # Basic dark theme styling
        self.configure(bg="#12121c")
        style = ttk.Style(self)
        try:
            style.theme_use("clam")
        except Exception:
            pass
        style.configure("TFrame", background="#202032")
        style.configure("TLabel", background="#202032", foreground="#ffffff")
        style.configure("TButton", padding=6)
        style.configure(
            "Accent.TButton",
            padding=6,
            foreground="#ffffff",
        )

        self.logic = MusicPlayerLogic()

        self.container = ttk.Frame(self)
        self.container.pack(fill="both", expand=True)
        self.container.rowconfigure(0, weight=1)
        self.container.columnconfigure(0, weight=1)

        self.login_page = LoginPage(self.container, self.show_main_page)
        self.main_page = MainPage(self.container, self.logic)

        self.login_page.grid(row=0, column=0, sticky="nsew")
        self.main_page.grid(row=0, column=0, sticky="nsew")

        self.show_login_page()

    def show_login_page(self) -> None:
        self.login_page.tkraise()

    def show_main_page(self) -> None:
        self.main_page.tkraise()


def main() -> None:
    app = App()
    app.mainloop()


if __name__ == "__main__":
    main()
