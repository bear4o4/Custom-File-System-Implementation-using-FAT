#ifndef CONFIG_H
#define CONFIG_H

#include <string>

struct FileSystemConfig {


    int blockSize;



    int totalBlocks;
    int maxFileName;


    int maxFileBlocks;
    int dirEntries;


    bool encryption;
    std::string encryptionKey;
    

    FileSystemConfig() {


        blockSize = 1024;
        totalBlocks = 65536;
        maxFileName = 64;

        maxFileBlocks = 128;
        dirEntries = 128;
        encryption = false;

        encryptionKey = "";
    }
    
    int getTotalSizeMB() const {
        return (totalBlocks * blockSize) / (1024 * 1024);
    }
        if (blockSize < 512 || blockSize > 4096) return false;

        if (totalBlocks < 1000 || totalBlocks > 1000000) return false;
        if (maxFileName < 8 || maxFileName > 256) return false;

        if (maxFileBlocks < 1 || maxFileBlocks > 1024) return false;
        if (dirEntries < 16 || dirEntries > 512) return false;

        return true;

    }
};


extern FileSystemConfig g_config;

#endif
