#pragma once

#include <stdint.h>
#include <string>

namespace Network::HTTP {

enum class Method : uint8_t
{
    Unspecified = 0,

    // Common methods
    Get,    // Get resource with no changes
    Put,    // Replace resource or create it
    Post,   // Send data to be proceed
    Delete, // Remove resource

    // A bit more complex methods
    Patch,      // Replace only changed fields
    Head,       // Get headers of a resource instead of it loading
    Options,    // Get supported methods and parameters
    Trace,      // Get path server got for proxy checks (blocked by default)
};

/**
 * @brief toString  Get string representation of a method type
 * @param method
 * @return
 */
constexpr std::string_view toString(Method method) {
    switch (method)
    {
        case Method::Unspecified: return "Unspecified";

        case Method::Get:       return "GET";
        case Method::Put:       return "PUT";
        case Method::Post:      return "POST";
        case Method::Delete:    return "DELETE";

        case Method::Patch:     return "PATCH";
        case Method::Head:      return "HEAD";
        case Method::Options:   return "OPTIONS";
        case Method::Trace:     return "TRACE";
    }
    return "";
}

/**
 * @brief methodFromString    Get method type from a string
 * @param method
 * @return
 */
constexpr Method methodFromString(std::string_view method) {
#define CONVERT_FROM_STRING(methName, methType) if (method == methName) [[likely]] { return Method::methType; }

    CONVERT_FROM_STRING("GET",        Get)
    CONVERT_FROM_STRING("POST",       Post)
    CONVERT_FROM_STRING("PATCH",      Patch)
    CONVERT_FROM_STRING("PUT",        Put)
    CONVERT_FROM_STRING("DELETE",     Delete)
    CONVERT_FROM_STRING("HEAD",       Head)
    CONVERT_FROM_STRING("OPTIONS",    Options)
    CONVERT_FROM_STRING("TRACE",      Trace)

    return Method::Unspecified;
#undef CONVERT_FROM_STRING
}

/**
 * @brief The BodyType enum Body type of a packet
 */
enum class BodyType : uint8_t
{
    Unspecified = 0,

    // Text types
    TextPlain,  // text/plain
    TextHtml,   // text/html
    TextCss,    // text/css

    AppJson,        // application/json
    AppXml,         // application/xml or text/xml
    AppJavaScript,  // application/javascript

    AppBlob,        // application/octet-stream
    Image,          // image/*
    Audio,          // audio/*
    Video,          // video/*
    AppPdf,         // application/pdf
    AppArchive,     // application/*
};

/**
 * @brief toString  Get string representation of a method type
 * @param method
 * @return
 */
constexpr std::string_view toString(BodyType type) {
    switch (type)
    {
        case BodyType::TextPlain:   return "text/plain";
        case BodyType::TextHtml:    return "text/html";
        case BodyType::TextCss:     return "text/css";

        case BodyType::AppJson:         return "application/json";
        case BodyType::AppXml:          return "application/xml";
        case BodyType::AppJavaScript:   return "application/javascript";

        case BodyType::AppBlob:     return "application/octet-stream";

        default: return "";
    }
}

/**
 * @brief typeFromString    Get body type from a string
 * @param bodyText
 * @return
 */
constexpr BodyType typeFromString(std::string_view bodyText) {
#define CONVERT_FROM_STRING(typeName, typeType) if (bodyText == typeName) [[likely]] { return BodyType::typeType; }

    CONVERT_FROM_STRING("text/plain",                TextPlain)
    CONVERT_FROM_STRING("text/html",                 TextHtml)
    CONVERT_FROM_STRING("text/css",                  TextCss)

    CONVERT_FROM_STRING("application/json",          AppJson)
    CONVERT_FROM_STRING("application/xml",           AppXml)
    CONVERT_FROM_STRING("text/xml",                  AppXml)
    CONVERT_FROM_STRING("application/javascript",    AppJavaScript)

    CONVERT_FROM_STRING("application/octet-stream",  AppBlob)
    CONVERT_FROM_STRING("application/pdf",           AppPdf)

#undef CONVERT_FROM_STRING

    auto hasPrefix = [](std::string_view text, std::string_view prefix) {
        return text.size() >= prefix.size() && text.rfind(prefix, 0) == 0;
    };

    if (hasPrefix(bodyText, "image/"))  { return BodyType::Image; }
    if (hasPrefix(bodyText, "audio/"))  { return BodyType::Audio; }
    if (hasPrefix(bodyText, "video/"))  { return BodyType::Video; }
    if (hasPrefix(bodyText, "application/")) { return BodyType::AppArchive; }

    return BodyType::Unspecified;
}

/**
 * @brief The SecurityParameters class  Parameters for a server class
 */
struct SecurityParameters
{
    std::string certFile {};
    std::string privKeyFile {};
};

}