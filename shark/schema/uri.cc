// Copyright (C) 2026 Kumo inc. and its affiliates. All Rights Reserved.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//

#include <shark/common/clog.h>
#include <shark/schema/schema_defines.h>
#include <shark/schema/schema_pool_api.h>
#include <shark/schema/uri.h>

#include <filesystem>

#include <turbo/strings/str_replace.h>

namespace shark {
namespace {

std::string annotation_text(const SchemaStruct* item, std::string_view key) {
    if (item == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < item->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = item->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != key) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value != nullptr && value->kind() == SchemaConstValue::Kind::STRING && !value->string_value().empty()) {
            return value->string_value();
        }
    }
    return {};
}

std::string field_type_text(const SchemaField* field) {
    if (field == nullptr) {
        return {};
    }
    for (uint32_t i = 0; i < field->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = field->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kTypeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value != nullptr && value->kind() == SchemaConstValue::Kind::STRING && !value->string_value().empty()) {
            return value->string_value();
        }
    }
    return {};
}

std::string container_head(const SchemaStruct* defined, const SchemaField* field) {
    const std::string from_field = field_type_text(field);
    if (!from_field.empty()) {
        return from_field;
    }
    const std::string annotated = annotation_text(defined, kTypeKey);
    if (!annotated.empty()) {
        return annotated;
    }
    const std::string& full_name = defined->full_name_without_package();
    const std::size_t args = full_name.find('<');
    const std::string head = args == std::string::npos ? full_name : full_name.substr(0, args);
    return turbo::StrReplaceAll(head, {{".", "::"}});
}

}  // namespace

std::string spell_type(const SchemaTypeName* written, const SchemaType* resolved, const SchemaField* field) {
    if (written != nullptr && written->is_parameter()) {
        return written->name();
    }
    if (resolved == nullptr && written != nullptr) {
        resolved = written->type();
    }
    if (resolved == nullptr) {
        return {};
    }
    const SchemaStruct* defined = resolved->as_struct();
    if (defined != nullptr && defined->generic()) {
        const uint32_t expect = defined->parameter_size();
        const uint32_t actual = written == nullptr ? 0 : written->argument_size();
        if (written == defined->type_name() && actual == 0 && expect > 0) {
            const std::string head = container_head(defined, field);
            if (head.empty()) {
                return {};
            }
            std::string args;
            for (uint32_t i = 0; i < expect; ++i) {
                if (!args.empty()) {
                    args.append(", ");
                }
                args.append(defined->parameter_name(i));
            }
            return head + "<" + args + ">";
        }
        if (written == nullptr || actual != expect) {
            const std::string where = field != nullptr ? field->full_name() : written == nullptr ? std::string{} : written->name();
            shark::common::report_error(where + " field type argument count mismatch");
            return {};
        }
        const std::string head = container_head(defined, field);
        if (head.empty()) {
            return {};
        }
        std::string args;
        for (uint32_t i = 0; i < actual; ++i) {
            const SchemaTypeName* argument = written->argument(i);
            const std::string spelled = spell_type(argument, argument == nullptr ? nullptr : argument->type(), nullptr);
            if (spelled.empty()) {
                return {};
            }
            if (!args.empty()) {
                args.append(", ");
            }
            args.append(spelled);
        }
        return head + "<" + args + ">";
    }
    for (uint32_t i = 0; i < resolved->annotation_size(); ++i) {
        const SchemaAnnotation* annotation = resolved->annotation(i);
        if (annotation == nullptr || annotation->classify() != kCppClassify || annotation->key() != kTypeKey) {
            continue;
        }
        const SchemaConstValue* value = annotation->value();
        if (value != nullptr && value->kind() == SchemaConstValue::Kind::STRING && !value->string_value().empty()) {
            return value->string_value();
        }
    }
    return turbo::StrReplaceAll(resolved->full_name_without_package(), {{".", "::"}});
}

    std::string package_to_cpp_namespace(std::string_view package) {
        std::string out;
        out.reserve(package.size());
        for (char c : package) {
            if (c == '.') {
                out.append("::");
            } else {
                out.push_back(c);
            }
        }
        return out;
    }

    turbo::Result<std::string> path_to_cpp_file(std::string_view path, bool cc) {
        if (path.empty()) {
            return turbo::invalid_argument_error("path is empty");
        }
        if (std::filesystem::path(path).is_absolute()) {
            return turbo::invalid_argument_error("path is absolute");
        }
        std::string file(path);
        constexpr std::string_view kSuffix = ".shark";
        if (file.size() >= kSuffix.size()
            && file.compare(file.size() - kSuffix.size(), kSuffix.size(), kSuffix) == 0) {
            file.resize(file.size() - kSuffix.size());
            file.append(cc ? ".sk.cc" : ".sk.h");
        }
        return file;
    }

}  // namespace shark
