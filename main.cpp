#include "FileSystem.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

void displayHelp() {
    cout << "\nAvailable Commands:" << endl;
    cout << "  File Operations:" << endl;
    cout << "    create <filename>           - Create a new file" << endl;
    cout << "    delete <filename>           - Delete a file" << endl;
    cout << "    read <filename>             - Read and display file content" << endl;
    cout << "    write <filename> <content>  - Write content to file" << endl;
    cout << "    truncate <filename> <size>  - Truncate file to specified size" << endl;
    cout << "\n  Directory Operations:" << endl;
    cout << "    mkdir <dirname>             - Create a new directory" << endl;
    cout << "    rmdir <dirname>             - Delete a directory" << endl;
    cout << "    list                        - List all files and directories" << endl;
    cout << "\n  Partition Operations:" << endl;
    cout << "    format                      - Format the partition (no encryption)" << endl;
    cout << "    format-encrypted [key]      - Format with encryption (auto-gen key if not provided)" << endl;
    cout << "\n  System Operations:" << endl;
    cout << "    info                        - Display file system information" << endl;
    cout << "    config                      - Display configuration settings" << endl;
    cout << "    encrypt <key>               - Enable encryption for new files" << endl;
    cout << "    decrypt                     - Disable encryption" << endl;
    cout << "    help                        - Display this help message" << endl;
    cout << "    exit                        - Exit the program" << endl;
    cout << "\n  BONUS FEATURES:" << endl;
    cout << "    - Variable file name sizes (up to 64 bytes)" << endl;
    cout << "    - Parameterized settings (via filesystem.conf)" << endl;
    cout << "    - Partition encryption with custom keys" << endl;
}

int main() {
    FileSystem fs;
    string command;
    
    cout << "=======================" << endl;
    cout << "Custom File System (FAT Implementation)" << endl;
    
    cout << "======\n" << endl;
    
    ifstream checkDisk(DISK_FILE);


    bool diskExists = checkDisk.good();


    checkDisk.close();
    
    if (!diskExists) {

        cout << "No disk found. Creating new disk..." << endl;


        if (!fs.createPartition()) {


            cout << "Error: Failed to create partition" << endl;
            return 1;


        }
        if (!fs.formatPartition())
         {
            cout << "Error: Failed to format partition" << endl;


            return 1;
        }
    } else {
        cout << "Disk found. Loading file system..." << endl;


        fstream disk(DISK_FILE, ios::in | ios::out | ios::binary);
        if (!disk.is_open()) {


            cout << "Error: Cannot open disk file" << endl;

            return 1;
        }
        disk.close();
    }
    
    while (true) 
    {
        cout << "\n> ";


        getline(cin, command);


        
        if (command == "help")
         {
            displayHelp();
            
        } else if (command == "exit")
        
        {
            cout << "Exiting file system..." << endl;
            break;
            
        } else if (command == "format")
        
        {
            cout << "Warning: This will erase all data. Are you sure? (yes/no): ";


            string confirm;
            getline(cin, confirm);
            if (confirm == "yes") {

                
                if (!fs.createPartition()) {

                    cout << "Error: Failed to create partition" << endl;


                } else if (!fs.formatPartition(false, "")) {
                    cout << "Error: Failed to format partition" << endl;
                }
            } else {
                cout << "Format cancelled" << endl;
            }
            
        } else if (command.substr(0, 17) == "format-encrypted ")
        
        {
            string key = command.substr(17);
            cout << "Warning: This will erase all data. Are you sure? (yes/no): ";


            string confirm;
            getline(cin, confirm);


            if (confirm == "yes")
             {
                if (!fs.createPartition())
                 {
                    cout << "Error: Failed to create partition" << endl;

                } else if (!fs.formatPartition(true, key))
                 {
                    cout << "Error: Failed to format partition" << endl;

                }
            } else {
                cout << "Format cancelled" << endl;
            }
            
        } else if (command == "format-encrypted") 
        {
            cout << "Warning: This will erase all data. Are you sure? (yes/no): ";


            string confirm;
            getline(cin, confirm);
            if (confirm == "yes") 
            
            {
                if (!fs.createPartition())
                
                {
                    cout << "Error: Failed to create partition" << endl;


                } else if (!fs.formatPartition(true, "")) 
                {
                    cout << "Error: Failed to format partition" << endl;
                }
            } else 
            {
                cout << "Format cancelled" << endl;
            }
            
        } else if (command == "list")
         {
            fs.listDirectory();
            
        } else if (command == "info")
         {
            fs.displayInfo();
            
        } else if (command == "config") {
            fs.displayConfiguration();
            
        } else if (command.substr(0, 7) == "create ") 
        {
            string filename = command.substr(7);
            fs.createFile(filename);
            
        } else if (command.substr(0, 7) == "delete ") 
        {
            string filename = command.substr(7);


            fs.deleteFile(filename);
            

        } else if (command.substr(0, 5) == "read ")
        
        {
            string filename = command.substr(5);
            string content;
            if (fs.readFile(filename, content)) 
            {

                cout << "\n-content of '" << filename << "' ---" << endl;


                cout << content << endl;
                cout << "- end of file --" << endl;
            }
            
        } else if (command.substr(0, 6) == "write ") 
        
        {
            size_t firstSpace = command.find(' ', 6);


            if (firstSpace != string::npos) 
            
            {
                string filename = command.substr(6, firstSpace - 6);


                string content = command.substr(firstSpace + 1);
                fs.writeFile(filename, content);
            } else {
                cout << "Usage: write <filename> <content>" << endl;

            }
            
        } else if (command.substr(0, 9) == "truncate ") 
        
        {
            size_t firstSpace = command.find(' ', 9);


            if (firstSpace != string::npos) {

                string filename = command.substr(9, firstSpace - 9);

                int size = stoi(command.substr(firstSpace + 1));
                fs.truncateFile(filename, size);

            } else
             {
                cout << "Usage: truncate <filename> <size>" << endl;

            }
            
        } else if (command.substr(0, 6) == "mkdir ")
         {
            string dirname = command.substr(6);


            fs.createDirectory(dirname);
            
        } else if (command.substr(0, 6) == "rmdir ")
        
        {
            string dirname = command.substr(6);

            fs.deleteDirectory(dirname);
            

        } else if (command.substr(0, 8) == "encrypt ") 
        {
            string key = command.substr(8);


            fs.enableEncryption(key);
            
        } else if (command == "decrypt")
        
        {
            fs.disableEncryption();
            
        } else if (command.empty()) 
        {
            
        } else
         {
            cout << "unknown command '" << command << "'" << endl;
            
            cout << "type 'help' for available commands" << endl;
        }
    }
    
    return 0;
}
