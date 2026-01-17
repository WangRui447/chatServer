#pragma once
#include <string>
#include "user.hpp"
class GroupUser : public User
{
public:
  void SetRole(const std::string& _role) { this->role_ = _role; }
  GroupUser():User()
  {
  }
  GroupUser(const GroupUser& other)
  :User(other),
   role_(other.role_)
  {
  }
  GroupUser(GroupUser&& other)
  : User(std::move(other)),
    role_(std::move(other.role_))
  {
  }
  std::string GetRole() const { return this->role_; }
private:
  std::string role_;
};