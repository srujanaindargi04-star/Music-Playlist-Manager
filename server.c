#ifdef _WIN32
#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET socket_t;
#define CLOSESOCKET closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <strings.h>
typedef int socket_t;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define CLOSESOCKET close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define DEFAULT_PORT 8081
#define BUF_SIZE 32768

typedef struct Song {
    int id;
    char title[160];
    char artist[160];
    char url[600];
    struct Song *prev, *next;
} Song;

static Song *head = NULL, *tail = NULL, *current = NULL;
static int next_id = 1;

static void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n && (s[n-1] == '\r' || s[n-1] == '\n')) s[--n] = '\0';
}

static void url_decode(const char *src, char *dst, size_t cap) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < cap; i++) {
        if (src[i] == '+') dst[j++] = ' ';
        else if (src[i] == '%' && isxdigit((unsigned char)src[i+1]) && isxdigit((unsigned char)src[i+2])) {
            char hex[3] = {src[i+1], src[i+2], 0};
            dst[j++] = (char)strtol(hex, NULL, 16);
            i += 2;
        } else dst[j++] = src[i];
    }
    dst[j] = '\0';
}

static void get_param(const char *body, const char *key, char *out, size_t cap) {
    char needle[100];
    snprintf(needle, sizeof needle, "%s=", key);
    out[0] = '\0';
    const char *p = body;
    while (p && *p) {
        const char *found = strstr(p, needle);
        if (!found || (found != body && found[-1] != '&')) return;
        found += strlen(needle);
        const char *end = strchr(found, '&');
        size_t len = end ? (size_t)(end - found) : strlen(found);
        if (len >= cap) len = cap - 1;
        char temp[1000];
        if (len >= sizeof temp) len = sizeof temp - 1;
        memcpy(temp, found, len); temp[len] = '\0';
        url_decode(temp, out, cap);
        return;
    }
}

static void json_escape(const char *src, char *dst, size_t cap) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 2 < cap; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '"' || c == '\\') { dst[j++] = '\\'; dst[j++] = (char)c; }
        else if (c == '\n') { dst[j++] = '\\'; dst[j++] = 'n'; }
        else if (c == '\r') { dst[j++] = '\\'; dst[j++] = 'r'; }
        else if (c >= 32) dst[j++] = (char)c;
    }
    dst[j] = '\0';
}

static int count_songs(void) {
    int n = 0; for (Song *s = head; s; s = s->next) n++; return n;
}

static Song *find_id(int id) {
    for (Song *s = head; s; s = s->next) if (s->id == id) return s;
    return NULL;
}

static void add_song(const char *title, const char *artist, const char *url) {
    Song *s = (Song *)calloc(1, sizeof(Song));
    if (!s) return;
    s->id = next_id++;
    snprintf(s->title, sizeof s->title, "%s", title);
    snprintf(s->artist, sizeof s->artist, "%s", artist);
    snprintf(s->url, sizeof s->url, "%s", url);
    s->prev = tail;
    if (tail) tail->next = s; else head = s;
    tail = s;
    if (!current) current = s;
}

static void delete_song(int id) {
    Song *s = find_id(id);
    if (!s) return;
    if (current == s) current = s->next ? s->next : s->prev;
    if (s->prev) s->prev->next = s->next; else head = s->next;
    if (s->next) s->next->prev = s->prev; else tail = s->prev;
    free(s);
}

static void clear_playlist(void) {
    Song *s = head;
    while (s) { Song *next = s->next; free(s); s = next; }
    head = tail = current = NULL;
}

static void shuffle_playlist(void) {
    int n = count_songs();
    if (n < 2) return;
    Song **arr = (Song **)malloc(sizeof(Song *) * n);
    if (!arr) return;
    int i = 0;
    for (Song *s = head; s; s = s->next) arr[i++] = s;
    for (i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Song *tmp = arr[i]; arr[i] = arr[j]; arr[j] = tmp;
    }
    head = arr[0]; head->prev = NULL;
    for (i = 0; i < n - 1; i++) { arr[i]->next = arr[i+1]; arr[i+1]->prev = arr[i]; }
    tail = arr[n-1]; tail->next = NULL;
    free(arr);
}

static void make_songs_json(char *out, size_t cap) {
    size_t used = 0;
    used += (size_t)snprintf(out + used, cap - used, "{\"songs\":[");
    for (Song *s = head; s && used < cap - 800; s = s->next) {
        char t[400], a[400], u[1200];
        json_escape(s->title, t, sizeof t);
        json_escape(s->artist, a, sizeof a);
        json_escape(s->url, u, sizeof u);
        used += (size_t)snprintf(out + used, cap - used,
            "%s{\"id\":%d,\"title\":\"%s\",\"artist\":\"%s\",\"url\":\"%s\",\"current\":%s}",
            s == head ? "" : ",", s->id, t, a, u, s == current ? "true" : "false");
    }
    char ct[400] = "", ca[400] = "", cu[1200] = "";
    if (current) { json_escape(current->title, ct, sizeof ct); json_escape(current->artist, ca, sizeof ca); json_escape(current->url, cu, sizeof cu); }
    char current_json[100] = "null";

if (current) {
    snprintf(current_json, sizeof current_json,
             "{\"id\":%d}", current->id);
}

snprintf(out + used, cap - used,
         "],\"count\":%d,\"current\":%s}",
         count_songs(), current_json);
    /* Current song is also marked in the songs array; frontend uses that flag. */
    (void)ct; (void)ca; (void)cu;
}

static void send_response(socket_t client, const char *status, const char *type, const char *body) {
    char header[512];
    size_t len = strlen(body);
    snprintf(header, sizeof header,
        "HTTP/1.1 %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %zu\r\n"
        "Access-Control-Allow-Origin: *\r\nConnection: close\r\n\r\n",
        status, type, len);
    send(client, header, (int)strlen(header), 0);
    send(client, body, (int)len, 0);
}

static int send_all(socket_t client, const char *data, size_t length) {
    while (length > 0) {
        int chunk = length > 16384 ? 16384 : (int)length;
        int sent = send(client, data, chunk, 0);
        if (sent <= 0) return 0;
        data += sent;
        length -= (size_t)sent;
    }
    return 1;
}

/* Serve MP3 files from the project's music folder. Supports HTTP byte ranges
   so browser audio controls can seek within a song. */
static void serve_audio(socket_t client, const char *path, const char *request) {
    const char *name = path + 7; /* Skip "/music/". */
    if (!*name || name[0] == '.' || strstr(name, "..")) {
        send_response(client, "400 Bad Request", "text/plain", "Invalid audio filename");
        return;
    }
    for (const char *p = name; *p; p++) {
        if (!isalnum((unsigned char)*p) && *p != '-' && *p != '_' && *p != '.') {
            send_response(client, "400 Bad Request", "text/plain", "Invalid audio filename");
            return;
        }
    }

    char full[512];
    snprintf(full, sizeof full, "music/%s", name);
    FILE *f = fopen(full, "rb");
    if (!f) {
        send_response(client, "404 Not Found", "text/plain", "MP3 file not found in the music folder");
        return;
    }

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        send_response(client, "500 Internal Server Error", "text/plain", "Could not read audio file");
        return;
    }
    long file_size = ftell(f);
    if (file_size <= 0) {
        fclose(f);
        send_response(client, "404 Not Found", "text/plain", "Audio file is empty");
        return;
    }

    long start = 0;
    long end = file_size - 1;
    int partial = 0;
    const char *range = strstr(request, "Range: bytes=");
    if (range) {
        range += strlen("Range: bytes=");
        long parsed_start = 0, parsed_end = file_size - 1;
        int fields = sscanf(range, "%ld-%ld", &parsed_start, &parsed_end);
        if (fields >= 1) {
            start = parsed_start;
            end = fields == 2 ? parsed_end : file_size - 1;
            partial = 1;
        }
    }

    if (start < 0 || start >= file_size || end < start) {
        char header[256];
        int hlen = snprintf(header, sizeof header,
            "HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */%ld\r\n"
            "Content-Length: 0\r\nConnection: close\r\n\r\n", file_size);
        send_all(client, header, (size_t)hlen);
        fclose(f);
        return;
    }
    if (end >= file_size) end = file_size - 1;

    long content_length = end - start + 1;
    char header[512];
    int hlen;
    if (partial) {
        hlen = snprintf(header, sizeof header,
            "HTTP/1.1 206 Partial Content\r\nContent-Type: audio/mpeg\r\n"
            "Accept-Ranges: bytes\r\nContent-Range: bytes %ld-%ld/%ld\r\n"
            "Content-Length: %ld\r\nConnection: close\r\n\r\n",
            start, end, file_size, content_length);
    } else {
        hlen = snprintf(header, sizeof header,
            "HTTP/1.1 200 OK\r\nContent-Type: audio/mpeg\r\n"
            "Accept-Ranges: bytes\r\nContent-Length: %ld\r\n"
            "Connection: close\r\n\r\n", content_length);
    }

    if (!send_all(client, header, (size_t)hlen) || fseek(f, start, SEEK_SET) != 0) {
        fclose(f);
        return;
    }

    char buffer[16384];
    long remaining = content_length;
    while (remaining > 0) {
        size_t wanted = remaining > (long)sizeof buffer ? sizeof buffer : (size_t)remaining;
        size_t n = fread(buffer, 1, wanted, f);
        if (n == 0 || !send_all(client, buffer, n)) break;
        remaining -= (long)n;
    }
    fclose(f);
}

static void serve_file(socket_t client, const char *path) {
    char full[512];
    if (strcmp(path, "/") == 0) snprintf(full, sizeof full, "frontend/index.html");
    else if (strcmp(path, "/style.css") == 0) snprintf(full, sizeof full, "frontend/style.css");
    else if (strcmp(path, "/app.js") == 0) snprintf(full, sizeof full, "frontend/app.js");
    else { send_response(client, "404 Not Found", "text/plain", "Not found"); return; }
    FILE *f = fopen(full, "rb");
    if (!f) { send_response(client, "404 Not Found", "text/plain", "File not found. Run server from the project folder."); return; }
    char data[20000]; size_t n = fread(data, 1, sizeof(data)-1, f); fclose(f); data[n] = '\0';
    const char *type = strstr(full, ".css") ? "text/css" : strstr(full, ".js") ? "application/javascript" : "text/html";
    send_response(client, "200 OK", type, data);
}

static void handle_client(socket_t client) {
    char req[BUF_SIZE];
    int received = recv(client, req, sizeof(req)-1, 0);
    if (received <= 0) return;
    req[received] = '\0';

    char method[12] = "", path[256] = "";
    sscanf(req, "%11s %255s", method, path);
    char *body = strstr(req, "\r\n\r\n");
    body = body ? body + 4 : req + received;
    char *query = strchr(path, '?');
    char query_copy[256] = "";
    if (query) { snprintf(query_copy, sizeof query_copy, "%s", query + 1); *query = '\0'; }

    char response[24000];
    if (strcmp(method, "GET") == 0 && strncmp(path, "/music/", 7) == 0) {
        serve_audio(client, path, req);
    } else if (strcmp(method, "GET") == 0 && strncmp(path, "/api/", 5) != 0) {
        serve_file(client, path);
    } else if (strcmp(path, "/api/songs") == 0) {
        make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/add") == 0 && strcmp(method, "POST") == 0) {
        char title[160], artist[160], url[600];
        get_param(body, "title", title, sizeof title);
        get_param(body, "artist", artist, sizeof artist);
        get_param(body, "url", url, sizeof url);
        if (!title[0] || !artist[0]) send_response(client, "400 Bad Request", "application/json", "{\"error\":\"Enter both song title and artist.\"}");
        else { add_song(title, artist, url); make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response); }
    } else if (strcmp(path, "/api/delete") == 0 && strcmp(method, "POST") == 0) {
        char idbuf[30]; get_param(body, "id", idbuf, sizeof idbuf); delete_song(atoi(idbuf));
        make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/next") == 0 || strcmp(path, "/api/prev") == 0) {
        if (current) {
            if (strcmp(path, "/api/next") == 0) current = current->next ? current->next : head;
            else current = current->prev ? current->prev : tail;
        }
        make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/select") == 0 && strcmp(method, "POST") == 0) {
        char idbuf[30]; get_param(body, "id", idbuf, sizeof idbuf);
        Song *s = find_id(atoi(idbuf)); if (s) current = s;
        make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/shuffle") == 0 && strcmp(method, "POST") == 0) {
        shuffle_playlist(); make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/clear") == 0 && strcmp(method, "POST") == 0) {
        clear_playlist(); make_songs_json(response, sizeof response); send_response(client, "200 OK", "application/json", response);
    } else if (strcmp(path, "/api/search") == 0) {
        char q[160], escaped[400]; get_param(query_copy, "q", q, sizeof q);
        json_escape(q, escaped, sizeof escaped);
        snprintf(response, sizeof response, "{\"results\":[");
        int first = 1;
        for (Song *s = head; s; s = s->next) {
            if (strstr(s->title, q) || strstr(s->artist, q)) {
                char t[400], a[400]; json_escape(s->title,t,sizeof t); json_escape(s->artist,a,sizeof a);
                size_t used = strlen(response);
                snprintf(response+used, sizeof(response)-used, "%s{\"id\":%d,\"title\":\"%s\",\"artist\":\"%s\"}", first ? "" : ",", s->id,t,a);
                first = 0;
            }
        }
        strcat(response, "]}"); send_response(client, "200 OK", "application/json", response);
    } else {
        send_response(client, "404 Not Found", "application/json", "{\"error\":\"Unknown endpoint.\"}");
    }
}

int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        puts("Winsock startup failed.");
        return 1;
    }
#endif

    srand((unsigned int)time(NULL));

    socket_t server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        puts("Could not create socket.");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               (const char *)&opt, sizeof opt);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    int port = DEFAULT_PORT;
    char *env_port = getenv("PORT");

    if (env_port != NULL) {
        port = atoi(env_port);
    }

    if (port <= 0 || port > 65535) {
        port = DEFAULT_PORT;
    }

    addr.sin_port = htons((unsigned short)port);

    if (bind(server, (struct sockaddr *)&addr, sizeof addr) == SOCKET_ERROR ||
        listen(server, 10) == SOCKET_ERROR) {
        printf("Could not bind/listen on port %d.\n", port);
        CLOSESOCKET(server);
        return 1;
    }

    printf("Music Playlist Manager is running on port %d\n", port);

    while (1) {
        socket_t client = accept(server, NULL, NULL);
        if (client != INVALID_SOCKET) {
            handle_client(client);
            CLOSESOCKET(client);
        }
    }

    clear_playlist();
    CLOSESOCKET(server);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
