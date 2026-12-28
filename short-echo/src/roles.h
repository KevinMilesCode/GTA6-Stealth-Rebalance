#pragma once
// Kerosene 0.14.5 peds.txt. Only these models take part in normal check-ins.
// Family limits grouping when the game provides no explicit squad.
namespace echo {
enum class Tier : unsigned { None, Organized, Private, Estate, Elite, Test };
struct Role { uint64_t key; Tier tier; unsigned family; };
inline constexpr Role roles[] = {
    {0x052C28DD4E645BE0ULL, Tier::Organized, 8},  // g_m_m_coa_cartel_00
    {0x0C97856545CC05F1ULL, Tier::Organized, 4},  // g_m_m_cmp_indwg_grd_00
    {0x0CF7D6E42B585A9FULL, Tier::Estate, 12},  // g_m_m_penthouse_security_00
    {0x0E84B9588F32D6CFULL, Tier::Organized, 2},  // g_m_m_cmp_chop_grd_00
    {0x0F020235CF8C75C3ULL, Tier::Private, 10},  // s_m_x_aa_securityguard_00
    {0x15F5FCD02A72293BULL, Tier::Private, 10},  // s_f_x_aa_securityguard_00
    {0x1DB6838691F188B1ULL, Tier::Estate, 13},  // s_f_x_aa_privatesecurityhighend_00
    {0x24EBDE8C8D81E063ULL, Tier::Organized, 2},  // g_m_m_cmp_chop_00
    {0x338C29CB996D7D58ULL, Tier::Estate, 13},  // s_m_x_aa_privatesecurityhighend_00
    {0x3FDCA8BFD9F800AEULL, Tier::Elite, 15},  // s_m_x_aa_navycombat_00
    {0x416BE529F9324D33ULL, Tier::Estate, 13},  // s_m_x_aa_privatesecurityhigh_00
    {0x4C526F3BBA2D8444ULL, Tier::Private, 11},  // s_m_x_privatesecuritybodyguard_00
    {0x51048E72E85EB5C5ULL, Tier::Private, 9},  // s_m_x_aa_securityguardwarehouse_00
    {0x60EF4825CE79BDFEULL, Tier::Organized, 7},  // g_m_m_italian_mafia_00
    {0x624C16A7FC448480ULL, Tier::Private, 11},  // s_f_x_di_privatesecurity_00
    {0x68DB25F75050B20CULL, Tier::Organized, 5},  // g_m_m_cmp_wpnex_00
    {0x708B2157705DF8BCULL, Tier::Organized, 1},  // g_m_m_cmp_ccart_grd_00
    {0x7836282484C64B0BULL, Tier::Elite, 14},  // s_m_x_aa_coastguardtacticallight_00
    {0x78887FE89F963AE0ULL, Tier::Organized, 5},  // g_m_m_cmp_wpnex_grd_00
    {0x89EA2441B3E2733EULL, Tier::Organized, 7},  // g_m_m_italian_mafia_02
    {0x8B26CEBE69D22564ULL, Tier::Organized, 4},  // g_m_m_cmp_indwg_00
    {0x932B9BE7DE2F92F8ULL, Tier::Organized, 3},  // g_m_m_cmp_cmush_00
    {0x9840711075AE2DD8ULL, Tier::Elite, 14},  // s_m_x_aa_elitecoastguardheavy_00
    {0xAFC1AF61FA615800ULL, Tier::Estate, 12},  // g_m_m_penthouse_security_01
    {0xB6652B39F971B7F6ULL, Tier::Private, 11},  // s_m_x_di_privatesecurity_00
    {0xB8728E14ED8561C8ULL, Tier::Organized, 7},  // g_m_m_italian_mafia_01
    {0xBE4BEFBBA7BE8A4DULL, Tier::Elite, 14},  // s_m_x_aa_coastguardtacticalheavy_00
    {0xBEBFDB72998D5E23ULL, Tier::Organized, 6},  // g_m_m_cmp_drgkp_grd_00
    {0xE3A6DDD7804AD39DULL, Tier::Organized, 3},  // g_m_m_cmp_cmush_grd_00
    {0xE4FC08F0EA154ED0ULL, Tier::Elite, 14},  // s_m_x_aa_elitecoastguardlight_00
    {0xE530E201D561E896ULL, Tier::Organized, 1},  // g_m_m_cmp_ccart_00
    {0xEE7356B24682FB94ULL, Tier::Elite, 14},  // s_m_x_aa_elitecoastguard_00
    {0xF2F705FE98F8F648ULL, Tier::Private, 9},  // s_f_x_aa_securityguardwarehouse_00
};
inline Role roleOf(uint64_t model) {
    auto it=std::lower_bound(std::begin(roles),std::end(roles),model,
        [](Role r,uint64_t key){return r.key<key;});
    return it!=std::end(roles) && it->key==model ? *it : Role{};
}
}
