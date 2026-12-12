# Development roadmap

SmartFinder will be developed incrementally. Each milestone delivers working functionality that can be tested before moving on. The roadmap defines the development order, not deadlines. It can change as new technical dependencies or findings emerge.

## Milestones

| Milestone | Scope and deliverable |
| --- | --- |
| M1 – Core infrastructure | Dynamic arrays, hash tables, file and directory storage, filesystem traversal, metadata extraction and basic error handling. A working in-memory file catalogue. |
| M2 – Basic Fast Search | Filename and path matching, filtering, rule-based ranking, sorting and CLI interaction. A functional filename search engine. |
| M3 – Basic Smart Search | Plain-text extraction, tokenisation, vocabulary, positional inverted index, keyword and phrase matching. A functional content search engine. |
| M4 – Basic persistence | Save and load the initial indexes without rebuilding them on every run. |
| M5 – Statistical relevance | TF, TF-IDF, BM25, proximity and ranking evaluation. Compare relevance algorithms against the initial keyword search. |
| M6 – Contextual similarity | Corpus processing, sparse context vectors, cosine similarity, related-word storage and query expansion. Compare equal treatment with weighted expansion and other scoring approaches as needed. |
| M7 – Extended document support | PDF and DOCX, then PPTX and XLSX, followed by other supported structured formats. Snippets and page or line references where available. |
| M8 – System integration | Automatic index updates, startup reconciliation, configuration, indexing scopes and recovery from missed filesystem events. |
| M9 – Performance optimisation | Alternative search algorithms, memory improvements, index compression, multithreading where useful and large-scale comparisons. |
| M10 – GUI and distribution | Desktop interface, live results, search tabs, previews, file actions, settings, packaging and distribution. |

Basic functionality comes before extensive optimisation. Both engines will be working before we spend significant time optimising either one. Basic persistence is introduced early enough to avoid repeated indexing during larger Smart Search experiments. The GUI comes after the core engines are established.

## Development cycle

For each component:

1. Understand the problem and compare relevant approaches.
2. Define the implementation and its interface.
3. Implement and test the component in C.
4. Benchmark where meaningful and evaluate the results.
5. Review the changes, update documentation and merge.

Each milestone ends with correctness testing and relevant performance or search quality evaluation. Problems affecting correctness should be addressed before building dependent functionality. Optimisation opportunities can be recorded for later work.

## Testing

Start with standard C assertions, simple test runners and CTest. Assertions must remain enabled in test builds. Introduce more specialised tools if the initial approach is insufficient, particularly for memory errors or concurrency.

- Unit tests cover individual functions and data structures, including edge cases.
- Integration tests verify interactions between components, such as filesystem discovery and metadata storage.
- System tests verify complete search behaviour against known inputs and expected results.

Tests should cover empty inputs, allocation failures where practical, invalid or inaccessible files, index updates and other relevant failure cases. Test cases will be developed alongside the implementation.

## Performance benchmarking

Keep benchmark programs separate from correctness tests in `benchmarks/`. Use high-resolution timers such as Windows `QueryPerformanceCounter`, with results recorded in CSV or another simple format. Python may be used for analysis and visualisation outside the application.

Use controlled synthetic datasets and representative real-world datasets. Suggested file counts range from 1,000 to 1,000,000, with larger stress tests where practical. These are test sizes, not application limits.

Measure the metrics relevant to each component: indexing and search time, update latency, startup time, throughput, peak RAM, CPU use, disk consumption and scalability. For comparable measurements, use the same datasets, optimised builds, repeated runs and consistent conditions. Record hardware, compiler settings and dataset characteristics. Use median and 95th-percentile latency where appropriate, and distinguish cold-cache from warm-cache measurements when relevant.

Retain baseline results so future implementations can be compared against earlier versions. Compare against Windows Search and Everything using equivalent workloads and clearly defined indexing scopes where possible. Numerical performance targets will be established after baseline measurements.

## Search quality evaluation

Use predefined queries, documents and expected relevance judgments to evaluate retrieval and ranking. For Fast Search, expected matching files can usually be determined directly. Smart Search requires relevance judgments because a document can be relevant without containing the exact query terms.

Use precision, recall and F1-score for retrieval quality, and NDCG for ranking quality. Define the evaluation cutoffs and relevance criteria when implementing the tests. Keep evaluation datasets consistent across algorithm comparisons and separate development queries from final evaluation queries where possible.

Compare exact keyword retrieval, statistical ranking and contextual similarity independently. More complex algorithms should demonstrate a useful improvement before replacing simpler implementations.

## GitHub workflow

Use GitHub Milestones for the roadmap and Issues for concrete development tasks. Create issues as each milestone approaches rather than planning every implementation task in advance.

Follow GitHub Flow: create a short-lived branch for an issue, implement and test the changes, open a pull request, review and merge into `main`, then close the issue and delete the branch. Keep commits and pull request descriptions concise and meaningful.

GitHub Actions should check builds, compiler warnings and automated tests as the project develops. Run performance benchmarks locally under controlled conditions rather than relying on shared CI runners for timing comparisons.

Maintain `README.md`, `docs/requirements.md`, [design.md](design.md) and this roadmap as the project evolves. Documentation should explain decisions, their reasons and important trade-offs without duplicating implementation details or adding unnecessary process.
