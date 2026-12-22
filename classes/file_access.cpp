// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "file_access.h"
#include "core/class_db.h"
#include <filesystem>
#include <cstring>

namespace fs = std::filesystem;

/*ciclo de vida*/

FileAccess::~FileAccess() {
    close();
}

/*apertura y utilidades estaticas*/

Ref<FileAccess> FileAccess::open(const String& p_path, ModeFlags p_mode, bool p_atomic_write) {
    Ref<FileAccess> file = new FileAccess();
    if (!file->_open_internal(p_path, p_mode, p_atomic_write)) {
        return Ref<FileAccess>();
    }
    return file;
}

bool FileAccess::_open_internal(const String& p_path, ModeFlags p_mode, bool p_atomic_write) {
    if (p_path.empty()) {
        last_error = "Ruta de archivo vacia.";
        return false;
    }

    target_path = p_path;
    mode = p_mode;
    file_flags = 0;

    // La escritura atomica aplica unicamente cuando se crea o sobrescribe un archivo completo
    bool use_atomic = p_atomic_write && (p_mode == ModeFlags::Write || p_mode == ModeFlags::WriteRead);
    if (use_atomic) file_flags |= FLAG_ATOMIC_WRITE;

    // Asegura que los directorios padre existan antes de abrir en modo escritura
    if (p_mode != ModeFlags::Read) {
        std::error_code ec;
        fs::path parent = fs::path(p_path).parent_path();
        if (!parent.empty() && !fs::exists(parent, ec)) {
            fs::create_directories(parent, ec);
            if (ec) {
                last_error = "No se pudo crear el directorio padre: " + ec.message();
                return false;
            }
        }
    }

    // Siempre abre en modo binario para evitar alteraciones automaticas de CRLF entre plataformas
    std::ios::openmode flags = std::ios::binary;
    switch (p_mode) {
        case ModeFlags::Read:      flags |= std::ios::in; break;
        case ModeFlags::Write:     flags |= std::ios::out | std::ios::trunc; break;
        case ModeFlags::ReadWrite: flags |= std::ios::in | std::ios::out; break;
        case ModeFlags::WriteRead: flags |= std::ios::in | std::ios::out | std::ios::trunc; break;
        case ModeFlags::Append:    flags |= std::ios::out | std::ios::app; break;
    }

    String open_target = target_path;
    if (use_atomic) {
        temp_path = target_path + ".tmp";
        open_target = temp_path;
    }

    stream.open(open_target, flags);
    if (!stream.is_open()) {
        last_error = "No se pudo abrir el archivo: " + open_target;
        file_flags &= static_cast<uint8_t>(~FLAG_ATOMIC_WRITE);
        temp_path.clear();
        return false;
    }

    return true;
}

bool FileAccess::file_exists(const String& p_path) {
    std::error_code ec;
    return fs::is_regular_file(fs::path(p_path), ec);
}

bool FileAccess::dir_exists(const String& p_path) {
    std::error_code ec;
    return fs::is_directory(fs::path(p_path), ec);
}

bool FileAccess::make_dir_recursive(const String& p_path) {
    if (p_path.empty()) return false;
    std::error_code ec;
    fs::create_directories(fs::path(p_path), ec);
    return !ec;
}

bool FileAccess::remove_file(const String& p_path) {
    std::error_code ec;
    return fs::remove(fs::path(p_path), ec);
}

String FileAccess::get_file_as_string(const String& p_path) {
    Ref<FileAccess> file = open(p_path, ModeFlags::Read);
    if (!file.is_valid()) return "";
    return file->get_as_text();
}

std::vector<uint8_t> FileAccess::get_file_as_bytes(const String& p_path) {
    Ref<FileAccess> file = open(p_path, ModeFlags::Read);
    if (!file.is_valid()) return {};
    return file->get_buffer(file->get_length());
}

bool FileAccess::store_string_atomic(const String& p_path, const String& p_content) {
    Ref<FileAccess> file = open(p_path, ModeFlags::Write, true);
    if (!file.is_valid()) return false;
    if (!file->store_string(p_content)) {
        file->abort();
        return false;
    }
    return file->close();
}

/*control de flujo*/

void FileAccess::flush() {
    if (stream.is_open()) {
        stream.flush();
    }
}

bool FileAccess::close() {
    if (!stream.is_open()) return true;

    if (mode != ModeFlags::Read) {
        stream.flush();
        if (stream.fail()) {
            file_flags |= FLAG_WRITE_FAILED;
        }
    }

    stream.close();

    // Si es escritura atomica, reemplaza el archivo destino solo cuando todo se escribio sin errores
    if ((file_flags & FLAG_ATOMIC_WRITE) && !temp_path.empty()) {
        std::error_code ec;
        if (file_flags & FLAG_WRITE_FAILED) {
            fs::remove(fs::path(temp_path), ec);
            file_flags &= static_cast<uint8_t>(~FLAG_ATOMIC_WRITE);
            temp_path.clear();
            last_error = "Escritura abortada por error de flujo; archivo original preservado.";
            return false;
        }

        fs::rename(fs::path(temp_path), fs::path(target_path), ec);
        file_flags &= static_cast<uint8_t>(~FLAG_ATOMIC_WRITE);
        temp_path.clear();

        if (ec) {
            last_error = "Error al renombrar archivo temporal: " + ec.message();
            return false;
        }
    }

    return (file_flags & FLAG_WRITE_FAILED) == 0;
}

void FileAccess::abort() {
    file_flags |= FLAG_WRITE_FAILED;
    close();
}

size_t FileAccess::get_length() {
    if (!stream.is_open()) return 0;

    std::streampos current = stream.tellg();
    stream.seekg(0, std::ios::end);
    std::streampos end_pos = stream.tellg();
    stream.seekg(current);

    return (end_pos > 0) ? static_cast<size_t>(end_pos) : 0;
}

size_t FileAccess::get_position() {
    if (!stream.is_open()) return 0;
    std::streampos pos = (mode == ModeFlags::Read) ? stream.tellg() : stream.tellp();
    return (pos > 0) ? static_cast<size_t>(pos) : 0;
}

void FileAccess::seek(size_t p_position) {
    if (!stream.is_open()) return;
    stream.clear();
    stream.seekg(static_cast<std::streamoff>(p_position), std::ios::beg);
    stream.seekp(static_cast<std::streamoff>(p_position), std::ios::beg);
}

void FileAccess::seek_end(int64_t p_offset) {
    if (!stream.is_open()) return;
    stream.clear();
    stream.seekg(static_cast<std::streamoff>(p_offset), std::ios::end);
    stream.seekp(static_cast<std::streamoff>(p_offset), std::ios::end);
}

bool FileAccess::eof_reached() const {
    return !stream.is_open() || stream.eof();
}

/*lectura y escritura de texto*/

String FileAccess::get_as_text() {
    if (!stream.is_open()) return "";

    size_t len = get_length();
    if (len == 0) return "";

    String content(len, '\0');
    seek(0);
    stream.read(content.data(), static_cast<std::streamsize>(len));
    content.resize(static_cast<size_t>(stream.gcount()));
    return content;
}

String FileAccess::get_line() {
    if (!stream.is_open()) return "";

    String line;
    if (!std::getline(stream, line)) return "";

    // Normaliza saltos de linea CRLF de Windows eliminando el retorno de carro final
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

bool FileAccess::store_string(const String& p_text) {
    if (!stream.is_open()) return false;
    if (p_text.empty()) return true;

    stream.write(p_text.data(), static_cast<std::streamsize>(p_text.size()));
    if (stream.fail()) {
        file_flags |= FLAG_WRITE_FAILED;
        return false;
    }
    return true;
}

bool FileAccess::store_line(const String& p_line) {
    if (!store_string(p_line)) return false;
    return store_string("\n");
}

/*lectura y escritura binaria*/

std::vector<uint8_t> FileAccess::get_buffer(size_t p_length) {
    if (!stream.is_open() || p_length == 0) return {};

    std::vector<uint8_t> buffer(p_length);
    stream.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(p_length));
    buffer.resize(static_cast<size_t>(stream.gcount()));
    return buffer;
}

bool FileAccess::store_buffer(const uint8_t* p_data, size_t p_size) {
    if (!stream.is_open()) return false;
    if (!p_data || p_size == 0) return true;

    stream.write(reinterpret_cast<const char*>(p_data), static_cast<std::streamsize>(p_size));
    if (stream.fail()) {
        file_flags |= FLAG_WRITE_FAILED;
        return false;
    }
    return true;
}

bool FileAccess::store_buffer(const std::vector<uint8_t>& p_data) {
    return store_buffer(p_data.data(), p_data.size());
}

uint8_t FileAccess::get_8() {
    uint8_t val = 0;
    if (stream.is_open()) {
        stream.read(reinterpret_cast<char*>(&val), sizeof(val));
    }
    return val;
}

uint32_t FileAccess::get_32() {
    uint32_t val = 0;
    if (stream.is_open()) {
        stream.read(reinterpret_cast<char*>(&val), sizeof(val));
    }
    return val;
}

float FileAccess::get_float() {
    float val = 0.0f;
    if (stream.is_open()) {
        stream.read(reinterpret_cast<char*>(&val), sizeof(val));
    }
    return val;
}

bool FileAccess::store_8(uint8_t p_val) {
    return store_buffer(&p_val, sizeof(p_val));
}

bool FileAccess::store_32(uint32_t p_val) {
    return store_buffer(reinterpret_cast<const uint8_t*>(&p_val), sizeof(p_val));
}

bool FileAccess::store_float(float p_val) {
    return store_buffer(reinterpret_cast<const uint8_t*>(&p_val), sizeof(p_val));
}

/*registro de clase*/

void FileAccess::_bind_methods() {
    ClassDB::bind_method("flush", &FileAccess::flush, "IO");
    ClassDB::bind_method("abort", &FileAccess::abort, "IO");

    ClassDB::bind_enum_constant<FileAccess>("ModeFlags", "Read",      ModeFlags::Read);
    ClassDB::bind_enum_constant<FileAccess>("ModeFlags", "Write",     ModeFlags::Write);
    ClassDB::bind_enum_constant<FileAccess>("ModeFlags", "ReadWrite", ModeFlags::ReadWrite);
    ClassDB::bind_enum_constant<FileAccess>("ModeFlags", "WriteRead", ModeFlags::WriteRead);
    ClassDB::bind_enum_constant<FileAccess>("ModeFlags", "Append",    ModeFlags::Append);

    ClassDB::bind_enum_constant<FileAccess>("SecurityMode", "Plain",     SecurityMode::Plain);
    ClassDB::bind_enum_constant<FileAccess>("SecurityMode", "Encrypted", SecurityMode::Encrypted);
}