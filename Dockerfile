FROM gcc:14

WORKDIR /app

COPY server.c .
COPY music ./music

RUN gcc -O2 server.c -o playlist_server

CMD ["./playlist_server"]
