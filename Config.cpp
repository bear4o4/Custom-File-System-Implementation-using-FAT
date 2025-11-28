#include "Config.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

FileSystemConfig g_config;

bool loadConfig(const string& filename, FileSystemConfig& config) {
    ifstream file(filename);

    if (!file.is_open()) {
    

        return false;
    }
    
    string line;

    while (getline(file, line)) {

        if (line.empty() || line[0] == '#') continue;
        size_t pos = line.find('=');



        if (pos != string::npos) {
            string key = line.substr(0, pos);


            string value = line.substr(pos + 1);
            
            key.erase(0, key.find_first_not_of(" \t"));

            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"))
            
            ;

            value.erase(value.find_last_not_of(" \t") + 1);
            if (key == "BLOCK_SIZE") {
                config.blockSize = stoi(value);
            } else if (key == "TOTAL_BLOCKS") {


                config.totalBlocks = stoi(value);
            } else if (key == "MAX_FILE_NAME") {



                config.maxFileName = stoi(value);
            } else if (key == "MAX_FILE_BLOCKS") {


                config.maxFileBlocks = stoi(value);
            } else if (key == "DIR_ENTRIES") {
                config.dirEntries = stoi(value);


            } else if (key == "ENCRYPTION") {
                config.encryption = (value == "true" || value == "1" || value == "yes");
            } else if (key == "ENCRYPTION_KEY") {

                config.encryptionKey = value;
            }
        }
    }
    
    file.close();
    return config.isValid();

}

bool saveConfig(const string& filename, const FileSystemConfig& config) {
    ofstream file(filename);

    if (!file.is_open()) {



        return false;
    }
    

    file << "# File System Configuration" << endl;
    file << "# All values must be within valid ranges" << endl;
    file << endl;
    file << "BLOCK_SIZE=" << config.blockSize << endl;
    file << "TOTAL_BLOCKS=" << config.totalBlocks << endl;
    file << "MAX_FILE_NAME=" << config.maxFileName << endl;
    file << "MAX_FILE_BLOCKS=" << config.maxFileBlocks << endl;
    file << "DIR_ENTRIES=" << config.dirEntries << endl;
    file << "ENCRYPTION=" << (config.encryption ? "true" : "false") << endl;
    file << "ENCRYPTION_KEY=" << config.encryptionKey << endl;
    

    
    file.close();
    return true;
}
