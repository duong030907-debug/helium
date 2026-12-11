// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#include "chrome/browser/ui/helium/helium_tab_tree_model.h"

#include <utility>

#include "base/values.h"
#include "chrome/common/pref_names.h"
#include "components/prefs/pref_service.h"

HeliumTabTreeModel::HeliumTabTreeModel(PrefService* pref_service)
    : pref_service_(pref_service) {}

HeliumTabTreeModel::~HeliumTabTreeModel() = default;

bool HeliumTabTreeModel::SetParent(
    const std::string& group_id,
    const std::optional<std::string>& parent_id) {
  if (group_id.empty() || (parent_id && parent_id->empty())) {
    return false;
  }

  const base::Value::Dict& stored_groups =
      pref_service_->GetDict(prefs::kHeliumTabTree);
  if (parent_id &&
      (!stored_groups.FindDict(*parent_id) ||
       WouldCreateCycle(group_id, *parent_id))) {
    return false;
  }

  base::Value::Dict groups = stored_groups.Clone();
  base::Value::Dict* group = groups.FindDict(group_id);
  if (!group) {
    base::Value::Dict new_group;
    new_group.Set("collapsed", false);
    groups.Set(group_id, std::move(new_group));
    group = groups.FindDict(group_id);
  }
  group->Set("parent", parent_id.value_or(""));
  pref_service_->SetDict(prefs::kHeliumTabTree, std::move(groups));
  return true;
}

std::optional<std::string> HeliumTabTreeModel::GetParent(
    const std::string& group_id) const {
  const base::Value::Dict* group =
      pref_service_->GetDict(prefs::kHeliumTabTree).FindDict(group_id);
  if (!group) {
    return std::nullopt;
  }
  const std::string* parent = group->FindString("parent");
  if (!parent || parent->empty()) {
    return std::nullopt;
  }
  return *parent;
}

std::vector<std::string> HeliumTabTreeModel::GetChildren(
    const std::string& parent_id) const {
  std::vector<std::string> children;
  for (const auto item : pref_service_->GetDict(prefs::kHeliumTabTree)) {
    const base::Value::Dict* group = item.second.GetIfDict();
    const std::string* parent = group ? group->FindString("parent") : nullptr;
    if (parent && *parent == parent_id) {
      children.push_back(item.first);
    }
  }
  return children;
}

void HeliumTabTreeModel::SetCollapsed(const std::string& group_id,
                                      bool collapsed) {
  base::Value::Dict groups =
      pref_service_->GetDict(prefs::kHeliumTabTree).Clone();
  base::Value::Dict* group = groups.FindDict(group_id);
  if (!group) {
    base::Value::Dict new_group;
    new_group.Set("parent", "");
    new_group.Set("collapsed", collapsed);
    groups.Set(group_id, std::move(new_group));
  } else {
    group->Set("collapsed", collapsed);
  }
  pref_service_->SetDict(prefs::kHeliumTabTree, std::move(groups));
}

bool HeliumTabTreeModel::IsCollapsed(const std::string& group_id) const {
  const base::Value::Dict* group =
      pref_service_->GetDict(prefs::kHeliumTabTree).FindDict(group_id);
  return group && group->FindBool("collapsed").value_or(false);
}

void HeliumTabTreeModel::RemoveGroup(const std::string& group_id) {
  std::optional<std::string> parent_id = GetParent(group_id);
  base::Value::Dict groups = pref_service_->GetDict(prefs::kHeliumTabTree).Clone();

  for (auto it = groups.begin(); it != groups.end(); ++it) {
    base::Value::Dict* child = it->second.GetIfDict();
    const std::string* parent = child ? child->FindString("parent") : nullptr;
    if (parent && *parent == group_id) {
      child->Set("parent", parent_id.value_or(""));
    }
  }

  groups.Remove(group_id);
  pref_service_->SetDict(prefs::kHeliumTabTree, std::move(groups));
}

bool HeliumTabTreeModel::WouldCreateCycle(const std::string& group_id,
                                         const std::string& parent_id) const {
  std::string current = parent_id;
  while (!current.empty()) {
    if (current == group_id) {
      return true;
    }
    std::optional<std::string> parent = GetParent(current);
    if (!parent) {
      return false;
    }
    current = *parent;
  }
  return false;
}
