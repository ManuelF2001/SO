# Document Indexing Server (C, POSIX)

Group project for the **Operating Systems** course (BSc in Software Engineering, University of Minho).

A client-server program that indexes text documents and searches them by keyword. Client and server talk over
**named pipes (FIFOs)**; the server uses **child processes** to run searches in parallel and keeps a **cache** of
documents in memory.

## Client commands

```bash
./bin/dclient -a "<title>" "<authors>" "<year>" "<path>"   # index a document, returns its id
./bin/dclient -c <id>                                     # show a document's metadata
./bin/dclient -d <id>                                     # remove a document from the index
./bin/dclient -l <id> "<keyword>"                         # count lines containing a keyword
./bin/dclient -s "<keyword>" [n_processes]                # ids of all documents containing the keyword
./bin/dclient -f                                          # shut the server down
```

## Build and run

```bash
make
./bin/dserver <documents_folder> <cache_size>
```

## Performance test

`performance_test.sh` starts the server, runs keyword searches with different numbers of processes and writes the
times to `performance.csv`.

## Layout

- `src/dserver.c`: server (FIFO loop, forking, cache)
- `src/dclient.c`: client
- `src/document.c`, `include/`: document model
- `SO.pdf`: project report (Portuguese)
