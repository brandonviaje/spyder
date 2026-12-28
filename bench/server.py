"""Local test site for benchmarks: every page takes DELAY ms to respond.

Usage: python3 bench/server.py [port] [delay_ms] [pages]
"""
import asyncio
import sys

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8099
DELAY = (float(sys.argv[2]) if len(sys.argv) > 2 else 50) / 1000
PAGES = int(sys.argv[3]) if len(sys.argv) > 3 else 100_000
FILLER = "<p>" + "some page text " * 1300 + "</p>"  # about 20 KB


def page(path):
    try:
        i = int(path.rsplit("P", 1)[1])
    except (IndexError, ValueError):
        return None
    links = "".join(
        f'<a href="/wiki/P{j}">next</a>'
        for j in range(10 * i + 1, 10 * i + 11)
        if j < PAGES
    )
    return f"<title>Page {i}</title>{links}{FILLER}".encode()


async def handle(reader, writer):
    try:
        while True:
            request = await reader.readuntil(b"\r\n\r\n")
            await asyncio.sleep(DELAY)
            body = page(request.split(b" ", 2)[1].decode())
            status = "200 OK" if body else "404 Not Found"
            body = body or b"not found"
            writer.write(
                f"HTTP/1.1 {status}\r\nContent-Type: text/html\r\n"
                f"Content-Length: {len(body)}\r\n\r\n".encode() + body
            )
            await writer.drain()
    except (asyncio.IncompleteReadError, ConnectionError):
        pass
    finally:
        writer.close()


async def main():
    server = await asyncio.start_server(handle, "127.0.0.1", PORT, backlog=1024)
    async with server:
        await server.serve_forever()


try:
    asyncio.run(main())
except KeyboardInterrupt:
    pass
