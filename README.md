<div align="center">

# spyder 

<img src="https://omori.wiki/images/thumb/0/0c/Something_Spiders.gif/200px-Something_Spiders.gif" width="400">

> A high-performance web crawler written in C++17, utilizing MongoDB as a scalable web archive. 

**spyder** is designed for high-throughput web scraping and archiving. It successfully crawled and archived over **50,000 pages** from Wikipedia (focused on Computer Science) while maintaining an active frontier of over **4,000,000+ unique URLs**.

</div>

---

## Achievements
* **Massive Scale**: Handled a frontier queue of 4.19M+ unique URLs.
* **High Throughput**: Successfully archived 50,000+ Wikipedia documents directly into MongoDB.
* **Search Integration**: Fully queryable archive database, complete with a custom Search Tester UI to rank and retrieve documents using `$search`.

---

## Performance & System Stats

### Engine Throughput
The C++17 engine ensures rapid, non-blocking ingestion of web pages. Here is a look at the throughput during the 50k document crawl:

<img src="assets/stats_total_pages.png" alt="C++ Engine Throughput" width="600">

### Crawler CLI & Stats
Live crawler statistics showing the flush to MongoDB and the URL frontier scale.

<img src="assets/wikipedia-crawler.png" alt="Crawler CLI Stats" width="600">

---

## Async Fetching

One thread runs every request through `epoll` and `curl_multi`, and a thread pool parses and stores the pages.

Fetching from a local server where every page takes 50 ms to respond (median of 3 runs):

| Fetcher | Pages/second |
|---|---|
| Blocking, 8 threads | 155 |
| Blocking, 64 threads | 1,080 |
| Async, 1 thread, 64 connections | 1,235 |
| Async, 1 thread, 256 connections | **4,786** |

These are local benchmark numbers. On real sites the crawler is limited to 5 requests per second by default.

```bash
python3 bench/server.py 8099 50                             # terminal 1
./build/fetch_bench http://127.0.0.1:8099 async 256 8000    # terminal 2
```

## Usage

```bash
cmake -S . -B build && cmake --build build
./build/spyder <number_of_pages> [seed_url] [requests_per_second]
ctest --test-dir build
```

Set `MONGODB_URI` to choose the database. A rate of `0` removes the limit, so only use it on your own server.

---

## Search Tester UI

To prove the validity of the archived data, the MongoDB archive is connected to a Search Tester interface, allowing for rapid, scored querying of the dataset.

**Query: "Computer Science"**<br>
<img src="assets/search-test1.png" alt="Search Tester - Computer Science" width="600">

**Query: "Artificial Intelligence"**<br>
<img src="assets/search-test2.png" alt="Search Tester - Artificial Intelligence" width="600">

<details>
<summary><b>View More Search Queries</b></summary>
<br>

**Query: "Systems"**<br>
<img src="assets/search-test4.png" alt="Search Tester - Software Engineer" width="600">

**Query: "Software Engineer"**<br>
<img src="assets/search-test3.png" alt="Search Tester - Systems" width="600">
</details>

---

## Tech Stack 
<table>
  <tr>
    <td><a href="https://cppreference.com/" target="_blank"><img src="https://upload.wikimedia.org/wikipedia/commons/1/18/ISO_C%2B%2B_Logo.svg" width="60"/></a></td>
    <td><a href="https://cmake.org/" target="_blank"><img src="https://upload.wikimedia.org/wikipedia/commons/thumb/e/ef/CMake_logo.svg/1280px-CMake_logo.svg.png" width="60"/></a></td>
    <td><a href="https://www.mongodb.com/" target="_blank"><img src="https://d2lgmzy8vjj79z.cloudfront.net/mongodb.svg" width="60"/></a></td>
    <td><a href="https://www.python.org/" target="_blank"><img src="https://upload.wikimedia.org/wikipedia/commons/thumb/c/c3/Python-logo-notext.svg/3840px-Python-logo-notext.svg.png" width="60"/></a></td>
  </tr>
</table>

> **System Design Note:** The architecture for this crawler was heavily inspired by the system design principles of Alexa Fazio 💯.
