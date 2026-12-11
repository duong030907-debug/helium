// Copyright 2026 The Helium Authors
// You can use, redistribute, and/or modify this source code under
// the terms of the GPL-3.0 license that can be found in the LICENSE file.

#ifndef CHROME_BROWSER_UI_HELIUM_HELIUM_TAB_TREE_MODEL_H_
#define CHROME_BROWSER_UI_HELIUM_HELIUM_TAB_TREE_MODEL_H_

#include <optional>
#include <string>
#include <vector>

#include "base/memory/raw_ptr.h"

class PrefService;

// Stores the hierarchy layered over Chromium's native tab groups. Group IDs
// remain owned by TabGroupModel; this class only stores parent/child
// relationships and per-group collapse state.
class HeliumTabTreeModel {
 public:
  explicit HeliumTabTreeModel(PrefService* pref_service);
  HeliumTabTreeModel(const HeliumTabTreeModel&) = delete;
  HeliumTabTreeModel& operator=(const HeliumTabTreeModel&) = delete;
  ~HeliumTabTreeModel();

  // Adds a group to the tree, or updates its parent. A null parent makes the
  // group a root. Returns false if the requested move would create a cycle.
  bool SetParent(const std::string& group_id,
                 const std::optional<std::string>& parent_id);
  std::optional<std::string> GetParent(const std::string& group_id) const;
  std::vector<std::string> GetChildren(const std::string& parent_id) const;

  void SetCollapsed(const std::string& group_id, bool collapsed);
  bool IsCollapsed(const std::string& group_id) const;

  // Removes the group's tree metadata and promotes its children to its parent.
  void RemoveGroup(const std::string& group_id);

 private:
  bool WouldCreateCycle(const std::string& group_id,
                        const std::string& parent_id) const;

  raw_ptr<PrefService> pref_service_;
};

#endif  // CHROME_BROWSER_UI_HELIUM_HELIUM_TAB_TREE_MODEL_H_
