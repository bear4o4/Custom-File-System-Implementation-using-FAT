#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <string>
#include <fstream>
#include <ctime>
#include <vector>
#include "Config.h"
#include "Encryption.h"

#define BLOCK_SIZE (g_config.blockSize)

#define TOTAL_BLOCKS (g_config.totalBlocks)
#define MAX_FILE_NAME (g_config.maxFileName)

#define MAX_FILE_BLOCKS (g_config.maxFileBlocks)



#define DIR_ENTRIES (g_config.dirEntries)


const int FAT_START_BLOCK = 1;


const int FAT_BLOCKS = 2;


const int DIR_START_BLOCK = 3;


const int DATA_START_BLOCK = 4;



const int FAT_FREE = -1;

const int FAT_EOF = -2;
const int FAT_BAD = -3;


const int FAT_RESERVED = -4;

const std::string DISK_FILE = "virtual_disk.dat";

const std::string CONFIG_FILE = "filesystem.conf";

struct SuperBlock
 {
    char signature[8];
    int blockSize;


    int totalBlocks;


    int freeBlocks;
    int fatStartBlock;


    int fatBlocks;
    int dirStartBlock;

    int dataStartBlock;

    
    bool encrypted;
    char encryptionKey[64];

    int maxFileName;
    int dirEntries;

    char reserved[876];
};

struct DirectoryEntry 
{
    char name[256];
    int nameLength;


    bool isDirectory;


    int size;
    int firstBlock;


    time_t createTime;
    time_t modifyTime;
    bool inUse;

    char reserved[216];
};

class FileSystem 
{
private:
    std::fstream disk;
    SuperBlock superBlock;

    
    std::vector<int> fat;

    std::vector<DirectoryEntry> directory;
    Encryption encryption;


    
    bool readBlock(int blockNum, char* buffer);


    bool writeBlock(int blockNum, const char* buffer);
    void saveFAT();
    int allocateBlock();


    void freeBlock(int blockNum);
    void freeChain(int startBlock);


    
    void loadDirectory();
    void saveDirectory();


    int findFreeEntry();
    int findEntry(const std::string& name);
    
    void updateSuperBlock();
    int countFreeBlocks();


    
    void initEncryption();
    
public:
    FileSystem();
    ~FileSystem();
    
    void loadConfiguration();
    void saveConfiguration();
    
    bool createPartition();

    bool formatPartition(bool enableEncryption = false, const std::string& encKey = "");
    
    bool createFile(const std::string& name);
    bool deleteFile(const std::string& name);


    bool readFile(const std::string& name, std::string& content);

    
    bool writeFile(const std::string& name, const std::string& content);
    bool truncateFile(const std::string& name, int newSize);
    
    bool createDirectory(const std::string& name);


    bool deleteDirectory(const std::string& name);
    void listDirectory();
    
    void displayInfo();
    
    void displayConfiguration();nst std::string& key);
    bool disableEncryption();

    bool isEncrypted() const;
};

#endif
