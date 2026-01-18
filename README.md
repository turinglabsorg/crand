# True Random Number Generator (C)

A C-based true random number generator using Linux's `/dev/urandom` device, available as both a **CLI tool** and a **REST API server**.

---

## Table of Contents

- [CLI Tool](#cli-tool)
  - [Prerequisites](#prerequisites)
  - [Building](#building)
  - [Usage](#usage)
  - [Examples](#examples)
- [REST API Server](#rest-api-server)
  - [Building the API](#building-the-api)
  - [Running the Server](#running-the-server)
  - [API Endpoints](#api-endpoints)
- [Docker](#-docker)
  - [Quick Start with Docker Compose](#quick-start-with-docker-compose)
  - [Build & Run with Docker](#build--run-with-docker)
- [How It Works](#how-it-works)
- [License](#license)

---

# CLI Tool

A simple command-line tool that generates **true random numbers** using Linux's `/dev/urandom` device.

## Prerequisites

On **Manjaro Linux**, you need `gcc` (should be pre-installed). If not:

```bash
sudo pacman -S gcc
```

## Building

```bash
gcc -o random random.c -Wall
```

## Usage

```bash
./random [OPTIONS]
```

### Options

| Option | Description |
|--------|-------------|
| `-c, --count N` | Generate N random numbers (default: 10) |
| `-r, --range MIN MAX` | Generate numbers in range [MIN, MAX] |
| `-f, --float` | Generate floating-point numbers in [0.0, 1.0) |
| `-b, --bytes N` | Generate N random bytes (hexadecimal output) |
| `-h, --help` | Show help message |

## Examples

```bash
# Generate 10 random 32-bit integers (default)
./random

# Generate 5 random integers
./random -c 5

# Generate 5 random numbers between 1 and 100
./random -c 5 -r 1 100

# Generate 5 random floating-point numbers
./random -c 5 -f

# Generate 32 random bytes (useful for keys/tokens)
./random -b 32
```

### Sample Output

```
$ ./random -c 5 -r 1 100
Generating 5 true random numbers:

[1] 73
[2] 12
[3] 89
[4] 45
[5] 67


$ ./random -b 16
Random bytes (16):
a3f8e2b1c4d7905612fe34ab89cd0123
```

---

# REST API Server

A full-featured REST API that exposes the random number generator over HTTP.

## Building the API

### Prerequisites

Install the Ulfius HTTP framework:

```bash
sudo pacman -S ulfius
```

### Compile

```bash
gcc -o random_api random_api.c -lulfius -ljansson -Wall
```

## Running the Server

```bash
# Start on default port (8080)
./random_api

# Start on custom port
./random_api -p 3000
```

## API Endpoints

### `GET /` - API Information

Returns API info and available endpoints.

```bash
curl http://localhost:8080/
```

**Response:**
```json
{
  "name": "Random Number Generator API",
  "version": "1.0.0",
  "description": "Generate true random numbers using /dev/urandom",
  "endpoints": [
    "GET /",
    "GET /random?count=N&min=MIN&max=MAX&format=json|text",
    "GET /random/bytes?count=N",
    "GET /health"
  ]
}
```

---

### `GET /random` - Generate Random Numbers

Generate random integers with optional parameters.

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `count` | int | 10 | Number of values (max: 10000) |
| `min` | int | 0 | Minimum value |
| `max` | int | 4294967295 | Maximum value |
| `format` | string | json | Output format: `json` or `text` |

**Examples:**

```bash
# Get 10 random numbers (default)
curl http://localhost:8080/random

# Get 5 random numbers between 1 and 100
curl "http://localhost:8080/random?count=5&min=1&max=100"

# Get plain text output
curl "http://localhost:8080/random?count=5&format=text"
```

**JSON Response:**
```json
{
  "count": 5,
  "min": 1,
  "max": 100,
  "numbers": [42, 87, 13, 56, 91]
}
```

---

### `GET /random/bytes` - Generate Random Bytes

Generate random bytes in hexadecimal format.

| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| `count` | int | 32 | Number of bytes (max: 1024) |

**Examples:**

```bash
# Get 32 random bytes (256-bit key)
curl http://localhost:8080/random/bytes

# Get 64 random bytes (512-bit key)
curl "http://localhost:8080/random/bytes?count=64"
```

**Response:**
```json
{
  "bytes": 32,
  "hex": "a3f8e2b1c4d7905612fe34ab89cd0123456789abcdef0123456789abcdef0123"
}
```

---

### `GET /health` - Health Check

Returns server health status.

```bash
curl http://localhost:8080/health
```

**Response:**
```json
{
  "status": "healthy",
  "random_source": "/dev/urandom"
}
```

---

# 🐳 Docker

Run the API server in a container without installing any dependencies locally.

## Quick Start with Docker Compose

```bash
# Build and start the container
docker compose up -d

# View logs
docker compose logs -f

# Stop the container
docker compose down
```

## Build & Run with Docker

```bash
# Build the image
docker build -t random-api .

# Run the container
docker run -d -p 8080:8080 --name random-api random-api

# Run on a different port (e.g., 3000)
docker run -d -p 3000:8080 --name random-api random-api

# Stop and remove the container
docker stop random-api && docker rm random-api
```

## Docker Files

| File | Description |
|------|-------------|
| `Dockerfile` | Multi-stage build using Debian Bookworm |
| `docker-compose.yml` | Easy container management with health checks |
| `.dockerignore` | Excludes unnecessary files from build context |

## Test the Container

```bash
# Check if running
curl http://localhost:8080/health

# Get random numbers
curl "http://localhost:8080/random?count=5&min=1&max=100"

# Get random bytes for a 256-bit key
curl http://localhost:8080/random/bytes
```

---

# How It Works

The program reads random bytes directly from `/dev/urandom`, which is a special file in Linux that provides access to the kernel's cryptographically secure pseudorandom number generator (CSPRNG). This CSPRNG is seeded from hardware events like:

- Keyboard and mouse input timing
- Disk I/O timing
- Network packet arrival times
- Hardware random number generators (if available)

This makes the numbers **true random** (as opposed to pseudorandom from algorithms like `rand()`).

## Why `/dev/urandom` instead of `/dev/random`?

- `/dev/random` blocks when it thinks entropy is low, which can cause hangs
- `/dev/urandom` never blocks and is equally secure for all practical purposes
- Modern Linux kernels (5.6+) treat them almost identically

---

## Project Structure

```
c-rand/
├── random.c           # CLI tool source
├── random_api.c       # REST API server source
├── Dockerfile         # Docker build configuration
├── docker-compose.yml # Docker Compose configuration
├── .dockerignore      # Docker build exclusions
└── README.md          # This documentation
```

---

## License

MIT License - Feel free to use and modify!
