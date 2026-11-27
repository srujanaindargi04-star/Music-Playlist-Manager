const $ = id => document.getElementById(id);
const audio = $("audio");
let playlist = [];

async function request(path, body) {
  const options = body === undefined ? {} : {
    method: "POST",
    headers: {"Content-Type": "application/x-www-form-urlencoded"},
    body: new URLSearchParams(body).toString()
  };
  const response = await fetch(path, options);
  const data = await response.json();
  if (!response.ok) throw new Error(data.error || "Request failed");
  return data;
}
function say(text) { $("message").textContent = text; }

function render(data) {
  playlist = data.songs || [];
  $("songCount").textContent = data.count ?? playlist.length;
  const rows = $("songRows");
  rows.innerHTML = "";
  const term = $("search").value.trim().toLowerCase();
  const visible = playlist.filter(s => (s.title + " " + s.artist).toLowerCase().includes(term));
  if (!visible.length) {
    rows.innerHTML = `<tr><td colspan="4" class="empty">${playlist.length ? "No matching songs found." : "Your playlist is empty. Add your first song above."}</td></tr>`;
  } else {
    visible.forEach((song, index) => {
      const tr = document.createElement("tr");
      if (song.current) tr.className = "current-row";
      tr.innerHTML = `<td>${index + 1}</td><td class="song-title">${escapeHtml(song.title)} ${song.current ? "♫" : ""}</td><td>${escapeHtml(song.artist)}</td><td><button class="small-btn" data-select="${song.id}">Select</button><button class="small-btn delete-btn" data-delete="${song.id}">Delete</button></td>`;
      rows.appendChild(tr);
    });
  }
  const now = playlist.find(s => s.current);
  $("nowTitle").textContent = now ? now.title : "No song selected";
  $("nowArtist").textContent = now ? now.artist : "Add a song to get started";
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
function escapeHtml(value) {
  return String(value).replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
}
async function refresh() { render(await request("/api/songs")); }

$("addForm").addEventListener("submit", async e => {
  e.preventDefault();
  try {
    const enteredUrl = $("url").value.trim();
    // A filename such as "song.mp3" or "music/song.mp3" means a local file.
    const audioUrl = enteredUrl && !/^(https?:\/\/|\/)/i.test(enteredUrl)
      ? "/music/" + enteredUrl.replace(/^music\//i, "")
      : enteredUrl;
    const data = await request("/api/add", {title:$("title").value, artist:$("artist").value, url:audioUrl});
    render(data); $("addForm").reset(); say("Song added to your playlist.");
  } catch (err) { say(err.message); }
});
$("songRows").addEventListener("click", async e => {
  const selectId = e.target.dataset.select;
  const deleteId = e.target.dataset.delete;
  try {
    if (selectId) { render(await request("/api/select", {id:selectId})); say("Selected song."); }
    if (deleteId) { render(await request("/api/delete", {id:deleteId})); say("Song deleted."); }
  } catch (err) { say(err.message); }
});
$("nextBtn").addEventListener("click", async () => { try { render(await request("/api/next")); say("Moved to next song."); } catch(e){say(e.message);} });
$("prevBtn").addEventListener("click", async () => { try { render(await request("/api/prev")); say("Moved to previous song."); } catch(e){say(e.message);} });
$("shuffleBtn").addEventListener("click", async () => { try { render(await request("/api/shuffle", {})); say("Playlist shuffled."); } catch(e){say(e.message);} });
$("clearBtn").addEventListener("click", async () => {
  if (!confirm("Delete every song from the playlist?")) return;
  try { render(await request("/api/clear", {})); say("Playlist cleared."); } catch(e){say(e.message);}
});
$("search").addEventListener("input", () => render({songs:playlist,count:playlist.length}));
$("playBtn").addEventListener("click", async () => {
  const now = playlist.find(s => s.current);
  if (!now) { say("Add or select a song first."); return; }
  if (!now.url) { say("This song has no audio URL. Add a direct MP3/audio URL to enable playback."); return; }
  try { if (audio.paused) await audio.play(); else audio.pause(); }
  catch { say("Could not play this audio. Check the MP3 filename and the music folder."); }
});

audio.addEventListener("error", () => {
  if (audio.currentSrc) say("Audio file could not be loaded. Check that the MP3 exists in the music folder.");
});
audio.addEventListener("play", () => { $("playBtn").textContent = "Ⅱ"; });
audio.addEventListener("pause", () => { $("playBtn").textContent = "▶"; });

refresh().catch(err => say("Could not connect to C backend: " + err.message));
