# Key-Value Store Server and Client

This project implements a simple key-value store with a TCP server and client.

## Compilation

```bash
make
```

This will create two executables: `kv-server` and `kv-client`.

## Usage

### Server

```bash
./kv-server <IP> <port>
```

Example:
```bash
./kv-server 127.0.0.1 8080
```

The server will:
- Listen on the specified IP and port
- Handle one client at a time
- Maintain key-value pairs in memory
- Persist data across different client connections

### Client

#### Interactive Mode

```bash
./kv-client interactive
```

Available commands in interactive mode:
- `connect <server-ip> <server-port>` - Connect to a KV server
- `disconnect` - Disconnect from the current server
- `create <key> <value-size> <value>` - Create a new key-value pair
- `read <key>` - Read the value for a key
- `update <key> <value-size> <value>` - Update an existing key's value
- `delete <key>` - Delete a key-value pair
- `quit` - Exit the client

#### Batch Mode

```bash
./kv-client batch <filename>
```

Example:
```bash
./kv-client batch test_commands.txt
```

The batch file should contain one command per line.

## Protocol

The client and server communicate using a simple binary protocol:
- Message header contains command type, key, and value size
- Values are sent as raw bytes following the header
- All integers are sent in network byte order

## Features

- Dynamic memory allocation for values of arbitrary length
- Error handling for various failure scenarios
- Support for concurrent operations (one client at a time)
- Persistent key-value store across client sessions
- Both interactive and batch operation modes

## Example Session

1. Start the server:
   ```bash
   ./kv-server 127.0.0.1 8080
   ```

2. Start the client in interactive mode:
   ```bash
   ./kv-client interactive
   ```

3. Connect to the server and perform operations:
   ```
   kv> connect 127.0.0.1 8080
   OK
   kv> create 1 5 hello
   OK
   kv> read 1
   hello
   kv> update 1 5 world
   OK
   kv> read 1
   world
   kv> delete 1
   OK
   kv> disconnect
   OK
   kv> quit
   ```
