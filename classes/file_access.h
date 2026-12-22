// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/ref_counted.h"
#include <fstream>
#include <vector>
#include <cstdint>

class FileAccess : public RefCounted {
    CLASS_TYPE(FileAccess, RefCounted);

public:
    /*tipos y enums*/

    // Modos de apertura de flujo para lectura, escritura y anexado
    enum class ModeFlags : uint8_t {
        Read,
        Write,
        ReadWrite,
        WriteRead,
        Append
    };

    // Modo de codificacion reservado para futura encriptacion o compresion
    enum class SecurityMode : uint8_t {
        Plain,
        Encrypted
    };

    /*ciclo de vida*/
    FileAccess() = default;
    virtual ~FileAccess() override;

    /*apertura y utilidades estaticas*/
    static Ref<FileAccess> open(const String& p_path, ModeFlags p_mode, bool p_atomic_write = false);

    static bool file_exists(const String& p_path);
    static bool dir_exists(const String& p_path);
    static bool make_dir_recursive(const String& p_path);
    static bool remove_file(const String& p_path);

    static String get_file_as_string(const String& p_path);
    static std::vector<uint8_t> get_file_as_bytes(const String& p_path);
    static bool store_string_atomic(const String& p_path, const String& p_content);

    /*control de flujo*/
    bool is_open() const { return stream.is_open(); }
    void flush();
    bool close();
    void abort();

    const String& get_path() const { return target_path; }
    const String& get_last_error() const { return last_error; }
    SecurityMode get_security_mode() const { return security_mode; }

    size_t get_length();
    size_t get_position();
    void seek(size_t p_position);
    void seek_end(int64_t p_offset = 0);
    bool eof_reached() const;

    /*lectura y escritura de texto*/
    String get_as_text();
    String get_line();
    bool store_string(const String& p_text);
    bool store_line(const String& p_line);

    /*lectura y escritura binaria*/
    std::vector<uint8_t> get_buffer(size_t p_length);
    bool store_buffer(const uint8_t* p_data, size_t p_size);
    bool store_buffer(const std::vector<uint8_t>& p_data);

    uint8_t get_8();
    uint32_t get_32();
    float get_float();

    bool store_8(uint8_t p_val);
    bool store_32(uint32_t p_val);
    bool store_float(float p_val);

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_ATOMIC_WRITE = 1u << 0;
    static constexpr uint8_t FLAG_WRITE_FAILED = 1u << 1;

    /*estado interno*/
    std::fstream stream;
    String target_path;
    String temp_path;
    String last_error;
    ModeFlags mode = ModeFlags::Read;
    SecurityMode security_mode = SecurityMode::Plain;
    uint8_t file_flags = 0;

    bool _open_internal(const String& p_path, ModeFlags p_mode, bool p_atomic_write);
};