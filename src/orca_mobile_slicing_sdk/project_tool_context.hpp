#pragma once
#include "project_support.hpp"
namespace orca::mobile::slicing {
inline constexpr const char* tool_canonical_encoding="semantic-json-numbers-v1";
Json tool_semantic_json(const Json&);
std::string tool_canonical_hash(const Json&);
bool has_tool_canonical(const Json&);
std::string project_journal_hash(const Json&);
void initialize_instance_alias(LoadedProject&);
Json instance_tool_descriptor(const LoadedProject&);
Json normalize_instance_matrix(const LoadedProject&,const Json&,const Json&,const Json&,const std::string&);
void replay_instance_matrix(LoadedProject&,const Json&,const Json&);
}
