#pragma once
#include "native.h"

namespace echo {
// Walk only root -> active character -> locker -> held model -> base(s) -> parts.
// The separate character slots are important even when both leads own the same gun.
constexpr Cell Jason=0xFBF1DAE41545B75DULL, Lucia=0x6B13B6B43F959856ULL;
constexpr U32 JasonSlot=0xD07C7F8D, LuciaSlot=0xDEA71BFA;
struct alignas(16) Guid { Cell words[4]{}; bool valid() const { return words[0] || words[1]; } };
struct alignas(16) Record {
    uint8_t bytes[128]{};
    U32 word(size_t i) const { U32 v; std::memcpy(&v,bytes+i,4); return v; }
    Guid guid(size_t i=0) const { Guid v; std::memcpy(v.words,bytes+i,16); return v; }
    U32 item() const { return word(0x10); }
    U32 slot() const { return word(0x24); }
    bool fitted() const { return bytes[0x28]!=0; }
    U32 count() const { return word(0x38); }
};
enum class Fit { Unknown, Plain, Suppressed };
struct Inventory {
    U32 inv;
    int budget=384;
    const char* reason="inventory unreadable";
    bool get(Guid g, Record& r) {
        r={};
        return g.valid() && budget-- > 0 && call(id::Item,{inv,ptr(&g),ptr(&r),0}).yes()
            && r.guid().valid();
    }
    bool child(const Record& owner,U32 i,Record& result) {
        Guid g=owner.guid();
        result={};
        return g.valid() && budget-- > 0 && call(id::Child,{inv,ptr(&g),i,ptr(&result)}).yes()
            && result.guid().valid();
    }
    bool find(const Record& parent,U32 item,U32 slot,Record& out) {
        if (parent.count()>256) return false;
        for (U32 i=0;i<parent.count();++i) {
            if (!child(parent,i,out)) return false;
            if (out.item()==item && out.slot()==slot) return true;
        }
        return false;
    }
    bool root(Record& out) {
        Guid empty{},g{};
        if (!call(id::Find,{inv,ptr(&empty),0x350BCC77,0x3DABBFA7,ptr(&g)}).yes()) return false;
        for (int i=0;i<8 && get(g,out);++i) {
            g=out.guid(0x14);
            if (!g.valid()) return out.item()==0x48C58E62;
        }
        return false;
    }
    Fit inspect(const Record& gun,U32 baseSlot) {
        if (gun.count()>128) return Fit::Unknown;
        bool foundBase=false, suppressed=false;
        for (U32 i=0;i<gun.count();++i) {
            Record base;
            if (!child(gun,i,base)) return Fit::Unknown;
            if (base.slot()!=baseSlot) continue;
            foundBase=true;
            if (base.count()>128) return Fit::Unknown;
            for (U32 n=0;n<base.count();++n) {
                Record part;
                if (!child(base,n,part)) return Fit::Unknown;
                if (!part.fitted()) continue;
                for (const auto& row:parts)
                    if (row.gun==gun.item() && row.slot==part.slot() && row.part==part.item())
                        suppressed=true;
            }
        }
        if (!foundBase) return Fit::Unknown;
        return suppressed ? Fit::Suppressed : Fit::Plain;
    }
    Fit check(Cell lead,U32 weapon) {
        if (!inv || inv==UINT32_MAX) return Fit::Unknown;
        if (lead!=Jason && lead!=Lucia) { reason="unknown lead"; return Fit::Unknown; }
        U32 slot=0;
        for (const auto& row:parts) if (row.gun==weapon) { slot=row.baseSlot; break; }
        if (!slot) { reason="no catalogued suppressor"; return Fit::Unknown; }
        Record top,who,locker;
        reason="inventory root unreadable";
        if (!root(top)) return Fit::Unknown;
        reason="character slot unreadable";
        if (!find(top,0x4F31C2D3,lead==Jason ? JasonSlot : LuciaSlot,who)) return Fit::Unknown;
        reason="locker unreadable";
        if (!find(who,0x7A2BBA25,0x5FF915FB,locker) || locker.count()>256) return Fit::Unknown;
        Fit result=Fit::Unknown;
        // A locker may contain multiple copies with no equipped marker. Require agreement.
        for (U32 i=0;i<locker.count();++i) {
            Record gun;
            reason="locker child unreadable";
            if (!child(locker,i,gun)) return Fit::Unknown;
            if (gun.item()!=weapon || (gun.slot()!=0x7A78C04D && gun.slot()!=0xB0D77466
                && gun.slot()!=0x1D2757A5)) continue;
            Fit f=inspect(gun,slot);
            if (f==Fit::Unknown) { reason="parts unreadable"; return f; }
            if (result!=Fit::Unknown && f!=result) { reason="mixed copies"; return Fit::Unknown; }
            result=f;
        }
        reason=result==Fit::Unknown ? "gun absent" : result==Fit::Plain ? "plain" : "suppressed";
        return result;
    }
};
}
