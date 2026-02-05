#ifndef INCLUDE_COMMON_JSON_HELPER_H
#define INCLUDE_COMMON_JSON_HELPER_H

#include <optional>
#include <string>
#include <cstdint>
#include <type_traits>
#include <cassert>
#include <rapidjson/document.h>

namespace jsonHelper {

namespace details {

inline std::optional<int> getInt(rapidjson::Value& value, const std::string& key) {
    if (!value.HasMember(key.c_str())) return std::nullopt;
    rapidjson::Value& m = value[key.c_str()];
    if (!m.IsInt()) return std::nullopt;
    return m.GetInt();
}

inline std::optional<int64_t> getInt64(rapidjson::Value& value, const std::string& key) {
    if (!value.HasMember(key.c_str())) return std::nullopt;
    rapidjson::Value& m = value[key.c_str()];
    if (!m.IsInt64()) return std::nullopt;
    return m.GetInt64();
}

inline std::optional<uint64_t> getUint64(rapidjson::Value& value, const std::string& key) {
    if (!value.HasMember(key.c_str())) return std::nullopt;
    rapidjson::Value& m = value[key.c_str()];
    if (!m.IsUint64()) return std::nullopt;
    return m.GetUint64();
}

inline std::optional<std::string> getString(rapidjson::Value& value, const std::string& key) {
    if (!value.HasMember(key.c_str())) return std::nullopt;
    rapidjson::Value& m = value[key.c_str()];
    if (!m.IsString()) return std::nullopt;
    return std::string(m.GetString());
}

} // namespace details

// -------- Reading helpers --------
template<class T>
inline std::optional<T> getValue(rapidjson::Value& value, const std::string& key) {
    if constexpr (std::is_same_v<T, int>) {
        return details::getInt(value, key);
    } else if constexpr (std::is_same_v<T, int64_t> || std::is_same_v<T, long long>) {
        return details::getInt64(value, key);
    } else if constexpr (std::is_same_v<T, uint64_t> || std::is_same_v<T, unsigned long long>) {
        return details::getUint64(value, key);
    } else if constexpr (std::is_same_v<T, std::string>) {
        return details::getString(value, key);
    } else {
        return std::nullopt;
    }
}

// -------- Writing helpers --------
inline void insertValue(rapidjson::Value& obj, const std::string& key,
                        const int& v, rapidjson::MemoryPoolAllocator<>& a) {
    assert(obj.IsObject());
    rapidjson::Value k; k.SetString(key.c_str(), a);
    rapidjson::Value x; x.SetInt(v);
    obj.AddMember(k, x, a);
}

inline void insertValue(rapidjson::Value& obj, const std::string& key,
                        const int64_t& v, rapidjson::MemoryPoolAllocator<>& a) {
    assert(obj.IsObject());
    rapidjson::Value k; k.SetString(key.c_str(), a);
    rapidjson::Value x; x.SetInt64(v);
    obj.AddMember(k, x, a);
}

inline void insertValue(rapidjson::Value& obj, const std::string& key,
                        const uint64_t& v, rapidjson::MemoryPoolAllocator<>& a) {
    assert(obj.IsObject());
    rapidjson::Value k; k.SetString(key.c_str(), a);
    rapidjson::Value x; x.SetUint64(v);
    obj.AddMember(k, x, a);
}

// pratique si tu utilises unsigned long long
inline void insertValue(rapidjson::Value& obj, const std::string& key,
                        const unsigned long long& v, rapidjson::MemoryPoolAllocator<>& a) {
    insertValue(obj, key, static_cast<uint64_t>(v), a);
}

inline void insertValue(rapidjson::Value& obj, const std::string& key,
                        const std::string& v, rapidjson::MemoryPoolAllocator<>& a) {
    assert(obj.IsObject());
    rapidjson::Value k; k.SetString(key.c_str(), a);
    rapidjson::Value x; x.SetString(v.c_str(), a);
    obj.AddMember(k, x, a);
}

} // namespace jsonHelper

#endif // INCLUDE_COMMON_JSON_HELPER_H
