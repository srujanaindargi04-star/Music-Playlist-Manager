
const API_BASE = "https://music-playlist-manager-as6z.onrender.com";

const $ = id => document.getElementById(id);
const audio = $("audio");

let playlist = [];

// Send requests to the Render C backend
async function request(path, body) {
    const options = body === undefined ? {} : {
        method: "POST",
        headers: {
            "Content-Type": "application/x-www-form-urlencoded"
        },
        body: new URLSearchParams(body).toString()
    };

    const response = await fetch(API_BASE + path, options);
    const data = await response.json();

    if (!response.ok) {
        throw new Error(data.error || "Request failed");
    }

    return data;
}

function say(text) {
    $("message").textContent = text;
}

// Display playlist
function render(data) {
    playlist = data.songs || [];

    $("songCount").textContent = data.count ?? playlist.length;

    const rows = $("songRows");
    rows.innerHTML = "";

    const term = $("search").value.trim().toLowerCase();

    const visible = playlist.filter(song =>
        (song.title + " " + song.artist)
            .toLowerCase()
            .includes(term)
    );

    if (!visible.length) {
        rows.innerHTML = `
            <tr>
                <td colspan="4" class="empty">
                    ${playlist.length
                        ? "No matching songs found."
                        : "Your playlist is empty. Add your first song above."}
                </td>
            </tr>
        `;
    } else {
        visible.forEach((song, index) => {
            const tr = document.createElement("tr");

            if (song.current) {
                tr.className = "current-row";
            }

            tr.innerHTML = `
                <td>${index + 1}</td>

                <td class="song-title">
                    ${escapeHtml(song.title)}
                    ${song.current ? "♫" : ""}
                </td>

                <td>${escapeHtml(song.artist)}</td>

                <td>
                    <button class="small-btn"
                        data-select="${song.id}">
                        Select
                    </button>

                    <button class="small-btn delete-btn"
                        data-delete="${song.id}">
                        Delete
                    </button>
                </td>
            `;

            rows.appendChild(tr);
        });
    }

    const now = playlist.find(song => song.current);

    $("nowTitle").textContent =
        now ? now.title : "No song selected";

    $("nowArtist").textContent =
        now ? now.artist : "Add a song to get started";

    if (now && now.url && audio.dataset.songId !== String(now.id)) {
        audio.src = now.url;
        audio.dataset.songId = String(now.id);
        audio.load();
    } else if (!now) {
        audio.pause();
        audio.removeAttribute("src");
        audio.dataset.songId = "";
        audio.load();
    }
}

// Prevent HTML injection in song information
function escapeHtml(value) {
    return String(value).replace(/[&<>"']/g, c => ({
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#39;"
    }[c]));
}

// Load songs from backend
async function refresh() {
    render(await request("/api/songs"));
}

// Add a song
$("addForm").addEventListener("submit", async e => {
    e.preventDefault();

    try {
        const enteredUrl = $("url").value.trim();

        let audioUrl = "";

        if (enteredUrl) {
            if (/^https?:\/\//i.test(enteredUrl)) {
                // Online audio URL
                audioUrl = enteredUrl;
            } else {
                // Audio file stored in backend music folder
                audioUrl = API_BASE + (
                    enteredUrl.startsWith("/")
                        ? enteredUrl
                        : "/music/" + enteredUrl.replace(/^music\//i, "")
                );
            }
        }

        const data = await request("/api/add", {
            title: $("title").value,
            artist: $("artist").value,
            url: audioUrl
        });

        render(data);

        $("addForm").reset();

        say("Song added to your playlist.");

    } catch (err) {
        say(err.message);
    }
});

// Select or delete a song
$("songRows").addEventListener("click", async e => {
    const selectId = e.target.dataset.select;
    const deleteId = e.target.dataset.delete;

    try {
        if (selectId) {
            render(await request("/api/select", {
                id: selectId
            }));

            say("Selected song.");
        }

        if (deleteId) {
            render(await request("/api/delete", {
                id: deleteId
            }));

            say("Song deleted.");
        }

    } catch (err) {
        say(err.message);
    }
});

// Next song
$("nextBtn").addEventListener("click", async () => {
    try {
        render(await request("/api/next"));
        say("Moved to next song.");
    } catch (err) {
        say(err.message);
    }
});

// Previous song
$("prevBtn").addEventListener("click", async () => {
    try {
        render(await request("/api/prev"));
        say("Moved to previous song.");
    } catch (err) {
        say(err.message);
    }
});

// Shuffle playlist
$("shuffleBtn").addEventListener("click", async () => {
    try {
        render(await request("/api/shuffle", {}));
        say("Playlist shuffled.");
    } catch (err) {
        say(err.message);
    }
});

// Clear playlist
$("clearBtn").addEventListener("click", async () => {
    if (!confirm("Delete every song from the playlist?")) {
        return;
    }

    try {
        render(await request("/api/clear", {}));
        say("Playlist cleared.");
    } catch (err) {
        say(err.message);
    }
});

// Search songs
$("search").addEventListener("input", () => {
    render({
        songs: playlist,
        count: playlist.length
    });
});

// Play or pause audio
$("playBtn").addEventListener("click", async () => {
    const now = playlist.find(song => song.current);

    if (!now) {
        say("Add or select a song first.");
        return;
    }

    if (!now.url) {
        say("This song has no audio URL. Add a direct MP3/audio URL to enable playback.");
        return;
    }

    try {
        if (audio.paused) {
            await audio.play();
        } else {
            audio.pause();
        }
    } catch (err) {
        say("Could not play this audio. Check the audio URL or MP3 filename.");
    }
});

// Audio error handling
audio.addEventListener("error", () => {
    if (audio.currentSrc) {
        say("Audio file could not be loaded. Check the audio URL or music folder.");
    }
});

// Update play button
audio.addEventListener("play", () => {
    $("playBtn").textContent = "Ⅱ";
});

audio.addEventListener("pause", () => {
    $("playBtn").textContent = "▶";
});

// Connect to backend when page loads
refresh().catch(err => {
    say("Could not connect to C backend: " + err.message);
});
