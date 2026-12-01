#include "frs/infrastructure/PasswordHasher.h"
#include "frs/domain/Models.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <array>
#include <limits>
#include <sstream>
#include <vector>

namespace frs { namespace {
constexpr int iterations=600000;
std::string base64(const unsigned char* bytes,int length){std::string result(static_cast<std::size_t>(4*((length+2)/3)),'\0');const int count=EVP_EncodeBlock(reinterpret_cast<unsigned char*>(&result[0]),bytes,length);if(count<0)throw AppError("Password encoding failed.");result.resize(static_cast<std::size_t>(count));return result;}
std::vector<unsigned char> decode(const std::string& text){
    if(text.empty()||text.size()%4!=0||text.size()>256)return {};
    std::vector<unsigned char> out(text.size());
    const int size=EVP_DecodeBlock(out.data(),reinterpret_cast<const unsigned char*>(text.data()),static_cast<int>(text.size()));
    if(size<0)return {};
    int actual=size;
    if(text.back()=='=')--actual;
    if(text.size()>1&&text[text.size()-2]=='=')--actual;
    if(actual<0)return {};
    out.resize(static_cast<std::size_t>(actual));
    if(base64(out.data(),actual)!=text)return {};
    return out;
}
std::array<unsigned char,32> derive(const std::string& password,const unsigned char* salt,int saltSize,int rounds){
    if(password.size()>4096)throw AppError("Password is too long.");
    std::array<unsigned char,32> result{};
    if(PKCS5_PBKDF2_HMAC(password.data(),static_cast<int>(password.size()),salt,saltSize,rounds,EVP_sha256(),static_cast<int>(result.size()),result.data())!=1)throw AppError("Password verification is unavailable.");
    return result;
}
} // namespace
std::string PasswordHasher::hash(const std::string& password){
    if(password.size()<8 || password.size()>4096)throw AppError("Use a password between 8 and 4096 UTF-8 bytes.");
    std::array<unsigned char,16> salt{};
    if(RAND_bytes(salt.data(),static_cast<int>(salt.size()))!=1)throw AppError("Could not generate password salt.");
    auto key=derive(password,salt.data(),static_cast<int>(salt.size()),iterations);
    const auto result="pbkdf2_sha256$"+std::to_string(iterations)+"$"+base64(salt.data(),static_cast<int>(salt.size()))+"$"+base64(key.data(),static_cast<int>(key.size()));
    OPENSSL_cleanse(key.data(),key.size());return result;
}
bool PasswordHasher::verify(const std::string& password,const std::string& encoded){
    if(password.size()>4096||encoded.empty()||encoded.back()=='$'||encoded.size()>1024)return false;
    std::vector<std::string> parts;std::istringstream input(encoded);std::string field;
    while(std::getline(input,field,'$'))parts.push_back(field);
    if(parts.size()!=4||parts[0]!="pbkdf2_sha256"||parts[1].empty())return false;
    int rounds=0;for(char c:parts[1]){if(c<'0'||c>'9'||rounds>2000000/10)return false;rounds=rounds*10+(c-'0');}
    if(rounds<1||rounds>2000000)return false;
    auto salt=decode(parts[2]);auto expected=decode(parts[3]);
    if(salt.size()!=16||expected.size()!=32)return false;
    auto actual=derive(password,salt.data(),static_cast<int>(salt.size()),rounds);
    const bool ok=CRYPTO_memcmp(actual.data(),expected.data(),actual.size())==0;
    OPENSSL_cleanse(actual.data(),actual.size());return ok;
}
} // namespace frs
