# AutoSearch Engine

A high-performance C++ search engine core focusing on advanced string matching, typo tolerance, and caching algorithms.

## Core Features

- **Trie Data Structure**: Fast prefix-based search and auto-completion.
- **BK-Tree**: Efficient approximate string matching using Levenshtein distance for spelling corrections.
- **QWERTY Spatial Weighted DP**: Intelligently corrects typos by calculating spatial distances between characters on a standard QWERTY keyboard.
- **Thread-Safe LRU Cache**: Delivers O(1) latency for recurring queries, fully thread-safe for concurrent API access.
- **HTTP REST API**: Includes a lightweight built-in C++ web server (on port 8080).
- **Interactive CLI Mode**: Built-in benchmark tools to test latency, cache hits, and spatial rankings right in your terminal.

## Project Structure

- `main.cpp`: Entry point, automated tests, CLI, and HTTP server orchestrator.
- `search_engine.hpp`: The core engine wrapping the Trie, BK-Tree, and LRU Cache into a unified interface.
- `trie.hpp`: Prefix tree implementation.
- `bk_tree.hpp`: BK-tree implementation.
- `qwerty_spatial.hpp`: Keyboard-aware spatial distance algorithm.
- `lru_cache.hpp`: Thread-safe LRU caching.
- `http_server.hpp`: Simple C++ HTTP server.
- `web_ui/`: Frontend interface.
- `dataset.txt`: Dictionary of words used for indexing.
- `Dockerfile` & `docker-compose.yml`: Containerization setup.

## Getting Started

### Using Docker
The easiest way to get everything running:
```bash
docker-compose up --build
```
This spins up the backend and serves the Web UI.

### Building Natively (C++)
You can also compile the source directly if you have a C++17 compatible compiler:
```bash
g++ main.cpp -o autosearch -pthread -std=c++17
./autosearch
```
Once it starts, you can select whether to run the Interactive Benchmark CLI or start the HTTP API server.

## How It Works
When you launch the engine, it loads `dataset.txt` into memory, populating both the Trie and the BK-Tree. 
When a search query comes in:
1. The engine checks the **thread-safe LRU cache**. If it's a hit, it returns immediately.
2. On a miss, it queries the **Trie** for exact prefix matches.
3. It simultaneously queries the **BK-Tree** for approximate matches to handle typos.
4. Results are scored and ranked using a composite score that incorporates the **QWERTY spatial distance**, prioritizing suggestions that are physically closer on the keyboard (e.g., typing "gut" instead of "hut").
