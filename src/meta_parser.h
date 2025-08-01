#ifndef META_PARSER_H
#define META_PARSER_H

#include <string>
#include <unordered_set>
#include <cstdint>


struct MetaData {
    uint32_t ip1;
    uint32_t ip2;
    std::unordered_set<std::string> instruments;

    MetaData() : ip1(0), ip2(0) {}
};

/**
 * Parses the meta file at the given path.
 * The first line should contain two IP addresses (space separated).
 * Each subsequent line contains one instrument name.
 * @param metaFilePath Path to the meta file.
 * @param meta Output structure to fill with parsed data.
 * @return true on success, false on error.
 */
bool parseMetaFile(const std::string& metaFilePath, MetaData &meta);

#endif // META_PARSER_H
