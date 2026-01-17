#pragma once

#include <string>
#include <vector>
#include <iostream>
#include "groupUser.hpp"
class Group
{
public:
  Group(int id=-1, const std::string& name="", const std::string& desc=""): id_{id},name_{name},desc_{desc}
  {}
  
  Group(Group&& other) noexcept
  : id_(other.id_),
    name_(std::move(other.name_)),
    desc_(std::move(other.desc_)),
    groupUsers_(std::move(other.groupUsers_))
  {
    other.id_ = -1;
    std::cout << "move constructor" << std::endl;
  }
  void setId(int id) { id_ = id; }
  void setName(std::string name) { name_ = std::move(name); }
  void setDesc(std::string desc) { desc_ = std::move(desc); }
  
  int getId() const { return id_; }
  const std::string& getName() const noexcept { return name_; }
  const std::string& getDesc() const noexcept { return desc_; }
  const std::vector<GroupUser>& getGroupUser() const { return groupUsers_; }
  void addGroupUser(GroupUser user) { groupUsers_.emplace_back(std::move(user)); }
private:
  int id_;      //群组主键id
  std::string name_;  //群组名称
  std::string desc_;  //群组描述
  std::vector<GroupUser> groupUsers_;  //组成员
};