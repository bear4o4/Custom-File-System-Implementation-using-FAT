#include "FileSystem.h"
#include <iostream>
#include <cstring>
#include <iomanip>

using namespace std;

extern bool loadConfig(const string& filename, FileSystemConfig& config);

extern bool saveConfig(const string& filename, const FileSystemConfig& config);

FileSystem::FileSystem() {
    
    fat.resize(g_config.totalBlocks, FAT_FREE);

    directory.resize(g_config.dirEntries);

    for (int i = 0; i < g_config.dirEntries; i++) 
    {
        directory[i].inUse = false;
    }
}

FileSystem::~FileSystem() 
{
    if (disk.is_open())
     {
        disk.close();
    }
}

void FileSystem::loadConfiguration() 
{
    if (!loadConfig(CONFIG_FILE, g_config))
     {
        saveConfig(CONFIG_FILE, g_config);

        cout << "Created default configuration file: " << CONFIG_FILE << endl;
    }
}

void FileSystem::saveConfiguration()
 {
    saveConfig(CONFIG_FILE, g_config);
}

void FileSystem::initEncryption() 
{
    if (superBlock.encrypted && strlen(superBlock.encryptionKey) > 0) {
        encryption.setKey(superBlock.encryptionKey);

        encryption.setEnabled(true);

        g_config.encryption = true;
        g_config.encryptionKey = superBlock.encryptionKey;
    }
}

bool FileSystem::readBlock(int blockNum, char* buffer) 
{
    if (blockNum < 0 || blockNum >= g_config.totalBlocks)
     {
        return false;
    }
    
    disk.seekg(blockNum * g_config.blockSize, ios::beg);

    disk.read(buffer, g_config.blockSize);

    if (encryption.isEnabled() && blockNum >= DATA_START_BLOCK)
     {
        encryption.decryptBlock(buffer, g_config.blockSize);
    }
    
    return disk.good();
}

bool FileSystem::writeBlock(int blockNum, const char* buffer) 
{
    if (blockNum < 0 || blockNum >= g_config.totalBlocks)
     {
        return false;
    }
    
    char* writeBuffer = new char[g_config.blockSize];

    memcpy(writeBuffer, buffer, g_config.blockSize);

    if (encryption.isEnabled() && blockNum >= DATA_START_BLOCK)
     {
        encryption.encryptBlock(writeBuffer, g_config.blockSize);
    }
    
    disk.seekp(blockNum * g_config.blockSize, ios::beg);
    disk.write(writeBuffer, g_config.blockSize);
    disk.flush();
    
    delete[] writeBuffer;
    return disk.good();
}

void FileSystem::loadFAT() 
{
    char* buffer = new char[g_config.blockSize];
    int entriesPerBlock = g_config.blockSize / sizeof(int);
    
    for (int i = 0; i < FAT_BLOCKS; i++)
    
    {

        readBlock(FAT_START_BLOCK + i, buffer);

        int* fatData = reinterpret_cast<int*>(buffer);

        for (int j = 0; j < entriesPerBlock && (i * entriesPerBlock + j) < g_config.totalBlocks; j++) {

            fat[i * entriesPerBlock + j] = fatData[j];
        }
    }
    
    delete[] buffer;
}

void FileSystem::saveFAT()
 {
    char* buffer = new char[g_config.blockSize];


    int entriesPerBlock = g_config.blockSize / sizeof(int);
    
    for (int i = 0; i < FAT_BLOCKS; i++) 
    {
        memset(buffer, 0, g_config.blockSize);

        int* fatData = reinterpret_cast<int*>(buffer);

        for (int j = 0; j < entriesPerBlock && (i * entriesPerBlock + j) < g_config.totalBlocks; j++) 
        {
            fatData[j] = fat[i * entriesPerBlock + j];
        }
        writeBlock(FAT_START_BLOCK + i, buffer);
    }
    
    delete[] buffer;
}

int FileSystem::allocateBlock() 
{
    for (int i = DATA_START_BLOCK; i < g_config.totalBlocks; i++) 
    {
        if (fat[i] == FAT_FREE) 
        {
            fat[i] = FAT_EOF;

            superBlock.freeBlocks--;

            return i;
        }
    }
    return -1;
}

void FileSystem::freeBlock(int blockNum) 
{
    if (blockNum >= DATA_START_BLOCK && blockNum < g_config.totalBlocks) {
        fat[blockNum] = FAT_FREE;
        superBlock.freeBlocks++;
    }
}

void FileSystem::freeChain(int startBlock)
 {
    int current = startBlock;
    while (current != FAT_EOF && current >= DATA_START_BLOCK) 
    {
        int next = fat[current];
        freeBlock(current);

        current = next;
    }
}

void FileSystem::loadDirectory()
 {
    char* buffer = new char[g_config.blockSize];

    readBlock(DIR_START_BLOCK, buffer);
    
    int entrySize = sizeof(DirectoryEntry);


    for (int i = 0; i < g_config.dirEntries && i * entrySize < g_config.blockSize; i++) {
        memcpy(&directory[i], buffer + i * entrySize, entrySize);
    }
    
    delete[] buffer;
}


void FileSystem::saveDirectory() 
{
    char* buffer = new char[g_config.blockSize];

    memset(buffer, 0, g_config.blockSize);
    int entrySize = sizeof(DirectoryEntry);

    for (int i = 0; i < g_config.dirEntries && i * entrySize < g_config.blockSize; i++) 
    {
        memcpy(buffer + i * entrySize, &directory[i], entrySize);
    }
    
    writeBlock(DIR_START_BLOCK, buffer);
    delete[] buffer;
}

int FileSystem::findFreeEntry() {
    for (int i = 0; i < g_config.dirEntries; i++)
     {
        if (!directory[i].inUse) {
            return i;
        }
    }
    return -1;
}

int FileSystem::findEntry(const string& name) {
    for (int i = 0; i < g_config.dirEntries; i++) {
        if (directory[i].inUse) {
            string entryName(directory[i].name, directory[i].nameLength);
            if (entryName == name) {
                return i;
            }
        }
    }
    return -1;
}

int FileSystem::countFreeBlocks() {
    int count = 0;
    for (int i = DATA_START_BLOCK; i < g_config.totalBlocks; i++) {
        if (fat[i] == FAT_FREE) {
            count++;
        }
    }
    return count;
}

void FileSystem::updateSuperBlock()
 {
    superBlock.freeBlocks = countFreeBlocks();

    char* buffer = new char[g_config.blockSize];

    memset(buffer, 0, g_config.blockSize);

    memcpy(buffer, &superBlock, sizeof(SuperBlock));

    writeBlock(0, buffer);
    delete[] buffer;
}

bool FileSystem::createPartition()
 {
    disk.open(DISK_FILE, ios::in | ios::out | ios::binary | ios::trunc);
    if (!disk.is_open())
     {
        return false;
    }
    char* zeroBlock = new char[g_config.blockSize];


    memset(zeroBlock, 0, g_config.blockSize);
    
    for (int i = 0; i < g_config.totalBlocks; i++) 
    
    {
        disk.write(zeroBlock, g_config.blockSize);
    }
    
    delete[] zeroBlock;


    disk.close();

    return true;
}

bool FileSystem::formatPartition(bool enableEncryption, const string& encKey) {
    disk.open(DISK_FILE, ios::in | ios::out | ios::binary);
    if (!disk.is_open()) {
        return false;
    }
    strcpy(superBlock.signature, "FATFS");
    superBlock.blockSize = g_config.blockSize;


    superBlock.totalBlocks = g_config.totalBlocks;


    superBlock.freeBlocks = g_config.totalBlocks - DATA_START_BLOCK;
    superBlock.fatStartBlock = FAT_START_BLOCK;


    superBlock.fatBlocks = FAT_BLOCKS;

    superBlock.dirStartBlock = DIR_START_BLOCK;
    superBlock.dataStartBlock = DATA_START_BLOCK;


    superBlock.maxFileName = g_config.maxFileName;
    superBlock.dirEntries = g_config.dirEntries;
    
    superBlock.encrypted = enableEncryption;

    if (enableEncryption) 
    {
        string key = encKey.empty() ? Encryption::generateKey(32) : encKey;
        strncpy(superBlock.encryptionKey, key.c_str(), 63);

        superBlock.encryptionKey[63] = '\0';

        encryption.setKey(key);

        encryption.setEnabled(true);

        cout << "Encryption enabled with key: " << key << endl;
        cout << "IMPORTANT: Save this key to decrypt your data!" << endl;

    } else 
    {
        memset(superBlock.encryptionKey, 0, 64);
        encryption.setEnabled(false);
    }
    
    fat.assign(g_config.totalBlocks, FAT_FREE);
    
    fat[0] = FAT_RESERVED;


    for (int i = FAT_START_BLOCK; i < FAT_START_BLOCK + FAT_BLOCKS; i++) {
        fat[i] = FAT_RESERVED;
    }
    fat[DIR_START_BLOCK] = FAT_RESERVED;
    for (int i = 0; i < g_config.dirEntries; i++)
     {
        directory[i].inUse = false;

        memset(directory[i].name, 0, 256);
        directory[i].nameLength = 0;

    }
    
    updateSuperBlock();
    
    saveFAT();
    saveDirectory();
    
    cout << "Partition formatted successfully!" << endl;

    cout << "Total size: " << g_config.getTotalSizeMB() << " MB" << endl;
    cout << "Block size: " << g_config.blockSize << " bytes" << endl;
    cout << "Total blocks: " << g_config.totalBlocks << endl;
    cout << "Available blocks: " << superBlock.freeBlocks << endl;
    cout << "Max file name: " << g_config.maxFileName << " bytes (variable)" << endl;
    cout << "Directory entries: " << g_config.dirEntries << endl;
    
    return true;
}

bool FileSystem::createFile(const string& name) 
{
    if (name.length() >= (size_t)g_config.maxFileName) {
        cout << "Error: File name too long (max " << g_config.maxFileName - 1 << " characters)" << endl;
        return false;
    }
    
    if (findEntry(name) != -1) 
    {
        cout << "Error: File '" << name << "' already exists" << endl;
        return false;

    }
    
    int entryIndex = findFreeEntry();
    
    if (entryIndex == -1)
     {
        cout << "Error: Directory is full" << endl;
        return false;
    }
    
    strncpy(directory[entryIndex].name, name.c_str(), 255);
    directory[entryIndex].name[255] = '\0';
    directory[entryIndex].nameLength = name.length();
    directory[entryIndex].isDirectory = false;
    directory[entryIndex].size = 0;
    directory[entryIndex].firstBlock = -1;
    directory[entryIndex].createTime = time(nullptr);
    directory[entryIndex].modifyTime = time(nullptr);
    directory[entryIndex].inUse = true;
    
    saveDirectory();
    
    cout << "File '" << name << "' created successfully (name length: " 
         << directory[entryIndex].nameLength << " bytes)" << endl;
    return true;
}

bool FileSystem::deleteFile(const string& name) {
    int entryIndex = findEntry(name);
    if (entryIndex == -1) {
        cout << "Error: File '" << name << "' not found" << endl;
        return false;
    }
    
    if (directory[entryIndex].isDirectory) {
        cout << "Error: '" << name << "' is a directory" << endl;
        return false;
    }
    
    if (directory[entryIndex].firstBlock != -1) {
        freeChain(directory[entryIndex].firstBlock);
        saveFAT();
        updateSuperBlock();
    }
    
    directory[entryIndex].inUse = false;
    saveDirectory();
    
    cout << "File '" << name << "' deleted successfully" << endl;
    return true;
}

bool FileSystem::readFile(const string& name, string& content) {
    int entryIndex = findEntry(name);
    if (entryIndex == -1) {
        cout << "Error: File '" << name << "' not found" << endl;
        return false;
    }
    
    if (directory[entryIndex].isDirectory) {
        cout << "Error: '" << name << "' is a directory" << endl;
        return false;
    }
    
    content.clear();
    int currentBlock = directory[entryIndex].firstBlock;
    int bytesRemaining = directory[entryIndex].size;
    char* buffer = new char[g_config.blockSize];
    
    while (currentBlock != FAT_EOF && currentBlock != -1 && bytesRemaining > 0) {
        readBlock(currentBlock, buffer);
        int bytesToRead = min(bytesRemaining, g_config.blockSize);
        content.append(buffer, bytesToRead);
        bytesRemaining -= bytesToRead;
        currentBlock = fat[currentBlock];
    }
    
    delete[] buffer;
    return true;
}

bool FileSystem::writeFile(const string& name, const string& content) {
    int entryIndex = findEntry(name);
    if (entryIndex == -1) {
        cout << "Error: File '" << name << "' not found" << endl;
        return false;
    }
    
    if (directory[entryIndex].isDirectory) {
        cout << "Error: '" << name << "' is a directory" << endl;
        return false;
    }
    
    int blocksNeeded = (content.length() + g_config.blockSize - 1) / g_config.blockSize;
    
    if (blocksNeeded > g_config.maxFileBlocks) {
        cout << "Error: File too large (max " << g_config.maxFileBlocks << " blocks)" << endl;
        return false;
    }
    
    if (blocksNeeded > superBlock.freeBlocks) {
        cout << "Error: Not enough disk space" << endl;
        return false;
    }
    
    if (directory[entryIndex].firstBlock != -1) {
        freeChain(directory[entryIndex].firstBlock);
    }
    
    int firstBlock = -1;
    int prevBlock = -1;
    const char* data = content.c_str();
    int bytesRemaining = content.length();
    
    for (int i = 0; i < blocksNeeded; i++) {
        int block = allocateBlock();
        if (block == -1) {
            cout << "Error: Failed to allocate block" << endl;
            return false;
        }
        
        if (firstBlock == -1) {
            firstBlock = block;
        }
        
        if (prevBlock != -1) {
            fat[prevBlock] = block;
        }
        
        char* buffer = new char[g_config.blockSize];
        memset(buffer, 0, g_config.blockSize);
        int bytesToWrite = min(bytesRemaining, g_config.blockSize);
        memcpy(buffer, data + i * g_config.blockSize, bytesToWrite);
        writeBlock(block, buffer);
        delete[] buffer;
        
        bytesRemaining -= bytesToWrite;
        prevBlock = block;
    }
    
    directory[entryIndex].firstBlock = firstBlock;
    directory[entryIndex].size = content.length();
    directory[entryIndex].modifyTime = time(nullptr);
    
    saveFAT();
    saveDirectory();
    updateSuperBlock();
    
    cout << "Wrote " << content.length() << " bytes to file '" << name << "'";
    if (encryption.isEnabled()) {
        cout << " (encrypted)";
    }
    cout << endl;
    
    return true;
}

bool FileSystem::truncateFile(const string& name, int newSize)
 {
    int entryIndex = findEntry(name);
    if (entryIndex == -1) {
        cout << "Error: File '" << name << "' not found" << endl;
        return false;
    }
    
    if (directory[entryIndex].isDirectory) {
        cout << "Error: '" << name << "' is a directory" << endl;
        return false;
    }
    
    if (newSize < 0) {
        cout << "Error: Invalid size" << endl;
        return false;
    }
    
    int currentSize = directory[entryIndex].size;
    
    if (newSize == currentSize) {
        return true;
    }
    
    if (newSize > currentSize) {
        string content;
        readFile(name, content);
        content.resize(newSize, '\0');
        return writeFile(name, content);
    } else {
        int blocksNeeded = (newSize + g_config.blockSize - 1) / g_config.blockSize;
        int currentBlock = directory[entryIndex].firstBlock;
        
        for (int i = 1; i < blocksNeeded && currentBlock != FAT_EOF; i++) {
            currentBlock = fat[currentBlock];
        }
        
        if (currentBlock != FAT_EOF && currentBlock != -1) {
            int nextBlock = fat[currentBlock];
            fat[currentBlock] = FAT_EOF;
            if (nextBlock != FAT_EOF && nextBlock != -1) {
                freeChain(nextBlock);
            }
        }
        
        directory[entryIndex].size = newSize;
        directory[entryIndex].modifyTime = time(nullptr);
        
        saveFAT();
        saveDirectory();
        updateSuperBlock();
        
        cout << "File '" << name << "' truncated to " << newSize << " bytes" << endl;
        return true;
    }
}

bool FileSystem::createDirectory(const string& name) {
    if (name.length() >= (size_t)g_config.maxFileName) {
        cout << "Error: Directory name too long" << endl;
        return false;
    }
    
    if (findEntry(name) != -1) {
        cout << "Error: Directory '" << name << "' already exists" << endl;
        return false;
    }
    
    int entryIndex = findFreeEntry();
    if (entryIndex == -1) {
        cout << "Error: Directory table is full" << endl;
        return false;
    }
    
    strncpy(directory[entryIndex].name, name.c_str(), 255);
    directory[entryIndex].name[255] = '\0';
    directory[entryIndex].nameLength = name.length();
    directory[entryIndex].isDirectory = true;
    directory[entryIndex].size = 0;
    directory[entryIndex].firstBlock = -1;
    directory[entryIndex].createTime = time(nullptr);
    directory[entryIndex].modifyTime = time(nullptr);
    directory[entryIndex].inUse = true;
    
    saveDirectory();
    
    cout << "Directory '" << name << "' created successfully" << endl;
    return true;
}

bool FileSystem::deleteDirectory(const string& name) {
    int entryIndex = findEntry(name);
    if (entryIndex == -1) {
        cout << "Error: Directory '" << name << "' not found" << endl;
        return false;
    }
    
    if (!directory[entryIndex].isDirectory) {
        cout << "Error: '" << name << "' is not a directory" << endl;
        return false;
    }
    
    directory[entryIndex].inUse = false;
    saveDirectory();
    
    cout << "Directory '" << name << "' deleted successfully" << endl;
    return true;
}

void FileSystem::listDirectory() {
    cout << "\n=====" << endl;
    cout << "Directory Listing" << endl;
    cout << "===================" << endl;
    cout << left << setw(35) << "Name" << setw(8) << "NameLen" 
         << setw(10) << "Type" << setw(12) << "Size (bytes)" << "Blocks" << endl;
    cout << "----------------------" << endl;
    
    int fileCount = 0;
    int dirCount = 0;
    
    for (int i = 0; i < g_config.dirEntries; i++) {
        if (directory[i].inUse) {
            string name(directory[i].name, directory[i].nameLength);
            cout << left << setw(35) << name;
            cout << setw(8) << directory[i].nameLength;
            
            if (directory[i].isDirectory) {
                cout << setw(10) << "<DIR>";
                dirCount++;
            } else {
                cout << setw(10) << "FILE";
                fileCount++;
            }
            
            cout << setw(12) << directory[i].size;
            
            int blockCount = 0;
            int current = directory[i].firstBlock;
            while (current != FAT_EOF && current != -1) {
                blockCount++;
                current = fat[current];
            }
            cout << blockCount << endl;
        }
    }
    
    cout << "----------------------" << endl;
    cout << fileCount << " file(s), " << dirCount << " directory(ies)" << endl;
    if (encryption.isEnabled()) {
        cout << "Encryption ENABLED" << endl;
    }
    cout << "================\n" << endl;
}

void FileSystem::displayInfo() {
    loadFAT();
    loadDirectory();
    
    char* buffer = new char[g_config.blockSize];
    readBlock(0, buffer);
    memcpy(&superBlock, buffer, sizeof(SuperBlock));
    delete[] buffer;
    
    initEncryption();
    superBlock.freeBlocks = countFreeBlocks();
    
    cout << "\n===================" << endl;
    cout << "File System Information" << endl;
    cout << "===============" << endl;
    cout << "Signature: " << superBlock.signature << endl;
    cout << "Block Size: " << superBlock.blockSize << " bytes" << endl;
    cout << "Total Blocks: " << superBlock.totalBlocks << endl;

    
    cout << "Free Blocks: " << superBlock.freeBlocks << endl;


    cout << "Used Blocks: " << (superBlock.totalBlocks - superBlock.freeBlocks) << endl;
    cout << "Total Size: " << (superBlock.totalBlocks * superBlock.blockSize / (1024 * 1024)) << " MB" << endl;


    cout << "Free Space: " << (superBlock.freeBlocks * superBlock.blockSize / (1024 * 1024)) << " MB" << endl;
    cout << "Max File Name: " << superBlock.maxFileName << " bytes (variable)" << endl;


    cout << "Directory Entries: " << superBlock.dirEntries << endl;
    cout << "Encryption: " << (superBlock.encrypted ? "ENABLED" : "DISABLED") << endl;
    
    int usedEntries = 0;


    for (int i = 0; i < g_config.dirEntries; i++) 
    {
        if (directory[i].inUse) usedEntries++;
    }
    cout << "Used Dir Entries: " << usedEntries << " / " << g_config.dirEntries << endl;
    cout << "============\n" << endl;
}

void FileSystem::displayConfiguration() {
    cout << "\n====" << endl;
    cout << "File System Configuration" << endl;
    cout << "======================" << endl;
    cout << "Block Size: " << g_config.blockSize << " bytes" << endl;


    cout << "Total Blocks: " << g_config.totalBlocks << endl;
    cout << "Total Size: " << g_config.getTotalSizeMB() << " MB" << endl;


    cout << "Max File Name: " << g_config.maxFileName << " bytes" << endl;


    cout << "Max File Blocks: " << g_config.maxFileBlocks << endl;


    cout << "Directory Entries: " << g_config.dirEntries << endl;
    cout << "Encryption: " << (g_config.encryption ? "Enabled" : "Disabled") << endl;

    
    if (g_config.encryption && !g_config.encryptionKey.empty()) {
        cout << "Encryption Key: " << g_config.encryptionKey << endl;
    }
    cout << "==\n" << endl;
}

bool FileSystem::enableEncryption(const string& key) {
    if (key.empty()) {
        cout << "Error Encryption key cannot be empty" << endl;
        return false;
    }
    
    encryption.setKey(key);
    encryption.setEnabled(true);
    
    cout << "Encryption enabled. Key: " << key << endl;


    cout << "Warning: Existing unencrypted data will remain unencrypted." << endl;


    cout << "Only new data will be encrypted." << endl;
    
    return true;
}

bool FileSystem::disableEncryption() 

{

    encryption.setEnabled(false);
    cout << "Encryption disabled" << endl;


    cout << "Warning: Existing encrypted data will remain encrypted." << endl;

    return true;
}

bool FileSystem::isEncrypted() const 
{
    return superBlock.encrypted;
    
}
