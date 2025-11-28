#ifndef ENCRYPTION_H
#define ENCRYPTION_H

#include <string>

class Encryption {
private:
    std::string key;
    bool enabled;
    
public:
    Encryption();
    
    void setKey(const std::string& encKey);
    
    std::string getKey() const;
    
    void setEnabled(bool enable);
    
    bool isEnabled() const;
    
    void encryptBlock(char* data, int size);
    
    void decryptBlock(char* data, int size);
    
    static std::string generateKey(int length = 32);
};

#endif
