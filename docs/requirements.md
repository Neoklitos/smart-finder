# SmartFinder — Requirements

## 1. Project overview

SmartFinder is a local file search engine written in C. Its purpose is to provide fast file searching and intelligent content-based searching while maintaining low resource consumption.

The application will have two separate search modes: Fast Search and Smart Search.

## 2. Fast Search

- Search by filename and directory path.
- Support partial and case-insensitive matching.
- Search across accessible local drives.
- Update results as the user types.
- Filter by file type, size, date and location.
- Prioritise exact filename matches, followed by prefix, substring and path matches.
- Support Unicode filenames and paths.

## 3. Smart Search

- Search through file contents.
- Support exact keyword matching and word variations.
- Calculate statistical similarities between words.
- Find relevant files without requiring exact keyword matches.
- Rank results based on relevance.
- Display matching text passages.
- Display page or line numbers where available.
- Recommend related documents.
- Prioritise English for intelligent text processing.

Word relationships will initially be calculated using a large English text dataset. Personalised relationships based on the user's documents will be introduced later.

File dates will not influence relevance scores.

## 4. Indexing

Fast Search will index filenames, paths and metadata across accessible local drives by default.

Smart Search will index the contents of supported files within recommended directories, such as Desktop, Documents and Downloads.

Both indexes will be stored locally and updated when files are created, modified, renamed or deleted.

Initial development will use selected directories and manual refreshing. Real-time monitoring and recovery mechanisms will be introduced later. Advanced Windows indexing mechanisms will be evaluated during optimisation.

## 5. Supported file types

Fast Search will support all file types.

Smart Search will support the following formats:

### Essential
- Plain text (.txt, .md)
- Source code (.c, .h, .cpp, .py, .java, etc.)
- PDF documents (.pdf)
- Word documents (.docx)

### High priority
- PowerPoint presentations (.pptx)
- Excel spreadsheets (.xlsx)

### Medium priority
- .csv, .json, .log, .xml

### Optional
- Images containing text (OCR)

Implementation order may differ from feature priority depending on technical complexity.

## 6. Search results

Both search modes will display:

- Filename
- File path
- File type
- File size
- Modification date

Smart Search will additionally display relevance scores, matching passages and page or line numbers where available.

Users will be able to open files, open containing folders, copy file paths, sort results and preview matching content.

File management operations such as deleting, moving and renaming files are outside the initial scope.

## 7. Configuration

SmartFinder will provide sensible default settings for average users.

Advanced settings will eventually allow users to:

- Select indexing locations.
- Exclude directories.
- Select supported file types.
- Enable full-drive content indexing.
- Configure automatic index updates.

The settings interface will be implemented at a later stage.

## 8. Error handling

- Skip inaccessible files and continue indexing.
- Retain metadata when content extraction fails.
- Index metadata only for password-protected and unsupported files.
- Apply content indexing limits to exceptionally large files.
- Retry files modified during indexing.
- Prevent circular directory traversal.
- Handle disconnected drives.
- Record errors in a local log.

Individual problematic files should not interrupt the entire indexing process.

## 9. Non-functional requirements

- Fast search execution.
- Efficient CPU, RAM and disk usage.
- Minimal resource consumption when idle.
- Support for large file collections.
- Reliable memory management.
- Modular and maintainable code.
- Local processing without cloud services.
- Accurate and relevant search results.

Functionality and correctness will be prioritised before extensive optimisation.

## 10. Performance evaluation

The following metrics will be measured:

- Initial indexing time
- Search latency
- Index update time
- Startup time
- RAM consumption
- CPU usage
- Disk consumption
- Search accuracy
- Ranking quality
- Index completeness
- Scalability

Search quality will be evaluated using metrics such as Precision, Recall and NDCG.

Performance will be compared against Windows Search and Everything where comparable functionality exists.

Numerical targets will be established after initial benchmarks.

## 11. Technical constraints

- C17
- Windows as the initial target platform
- GCC, GDB, CMake and Ninja
- Custom implementation of core algorithms and data structures
- Native operating system APIs where necessary
- Third-party libraries only when reasonably necessary
- No external AI APIs or cloud dependencies

## 12. User interface

A command-line interface will be used during development and testing.

A graphical desktop interface with separate Fast Search and Smart Search tabs will be developed after the core engines are functioning correctly.

## 13. Future extensions

- Unified search mode
- Typo tolerance
- Plagiarism detection
- OCR
- Additional language support
- Advanced indexing and performance improvements
