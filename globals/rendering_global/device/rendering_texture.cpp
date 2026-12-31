// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "rendering_texture.h"
#include "rendering_geometry.h"
#if defined(__EMSCRIPTEN__)
#include <GLES3/gl3.h>
#else
#include <glad/glad.h>
#endif

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

/*ciclo de vida*/

RenderingTexture::~RenderingTexture() {
    release();
}

RenderingTexture::RenderingTexture(RenderingTexture&& p_other) noexcept
    : m_texture_id(p_other.m_texture_id), m_width(p_other.m_width), m_height(p_other.m_height) {
    p_other.m_texture_id = 0;
    p_other.m_width = 0;
    p_other.m_height = 0;
}

RenderingTexture& RenderingTexture::operator=(RenderingTexture&& p_other) noexcept {
    // evita autoasignacion antes de transferir la propiedad del handle de opengl
    if (this != &p_other) {
        release();
        m_texture_id = p_other.m_texture_id;
        m_width = p_other.m_width;
        m_height = p_other.m_height;

        p_other.m_texture_id = 0;
        p_other.m_width = 0;
        p_other.m_height = 0;
    }
    return *this;
}

void RenderingTexture::release() {
    if (m_texture_id != 0) {
        glDeleteTextures(1, &m_texture_id);
        m_texture_id = 0;
        m_width = 0;
        m_height = 0;
    }
}

/*carga y creacion*/

bool RenderingTexture::load_from_file(const std::string& p_filepath, bool p_filter_linear) {
    // desactiva inversion vertical para coincidir con la proyeccion ortografica superior izquierda
    stbi_set_flip_vertically_on_load(false);

    int width = 0, height = 0, channels = 0;
    stbi_uc* data = stbi_load(p_filepath.c_str(), &width, &height, &channels, 4);

    if (!data) {
        return false;
    }

    bool success = create_from_rgba8(width, height, data, p_filter_linear, p_filter_linear);
    stbi_image_free(data);

    return success;
}

bool RenderingTexture::load_from_memory(const uint8_t* p_buffer, size_t p_size, bool p_filter_linear) {
    // descarta buffers vacios o punteros nulos antes de invocar al decodificador
    if (!p_buffer || p_size == 0) {
        return false;
    }

    stbi_set_flip_vertically_on_load(false);

    int width = 0, height = 0, channels = 0;
    stbi_uc* data = stbi_load_from_memory(
        p_buffer,
        static_cast<int>(p_size),
        &width,
        &height,
        &channels,
        4
    );

    // aborta si el stream en memoria no corresponde a un formato de imagen soportado
    if (!data) {
        return false;
    }

    bool success = create_from_rgba8(width, height, data, p_filter_linear, p_filter_linear);
    stbi_image_free(data);

    return success;
}

bool RenderingTexture::create_from_memory(uint32_t p_width, uint32_t p_height, const uint8_t* p_pixels, bool p_filter_linear) {
    return create_from_rgba8(static_cast<int>(p_width), static_cast<int>(p_height), p_pixels, p_filter_linear);
}

bool RenderingTexture::create_from_rgba8(int p_width, int p_height, const uint8_t* p_pixels, bool p_filter_linear, bool p_generate_mipmaps) {
    // valida dimensiones y puntero de pixeles antes de operar sobre el contexto grafico
    if (p_width <= 0 || p_height <= 0 || !p_pixels) return false;

    // genera un nuevo identificador solo si la textura no estaba creada previamente
    if (m_texture_id == 0) {
        glGenTextures(1, &m_texture_id);
    }

    glBindTexture(GL_TEXTURE_2D, m_texture_id);

    // alinea desempaquetado a 1 byte y transfiere el buffer rgba8 a memoria de video
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, p_width, p_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, p_pixels);

    // usa mipmaps solo en imagenes e iconos para no difuminar atlas de fuentes
    if (p_filter_linear && p_generate_mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else {
        GLint filter = p_filter_linear ? GL_LINEAR : GL_NEAREST;
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    }

    // configura envoltura clamp_to_edge para evitar sangrado en bordes transparentes
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);

    m_width = static_cast<uint32_t>(p_width);
    m_height = static_cast<uint32_t>(p_height);
    return true;
}

/*acceso y modificacion*/

void RenderingTexture::set_id(uint32_t p_id) {
    if (m_texture_id != p_id) {
        release();
        m_texture_id = p_id;
    }
}

void RenderingTexture::set_size(const Size2i& p_size) {
    m_width = static_cast<uint32_t>(p_size.width > 0 ? p_size.width : 0);
    m_height = static_cast<uint32_t>(p_size.height > 0 ? p_size.height : 0);
}

void RenderingTexture::set_native_handle(uint32_t p_texture_id, uint32_t p_width, uint32_t p_height) {
    if (m_texture_id != p_texture_id) {
        release();
        m_texture_id = p_texture_id;
    }
    m_width = p_width;
    m_height = p_height;
}

/*enlace y renderizado*/

void RenderingTexture::bind(uint32_t p_slot) const {
    glActiveTexture(GL_TEXTURE0 + p_slot);
    glBindTexture(GL_TEXTURE_2D, m_texture_id);
}

void RenderingTexture::unbind() const {
    glBindTexture(GL_TEXTURE_2D, 0);
}

void RenderingTexture::draw(
    RenderingGeometry* p_geometry,
    const Rect2& p_rect,
    const Color& p_modulate,
    const Rect2& p_src_rect
) const {
    if (!p_geometry || m_texture_id == 0) return;

    Rect2 r = p_rect.abs();
    Vector2 v0 = r.position;
    Vector2 v1 = r.position + Vector2(r.size.x, 0.0f);
    Vector2 v2 = r.position + r.size;
    Vector2 v3 = r.position + Vector2(0.0f, r.size.y);

    Vector2 uv0 = p_src_rect.position;
    Vector2 uv1 = p_src_rect.position + Vector2(p_src_rect.size.x, 0.0f);
    Vector2 uv2 = p_src_rect.position + p_src_rect.size;
    Vector2 uv3 = p_src_rect.position + Vector2(0.0f, p_src_rect.size.y);

    draw_quad(p_geometry, v0, v1, v2, v3, uv0, uv1, uv2, uv3, p_modulate);
}

void RenderingTexture::draw_quad(
    RenderingGeometry* p_geometry,
    const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
    const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
    const Color& p_color
) const {
    if (!p_geometry || m_texture_id == 0) return;

    p_geometry->push_quad(v0, v1, v2, v3, uv0, uv1, uv2, uv3, p_color, m_texture_id);
}