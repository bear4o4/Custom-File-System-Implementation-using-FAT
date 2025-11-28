#include "Encryption.h"
#include <ctime>
#include <cstdlib>

using namespace std;

Encryption::Encryption() : enabled(false) {

    srand(time(nullptr));
}

void Encryption::setKey(const string& encKey) {

    key = encKey;

    if (key.empty()) {

        enabled = false;

    }
}

string Encryption::getKey() const {

    return key;
}

void Encryption::setEnabled(bool enable) {

    enabled = enable && !key.empty();
}

bool Encryption::isEnabled() const {

    return enabled;
}

void Encryption::encryptBlock(char* data, int size) {

    if (!enabled || key.empty()) return;
    
    for (int i = 0; i < size; i++)
     {

        data[i] ^= key[i % key.length()];
    }
}

void Encryption::decryptBlock(char* data, int size)
 {
    encryptBlock(data, size);

}


string Encryption::generateKey(int length)
 {

    const char charset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!@#$%^&*";
    string key;

    
    for (int i = 0; i < length; i++)
     {
        key += charset[rand() % (sizeof(charset) - 1)];
    }
    
    return key;
}
