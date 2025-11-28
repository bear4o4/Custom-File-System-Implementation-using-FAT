# Custom File System Implementation using FAT





## Approach

### 1. Architecture Design
We chose a **FAT-based architecture** for its simplicity and educational value. The file system is organized into four main components:
- **SuperBlock** (Block 0): Stores metadata about the file system
- **FAT Table** (Blocks 1-2): Manages block allocation through linked chains
- **Directory Table** (Block 3): Stores file and directory entries
- **Data Blocks** (Block 4+): Contains actual file content

### 2. Implementation Strategy
- **Modular Design**: Separated code into 7 files (headers, implementations, modules) for maintainability
- **Block-Based I/O**: All disk operations use fixed-size blocks (1 KB) for consistent performance
- **In-Memory Caching**: FAT and directory loaded into memory for fast access, written back on modifications
- **Virtual Disk**: Single binary file simulates physical disk storage

### 3. Data Structures
- **FAT Entries**: Use special values (-1=FREE, -2=EOF, -3=BAD, -4=RESERVED)
- **Directory Entries**: Fixed-size structures with metadata (name, size, timestamps, first block)
- **Block Chaining**: Files stored as linked lists through FAT entries



## Settings
- **Directory Size**: 128 entries
- **Maximum File Name Size**: 64 bytes
- **Maximum File Size**: 128 blocks (128 KB)
- **Block Size**: 1 KB (1024 bytes)
- **Total Disk Size**: 64 MB



### Additional Features Implemented

-  **FAT Table Management** - Complete block allocation and file chain management
-  **Console Interface** - Interactive command-line interface with 22 commands
-  **Block-Based I/O** - All operations use efficient block read/write
-  **File System Information** - Display disk usage, free space, and statistics
-  **Comprehensive Error Handling** - Validation and clear error messages
-  **Persistent Storage** - All data persists across program runs







## Challenges and Solutions

### Challenge 1: Block Allocation Management
**Solution**: Implemented FAT table with special markers (FREE, EOF, RESERVED) to track block status and file chains. Linear search through FAT finds free blocks efficiently for typical usage.

### Challenge 2: Disk Persistence
**Solution**: Used binary file I/O with seekg/seekp for direct block access. All metadata (SuperBlock, FAT, Directory) persists automatically to disk after modifications.

### Challenge 3: File Size Tracking
**Solution**: Store file size in directory entry and traverse FAT chain for block count. Ensures accurate size reporting even with non-contiguous blocks.

### Challenge 4: Error Handling
**Solution**: Comprehensive validation at each operation level:
- Check file existence before operations
- Validate block numbers and FAT entries
- Verify disk space before allocation
- Prevent directory overflow

### Challenge 5: Memory vs Disk Consistency
**Solution**: Load structures to memory for fast operations, explicitly save after modifications. Ensures changes persist while maintaining performance.




#### Disk Layout
```
Block 0:    SuperBlock (File system metadata)
Block 1-2:  FAT Table (File Allocation Table)
Block 3:    Directory Table (128 entries)
Block 4+:   Data Blocks (File content storage)
```

### Memory Layout
```
Virtual Disk File (64 MB):
+----------------+
| SuperBlock     | Block 0
+----------------+
| FAT Table      | Blocks 1-2 (512 entries per block)
+----------------+
| Directory      | Block 3
+----------------+
| Data Blocks    | Blocks 4-65535
+----------------+
```














