# System design

This document describes the initial design of SmartFinder. The aim is to build a correct, usable search engine first, then improve its performance and search quality through testing and experimentation. The choices below are a starting point, not a restriction on future implementations.

## 1. Architecture

SmartFinder has three main layers:

- **Interface:** a CLI during development and a desktop GUI later.
- **Search engines:** Fast Search for filenames, paths and metadata; Smart Search for document content and contextual relevance.
- **Shared infrastructure:** filesystem access, metadata storage, data structures, persistence, configuration and error handling.

The engines maintain separate search indexes but share a single file metadata catalogue. Each indexed file has an internal ID used by both engines. Neither engine depends directly on the other, and shared infrastructure does not depend on either engine. This allows each component to be developed and tested independently.

Fast Search will cover all accessible local drives by default. Smart Search will initially cover supported files in selected directories, with configurable indexing scopes and exclusions. Both engines will work locally without external AI services or cloud processing.

## 2. Data representation

Each file record initially contains:

| Field | Representation |
| --- | --- |
| File ID | `uint32_t` |
| Filename | Dynamically allocated Unicode-compatible string |
| Directory ID | `uint32_t` |
| Extension | String; may later be derived from the filename |
| Size | `uint64_t`, in bytes |
| Creation time | `uint64_t` |
| Modification time | `uint64_t` |

Directory paths are stored separately. Files in the same directory reference the same directory ID rather than storing repeated copies of the path. Full paths can be reconstructed when needed. This reduces memory use and avoids repeated path lookups during directory traversal.

The exact string encoding, timestamp representation and memory ownership rules will be defined during implementation. Filenames and paths must support Unicode.

## 3. Data structures

| Component | Initial structure | Reason |
| --- | --- | --- |
| File catalogue | Dynamic array with a free list | Direct access by ID and reuse of deleted slots without shifting records |
| Directory catalogue | Dynamic array and hash table | Efficient lookup by both ID and path |
| Vocabulary | Dynamic array and hash table | Efficient lookup by both word ID and normalised word |
| Filename search | Linear scan of file records | Simple baseline without an additional filename index |
| Content index | Positional inverted index | Efficient keyword retrieval, term frequencies and phrase matching |
| Word similarities | Sparse adjacency lists | Store useful word relationships without a dense all-pairs matrix |
| Search results | Dynamic array and sorting | Simple retrieval and ranking baseline |

File IDs correspond to array slots. When a file is removed, its index references must be removed before its slot can be reused. A stack of free IDs allows insertion into available slots without changing the IDs of other files.

For directories and vocabulary, the hash table maps a string to its ID, while the array stores the associated record. The hash table can reference the existing string rather than storing a second copy, provided its lifetime is managed correctly. The same hash table implementation can be reused across modules.

The inverted index maps each word ID to a posting list containing file IDs, term frequencies and token positions. Dynamic arrays will be used for postings and positions initially. Positions enable phrase and proximity searches. Compression can be explored later.

Word similarity lists contain related word IDs and their scores. Only useful relationships are retained; the number of neighbours and selection criteria will be determined experimentally. The intermediate context statistics used to calculate these scores are separate from the final similarity lists.

## 4. Algorithms

### Fast Search

- Use iterative depth-first traversal with an explicit stack to discover files. Handle inaccessible directories and avoid circular traversal through symbolic links, junctions and other filesystem irregularities.
- Start with a case-insensitive linear scan over in-memory filenames and paths. Rank exact basename matches (excluding the extension) above prefix, substring and path matches.
- Apply metadata filters directly. Sort by relevance or the user's selected metadata field; dates do not influence relevance by default.
- Evaluate incremental search, n-gram indexes, tries, sorted indexes and suffix arrays if benchmarks justify them. Comparisons should account for short and long queries, different match types, memory use and index update costs.
- Start by sorting all matching results. Evaluate a bounded min-heap later if retrieving the highest-ranked K results is a performance bottleneck.

### Smart Search

**Text processing.** Start with a rule-based tokenizer and Unicode-aware normalisation. Retain normalised words and their positions, including common stop words, to support exact and phrase searches. Preserve or retrieve original text for snippets. Source code may need different tokenisation rules from prose. Evaluate Porter stemming as an additional matching mechanism rather than replacing the original vocabulary. Lemmatisation may be considered later. Common words can be downweighted or excluded from specific statistical calculations without removing them from the searchable index.

**Content retrieval.** Use the positional inverted index to retrieve matching documents and check whether query terms appear consecutively or close to each other. Start with plain text and source files before introducing more complex document formats.

**Statistical relevance.** Implement term frequency (TF), TF-IDF and BM25 progressively, comparing their ranking quality and execution time. These approaches account for different combinations of term frequency, document frequency and document length. BM25 is an initial candidate for more advanced ranking, not a predetermined winner. Proximity can be incorporated and evaluated separately.

**Word similarity.** Build a statistical word model from a large English text corpus. Start with sparse word-context vectors derived from co-occurrence statistics and compare them using cosine similarity. Context definition, weighting, vocabulary selection and efficient neighbour computation will be designed when this component is implemented. Store the resulting useful relationships in sparse lists for fast query-time lookup. More advanced approaches such as dimensionality reduction or self-trained embeddings may be explored if justified. The initial model will be distributed locally; adaptation to indexed documents can be investigated later.

**Query expansion.** Retrieve related terms and search for them alongside the original query. The first implementation treats original and related terms equally as an experimental baseline. Next, introduce similarity-based weights in the relevance score and compare the results. Separate exact and contextual scoring is another possible experiment. Expansion thresholds, limits and score combinations will be chosen based on search quality rather than fixed in advance.

### Index updates and persistence

Start with manual refresh and rescanning. Add basic index save/load once both engines have working initial indexes. Later, use Windows filesystem change notifications (for example, `ReadDirectoryChangesW`) for automatic updates, with reconciliation at startup and when notifications are missed. Evaluate the NTFS USN Journal during optimisation if it provides sufficient benefit.

Updates should affect only the relevant metadata and index entries where possible. A rename should not require content extraction again when the file's identity and unchanged content can be established. Modified content must be reindexed, and deleted files must be removed from both engines' indexes. Exact persistence formats and recovery mechanisms will be defined during development.

### Error handling

Inaccessible, unsupported, corrupt or password-protected files should not stop indexing. Retain metadata where possible, skip unavailable content and record relevant errors locally. Handle files that change during indexing, disconnected drives and unusually large files without compromising index consistency.

## 5. Source code organisation

The directory structure follows the architecture. All C source files are kept in `src/` and headers in `include/`, with matching subdirectories. Directories are introduced as needed rather than created in advance.

```text
src/
    main.c
    common/
        data_structures/
        filesystem/
        metadata/
        persistence/
        utilities/
    fast_search/
    smart_search/
        extraction/
        text_processing/
        indexing/
        similarity/
        ranking/
    interface/
include/               # Mirrors src/ for headers
tests/                 # Correctness tests
benchmarks/            # Performance and quality experiments
docs/                  # Project documentation
```

The project uses C17, CMake and native Windows APIs where appropriate. Core data structures and search algorithms will be implemented in C. External libraries may be used where implementing a complex format or platform capability ourselves offers little benefit, such as document extraction.

See [roadmap.md](roadmap.md) for the development order and evaluation workflow.
