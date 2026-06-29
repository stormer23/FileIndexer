# Memory-Efficient Versioned File Indexer

A high-performance, memory-constrained versioned file indexer built in C++. This system incrementally processes large text files using a fixed-size buffer to construct a case-insensitive, word-level index without loading the entire file into memory. It supports managing multiple file versions and running analytical queries such as word frequencies, top-K frequent words, and delta differences between versions.

---

## Key Features

* **Memory-Bounded Indexing:** Enforces strict memory constraints by reading and processing files in granular chunks.
* **Version Control:** Supports tracking and querying multiple index versions simultaneously.
* **Advanced Analytics:** In-memory query processor to find frequencies, top-K elements, and version discrepancies.
* **Robust Error Handling:** Features a custom exception framework to handle edge cases like boundary-split words, missing files, and invalid configurations.

---

##  Design and Architecture

The system strictly follows Object-Oriented Design (OOD) principles, isolating responsibilities into four distinct core classes:

### 1. `BufferReader`
Handles low-level physical file I/O by reading data in chunks. It strictly enforces memory constraints, validating that the buffer size remains between **256 KB and 1024 KB**.

### 2. `Tokenizer`
Processes raw character buffers into valid alphanumeric, case-insensitive tokens. It includes specialized lookahead/state logic to seamlessly reconstruct words that are split across buffer boundaries.

### 3. `VersionedIndex`
Manages the internal inverted index (mapping unique words to frequency counts) for specific version identifiers. Memory usage scales strictly with the number of *unique* words rather than the total size of the source file.

### 4. `QueryProcessor`
An abstract base class that defines the execution interface for analytical operations.
