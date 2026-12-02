#pragma once
// Blowfish-ECB —— 通达信 gbbq 的解密器（P/S 常量见 BlowfishTables.h）
//
// 逆向依据（TdxW.exe，x64，ImageBase 0x140000000）：
//   0x140063130  密钥 "770303770222"（12 字节 ASCII）→ 构造上下文
//   0x140062CE0  单块解密
//   0x1400632E0  每条 29 字节记录只解前 24 字节（3 个 8 字节块）
//
// **两个坑（文档 11_ §12.2）**：
//   ① 32 位字按【小端】取。x86 代码直接拿 DWORD 进 Feistel、没有 bswap，
//      等价于"字节序反转"的标准 Blowfish。所以解密时必须用 mnemonic 小端读写
//      （本机的 memcpy 天然就是小端，故 DecryptBytes 直接 memcpy）。
//   ② 每条 29 字节里后 5 字节是明文，不能整条解。
//
// 自检：SelfCheck() 跑三组标准向量；若通过，说明 P/S 常量与 key schedule 都对。
#include <cstddef>
#include <cstdint>
#include <string>

namespace blowfish {

class Cipher {
public:
    // key_bytes 通常为 12（通达信）；任意 1..56 字节都支持
    Cipher(const void* key, size_t key_bytes);

    void EncryptBlock(uint32_t& left, uint32_t& right) const;
    void DecryptBlock(uint32_t& left, uint32_t& right) const;

private:
    static uint32_t F(const uint32_t (&s)[4][256], uint32_t half);

    uint32_t p_[18];
    uint32_t s_[4][256];
};

// 按通达信口径解密 8 字节块：两个 32 位字按小端取、解密、再按小端写回
void DecryptBytes(const Cipher& cipher, uint8_t* block);

// 标准向量自检。返回空串 = 通过；否则返回第一条失败说明。
std::string SelfCheck();

// 通达信 gbbq 的固定密钥（ASCII "770303770222"）
extern const char kTdxGbbqKey[13];

}  // namespace blowfish
