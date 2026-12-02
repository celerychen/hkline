#include "Blowfish.h"

#include <cstdio>
#include <cstring>

#include "BlowfishTables.h"

namespace blowfish {

const char kTdxGbbqKey[13] = "770303770222";

namespace {

inline void SwapWords(uint32_t& left, uint32_t& right) {
    const uint32_t temp = left;
    left = right;
    right = temp;
}

}  // namespace

uint32_t Cipher::F(const uint32_t (&s)[4][256], uint32_t half) {
    const uint32_t b0 = (half >> 24) & 0xFFu;
    const uint32_t b1 = (half >> 16) & 0xFFu;
    const uint32_t b2 = (half >> 8) & 0xFFu;
    const uint32_t b3 = half & 0xFFu;
    return ((s[0][b0] + s[1][b1]) ^ s[2][b2]) + s[3][b3];
}

Cipher::Cipher(const void* key, size_t key_bytes) {
    if (key_bytes == 0) key_bytes = 1;

    std::memcpy(p_, blowfish_tables::kInitP, sizeof(p_));
    std::memcpy(s_, blowfish_tables::kInitS, sizeof(s_));

    const uint8_t* key_bytes_ptr = static_cast<const uint8_t*>(key);

    // P ^= key（key 循环取字节，每次取 4 字节拼一个 dword）
    size_t cursor = 0;
    for (int i = 0; i < 18; ++i) {
        uint32_t word = 0;
        for (int k = 0; k < 4; ++k) {
            word = (word << 8) | key_bytes_ptr[cursor];
            cursor = (cursor + 1) % key_bytes;
        }
        p_[i] ^= word;
    }

    // 用全零块反复加密，依次回填 P 与 S
    uint32_t left = 0;
    uint32_t right = 0;
    for (int i = 0; i < 18; i += 2) {
        EncryptBlock(left, right);
        p_[i] = left;
        p_[i + 1] = right;
    }
    for (int box = 0; box < 4; ++box) {
        for (int i = 0; i < 256; i += 2) {
            EncryptBlock(left, right);
            s_[box][i] = left;
            s_[box][i + 1] = right;
        }
    }
}

void Cipher::EncryptBlock(uint32_t& left, uint32_t& right) const {
    for (int round = 0; round < 16; ++round) {
        left ^= p_[round];
        right ^= F(s_, left);
        SwapWords(left, right);
    }
    SwapWords(left, right);      // 撤销最后一轮的交换
    // 注意：16 轮 + 一次撤销交换后奇偶性翻转，末轮白化是 p[17] 作用在 left、
    // p[16] 作用在 right。写成 p[16]/right 会过不了标准向量（踩过）。
    left ^= p_[17];
    right ^= p_[16];
}

void Cipher::DecryptBlock(uint32_t& left, uint32_t& right) const {
    for (int round = 17; round >= 2; --round) {
        left ^= p_[round];
        right ^= F(s_, left);
        SwapWords(left, right);
    }
    SwapWords(left, right);
    right ^= p_[1];
    left ^= p_[0];
}

void DecryptBytes(const Cipher& cipher, uint8_t* block) {
    // 通达信在 x86 上直接拿 DWORD 参与运算、没有 bswap：
    // 本机是小端，memcpy 出来就是它要的那个 32 位字，解完再 memcpy 回去。
    uint32_t left = 0;
    uint32_t right = 0;
    std::memcpy(&left, block, 4);
    std::memcpy(&right, block + 4, 4);
    cipher.DecryptBlock(left, right);
    std::memcpy(block, &left, 4);
    std::memcpy(block + 4, &right, 4);
}

namespace {

// 用大端字序跑一组标准向量（Eric Young 的 blowfish 测试集）
bool CheckVector(const uint8_t* key, size_t key_bytes,
                 const uint8_t plain[8], uint32_t expect_left, uint32_t expect_right,
                 std::string& error) {
    Cipher cipher(key, key_bytes);
    uint32_t left = ((uint32_t)plain[0] << 24) | ((uint32_t)plain[1] << 16) |
                    ((uint32_t)plain[2] << 8) | (uint32_t)plain[3];
    uint32_t right = ((uint32_t)plain[4] << 24) | ((uint32_t)plain[5] << 16) |
                     ((uint32_t)plain[6] << 8) | (uint32_t)plain[7];
    cipher.EncryptBlock(left, right);
    if (left == expect_left && right == expect_right) return true;

    char buffer[160];
    std::snprintf(buffer, sizeof(buffer),
                  "got %08X %08X expect %08X %08X", left, right, expect_left, expect_right);
    error = buffer;
    return false;
}

}  // namespace

std::string SelfCheck() {
    std::string error;

    const uint8_t zero_key[8] = {0};
    const uint8_t zero_plain[8] = {0};
    if (!CheckVector(zero_key, sizeof(zero_key), zero_plain,
                     0x4EF99745u, 0x6198DD78u, error))
        return "zero key/plain: " + error;

    const uint8_t ones_key[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    const uint8_t ones_plain[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    if (!CheckVector(ones_key, sizeof(ones_key), ones_plain,
                     0x51866FD5u, 0xB85ECB8Au, error))
        return "ones key/plain: " + error;

    const uint8_t seq_key[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};
    const uint8_t seq_plain[8] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11};
    if (!CheckVector(seq_key, sizeof(seq_key), seq_plain,
                     0x61F9C380u, 0x2281B096u, error))
        return "sequence key/plain: " + error;

    // 往返一致性：加密后解密必须还原
    Cipher cipher(kTdxGbbqKey, 12);
    uint32_t left = 0x01234567u;
    uint32_t right = 0x89ABCDEFu;
    const uint32_t origin_left = left;
    const uint32_t origin_right = right;
    cipher.EncryptBlock(left, right);
    if (left == origin_left && right == origin_right)
        return "encrypt did not change the block";
    cipher.DecryptBlock(left, right);
    if (left != origin_left || right != origin_right)
        return "encrypt/decrypt round trip mismatch";

    return std::string();
}

}  // namespace blowfish
